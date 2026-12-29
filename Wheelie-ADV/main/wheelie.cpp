// Wheelie Challenge 1.69 / Cardputer-Adv. Shared deterministic simulation and LCD renderer.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>

enum Key : unsigned {
    Up=1,Down=2,Left=4,Right=8,OK=16,Back=32,Space=64,Tab=128,
    One=256,Two=512,Three=1024,Pause=2048,Retry=4096,Mode=8192,Light=16384,
    Visor=32768,Engine=1<<16,Cut=1<<17,Music=1<<18,Quiet=1<<19,Loud=1<<20,
    Jump=1<<21,Help=1<<22,Next=1<<23,Paint=1<<24,Riders=1<<25,Options=1<<26,
    Plus10=1<<27,Minus10=1<<28,FX=1<<29
};
static unsigned decode(uint64_t matrix){
    // TCA8418: four 14-key rows. Keep combinations and press/release events.
    constexpr unsigned codes[]={
        Back, One,Two,Three,0,0,0,0,0,0,0,Quiet,Loud,Back,
        Tab,Minus10,Up,Engine,Retry,Next,Riders,0,0,Options,Pause,0,0,0,
        0,0,Left,Down,Right,Mode,FX,Help,Jump,0,Light,Up,0,OK,
        0,0,0,0,0,Cut,Visor,Paint,Plus10,Music,Left,Down,Right,Space
    };
    unsigned result=0;
    for(int k=0;k<56;++k)if((matrix>>k)&1)result|=codes[k];
    return result;
}
#ifdef HOST
#define WC_SLOW
#undef NDEBUG
#include <assert.h>
#ifdef _WIN32
#include <io.h>
#define fsync _commit
#endif
#define SD ""
#else
#include "peripherals.h"
#define WC_SLOW RTC_SLOW_ATTR
#define SD "/sd/"
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif

namespace wc {
constexpr int W=240,H=135;
using Pixel=uint16_t;
alignas(64) static Pixel frame[H][W];
struct Pic {uint16_t offset;uint8_t w,h;};
struct Crop {uint16_t offset;uint8_t x,y,w,h;};
#include "assets.h"
constexpr const char* fileName=SD "Firmware/WC169.PAK";
static int file=-1,terrainFile=-1;
static bool bad=false,dirty=false,saveError=false,exiting=false;
enum Page {Tracks,Garage,Bike,Rider,Sound,TrackSetup,Settings,Credits,Keys,Run,Paused,Failed,Finished};
static Page page=Tracks,origin=Tracks;
static int cursor=0,row=0,rider=0,part=0,wheel=0;
static int tab=0,slot=0,foot=0,example=0;
static bool flipView=false;
static unsigned pressed=0,held=0,ticks=0;
static float elapsed=0,preview=0;
constexpr float pi=3.14159265f;
static int wrap(int k,int maximum){return (k%maximum+maximum)%maximum;}
template<class T> static T limit(T x,T a,T b){return x<a?a:x>b?b:x;}
static int rnd(float f){return int(f+(f<0?-.5f:.5f));}
static float sq(float x){return x*x;}
static float mix(float a,float b,float t){return a+(b-a)*t;}
static float angle(float x){
    while(x>pi)x-=2*pi;
    while(x<-pi)x+=2*pi;
    return x;
}
constexpr Pixel rgb(int r,int g,int b){return (r>>3)*2048+(g>>2)*32+(b>>3);}
constexpr Pixel white=65535,black=0,gold=0xff46,red=0xf965;
constexpr Pixel colors[]={0xf9a4,0xfc24,0xff46,0x9724,0x05ac,0x065e,0x229f,0x0015,0xa27e,0xf337,0xfde9,
                          0xffff,0xcedb,0x8410,0x4209,0x1803,0x0000,0x8963,0xe4cc,0xfdb2,0xff18,0x5fff};
struct Tune {
    Pixel paint[18],rimColor[2];
    uint8_t rim[2],tire[2],size[2],engine,accel,speed,softness,rideHeight,hide,glow,pipe;
    Pixel exhaust;
};
// In the original save layout, softness and rideHeight were both 0..4.
// The remaining range fits two 13-way frequencies and two 19-way heights.
constexpr int suspensionOffset=5*256,suspensionCount=13*13*19*19;
static int suspensionCode(const Tune& t){return t.softness*256+t.rideHeight-suspensionOffset;}
struct Look {
    uint8_t sex,top,leg,shoe,head,hat,weight;
    Pixel palette[10];
};
struct Profile {
    uint32_t version,seq;
    uint8_t track,model,passenger,night,clear,freeMode,song,volume,sfx,mph,lights,visor,assist;
    Look people[2];
    Tune tunes[82];
    uint32_t bestTime[14],record[14];
    uint32_t sum;
};
static Profile profile;
static Tune& tune(){return profile.tunes[profile.model];}
static Look& outfit(){return profile.people[rider];}
static uint32_t crc(const void* ptr,unsigned len){
    auto b=static_cast<const uint8_t*>(ptr);
#ifdef HOST
    uint32_t v=~0u;
    while(len--){
        v^=*b++;
        for(int i=0;i<8;i++)v=(v>>1)^((v&1)?0xedb88320u:0);
    }
    return ~v;
#else
    return esp_rom_crc32_le(0,b,len);
#endif
}
static bool readAt(int fd,unsigned pos,void* dest,unsigned n){
    if(fd<0||pos>packSize||n>packSize-pos||lseek(fd,pos,SEEK_SET)!=off_t(pos))return false;
    return read(fd,dest,n)==ssize_t(n);
}
static void fetch(Asset a,void* dest,unsigned cap){
    if(bad)return;
    if(a.len>cap||!readAt(file,a.pos,dest,a.len)||crc(dest,a.len)!=a.crc)bad=true;
}
template<class T> static void get(Asset a,T &dst){fetch(a,&dst,sizeof dst);}
struct Joint {int16_t x,y,rot;};
struct Rig {
    int16_t axles[6];
    uint8_t driver,passenger,wheelType,pedals;
    uint32_t tags;
    Joint poses[14][12];
    Crop layers[3];
    uint8_t pixels[bikePixels];
};
static_assert(offsetof(Rig,pixels)==1046,"bad rig ABI");
struct Suit {uint8_t pixels[suitBytes];};
struct RoadBlock {uint32_t sum;int16_t height[640][2];};
struct RaceArt {
    uint8_t background[512+224*84],icons[hudBytes];
    Pixel palette[256];
    Asset directory[25][2];
    RoadBlock roadBlock;
};
union Cache {
    RaceArt race;
    uint8_t menu[512+W*H];
    Profile incoming;
};
static Cache cache;
static Rig rig;
static Suit suits[2];
static uint8_t tireImage[2][1024],rimImage[2][784],pipeImage[1440];
static int loaded=-1,menuPage=-1,roadIndex=-1;
constexpr int tileSize=128*128;
// The S3 has enough free SRAM for three tiles, split across multiple heaps.
// Each half holds 64 complete columns. No allocation needs a contiguous 16 KiB.
struct Tile {uint8_t *half[2];int id;};
static Tile ring[3];
static int engineIndex(){return rig.pedals?4:tune().engine;}
static void tiresLoad(){
    if(tune().pipe)get(pipes[tune().pipe-1],pipeImage);
    for(int w=0;w<2;++w){
        get(tires[2*rig.wheelType+tune().tire[w]],tireImage[w]);
        get(rims[tune().rim[w]],rimImage[w]);
    }
}
static void dress(int n){
    const auto& a=profile.people[n];auto p=suits[n].pixels;
    fetch(legs[5*a.sex+a.leg],p,cuts[2].offset);
    fetch(shoes[5*a.sex+a.shoe],p+cuts[2].offset,cuts[3].offset-cuts[2].offset);
    fetch(tops[7*a.sex+a.top],p+cuts[3].offset,cuts[7].offset-cuts[3].offset);
    fetch(heads[29*a.sex+a.head],p+cuts[7].offset,cuts[8].offset-cuts[7].offset);
    if(a.hat)fetch(hats[11*a.sex+a.hat-1],p+cuts[8].offset,suitBytes-cuts[8].offset);
}
static void loadBike(){
    if(loaded==profile.model)return;
    get(bikes[profile.model],rig);
    if(bad)return;
    for(auto& cut:rig.layers){
        if(offsetof(Rig,pixels)+cut.offset+cut.w*cut.h>bikes[profile.model].len){
            bad=true;return;
        }
    }
    tiresLoad();
    loaded=profile.model;
    part=0;
}
static void loadMenu(){
    int target=page==Tracks?profile.track/8:2;
    if(menuPage==target)return;
    if(target==2)get(garageUI[0],cache.menu);
    else get(pages[target],cache.menu);
    menuPage=target;
}
static void window(float x){
    int n=int(x)/256;
    if(n==roadIndex||bad)return;
    auto &b=cache.race.roadBlock;
    Asset block=road[profile.track];
    if(n<0||unsigned(n+1)*sizeof b>block.len||
       !readAt(file,block.pos+n*sizeof b,&b,sizeof b)||b.sum!=crc(b.height,sizeof b.height))bad=true;
    auto& dir=cache.race.directory;
    auto idx=tiles[profile.track];
    unsigned base=n*20*sizeof dir[0];
    if(base>=idx.len||!readAt(file,idx.pos+base,dir,limit<unsigned>(idx.len-base,0,sizeof dir)))bad=true;
    roadIndex=n;
}
// Decode a single raw LZ4 block. Every read, match and overlapping copy is bounded.
static bool unpackTile(const uint8_t* src,unsigned length,uint8_t* dst){
    unsigned i=0,out=0;
    auto count=[&](unsigned n){
        if(n==15){
            unsigned extra;
            do{
                if(i==length)return unsigned(tileSize+1);
                extra=src[i++];n+=extra;
            }while(extra==255);
        }
        return n;
    };
    while(i<length){
        unsigned b=src[i++],l=count(b>>4);
        if(l>length-i||l>tileSize-out)return false;
        memcpy(dst+out,src+i,l);out+=l;i+=l;
        if(i==length)return out==tileSize;
        if(length-i<2)return false;
        unsigned off=src[i]+256*src[i+1];i+=2;
        unsigned size=4+count(b&15);
        if(!off||off>out||size>tileSize-out)return false;
        while(size--){dst[out]=dst[out-off];++out;}
    }
    return false;
}
static bool needTile(int id){
    int local=id-roadIndex*20;
    if(id<0||local<0||local>=25||unsigned(id+1)*24>tiles[profile.track].len)return false;
    auto& slot=ring[id%3];
    if(slot.id==id)return true;
    auto a=cache.race.directory[local][profile.clear];
    auto t=terrain[profile.track];
    // LCD DMA has finished: the old framebuffer can hold both the input and
    // the contiguous LZ4 history. Copy it out before painting the background.
    static_assert(sizeof frame>=2*tileSize);
    auto tmp=reinterpret_cast<uint8_t*>(frame);
    if(a.pos>=t.len||a.len>tileSize||a.len>t.len-a.pos||
       !readAt(terrainFile,t.pos+a.pos,tmp,a.len)||crc(tmp,a.len)!=a.crc||
       !unpackTile(tmp,a.len,tmp+tileSize))return false;
    for(int i=0;i<2;++i)memcpy(slot.half[i],tmp+tileSize+i*tileSize/2,tileSize/2);
    slot.id=id;
    return true;
}
static void loadTrack(){
    auto& r=cache.race;
    menuPage=roadIndex=-1;
    get(sky[profile.track],r.background);get(scene[profile.track],r.palette);
    get(hud[0],r.icons);
    for(auto& slot:ring)slot.id=-1;
    window(0);
}
static float height(float x,bool base=false){
    float index=limit((x-roadIndex*256+32)*2,0.f,638.99f);
    int i=int(index),h=!base&&!profile.clear;
    auto& v=cache.race.roadBlock.height;
    return mix(v[i][h],v[i+1][h],index-i)/128.f;
}
static float finish(){return endLine[profile.track]*.01f;}
constexpr uint32_t version=0x57430169;
static void defaultTune(int i){
        auto& t=profile.tunes[i];
        t={};
        for(int j=0;j<18;++j)t.paint[j]=j==0||j==3||j==6||j==10?colors[(i*3)%10]:
            (j==1||j==2||j==4||j==8?colors[12]:j==9?colors[11]:colors[14]);
        if(i==0){
            for(int j=0;j<8;j++)if(j!=2&&j!=5)t.paint[j]=rgb(40,105,171);
            t.paint[5]=0x4209;t.paint[8]=0x8410;t.hide=3;
        }
        t.exhaust=0xad55;
        t.rimColor[0]=t.rimColor[1]=white;
        t.tire[0]=t.tire[1]=1;
        t.engine=i%4;t.softness=t.rideHeight=t.size[0]=t.size[1]=2;
        t.accel=5;t.speed=6;
}
static void defaults(){
    profile={};profile.version=version;
    profile.track=4;profile.sfx=1;profile.song=1;profile.volume=4;profile.assist=1;
    for(int i=0;i<82;++i)defaultTune(i);
    for(int i=0;i<2;++i){
        auto& a=profile.people[i];a.weight=2;
        Pixel initial[]={0xfdb2,0x2377,0x2377,white,0xef7d,0x2377,white,0x2150,0xff44,0x7202};
        memcpy(a.palette,initial,sizeof initial);
    }
}
static bool valid(const Profile& p){
    if(p.version!=version||p.sum!=crc(&p,offsetof(Profile,sum))||p.model>=82||p.track>=14||
       p.song>3||p.volume>10||p.passenger>1||p.assist>1||p.freeMode>1||p.sfx>1||p.mph>1||
       p.night>1||p.clear>1||p.visor>1||p.lights>1)return false;
    for(auto& a:p.people)if(a.sex>1||a.top>=7||a.leg>=5||a.head>=29||a.hat>11||a.shoe>=5||a.weight>4)return false;
    for(auto& t:p.tunes){
        if(t.engine>3||t.accel>9||t.speed>9||t.glow>10||t.pipe>12)return false;
        if(t.softness<5?t.rideHeight>4:suspensionCode(t)>=suspensionCount)return false;
        for(int j=0;j<2;++j)if(t.rim[j]>=14||t.tire[j]>1||t.size[j]>=5+13)return false;
    }
    return true;
}
constexpr const char *saves[]={SD "WHEELIE/WC0.SAV",SD "WHEELIE/WC1.SAV"};
static void restore(){
    defaults();
    for(auto path:saves){
        int fd=open(path,O_RDONLY|O_BINARY);if(fd<0)continue;
        auto& p=cache.incoming;
        if(read(fd,&p,sizeof p)==ssize_t(sizeof p)&&valid(p)&&p.seq>=profile.seq)profile=p;
        close(fd);
    }
}
static void save(){
    if(!dirty||bad)return;
#ifndef WC_TEST
    ++profile.seq;profile.sum=crc(&profile,offsetof(Profile,sum));
    int fd=open(saves[profile.seq&1],O_CREAT|O_TRUNC|O_WRONLY|O_BINARY,0666);
    bool ok=fd>=0&&write(fd,&profile,sizeof profile)==ssize_t(sizeof profile)&&fsync(fd)==0;
    if(fd>=0&&close(fd))ok=false;
    if(!ok)--profile.seq;
    saveError=!ok;
#endif
    dirty=false;
}
static void init(){
    if(file>=0)close(file);
    if(terrainFile>=0)close(terrainFile);
    file=open(fileName,O_RDONLY|O_BINARY);
    // Keep forward terrain reads independent from profile and collider seeks on FAT.
    terrainFile=open(fileName,O_RDONLY|O_BINARY);
    char magic[8];
    bad=file<0||terrainFile<0||lseek(file,0,SEEK_END)!=packSize||!readAt(file,0,magic,8)||memcmp(magic,"WC169ADV",8);
    if(bad)return;
    for(auto& slot:ring)for(auto& part:slot.half){
        if(!part)part=static_cast<uint8_t*>(malloc(tileSize/2));
        if(!part){bad=true;return;}
    }
    restore();menuPage=loaded=-1;
    page=Tracks;cursor=profile.track;
    loadMenu();loadBike();dress(0);dress(1);
}
#include "physics.h"
#include "controls.h"
#include "draw.h"
#include "menus.h"
}
#ifdef HOST
#include "tests.h"
#else
#include "device.h"
#endif
