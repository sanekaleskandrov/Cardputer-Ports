#include "game.h"
#include "resources.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cassert>
using namespace std;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
alignas(4) u16 screen[135][240];
bool exitRequested;
#ifdef __XTENSA__
#define DATA "/games/COMMUTE/"
namespace FX {bool canMix();}
bool writeTrip(int,const void*,const void*,int);
#else
#define DATA "BinDeck/Games/COMMUTE/"
FILE* recording;
u8 simulation[2][65*512];
bool writeTrip(int bank,const void* head,const void* src,int sectors){
    memcpy(simulation[bank]+512,src,sectors*512);memcpy(simulation[bank],head,512);return true;
}
#endif
unsigned boundKeys(uint64_t d){
    auto key=[&](int i){return (d>>i)&1;};unsigned m=0;
    if(key(30)||key(52)||key(36))m|=Left;
    if(key(32)||key(54)||key(38))m|=Right;
    if(key(16)||key(39))m|=Gas;
    if(key(31)||key(53))m|=Brake;
    if(key(41)||key(55))m|=Start;
    if(key(24)||key(0))m|=Pause;
    if(key(18)||key(13))m|=Reset;
    if(key(35))m|=Horn;
    if(key(51))m|=Map;
    if(key(47))m|=CameraKey;
    if(key(14))m|=Action;
    if(key(17))m|=Use;
    if(key(15))m|=Job;
    return m;
}
namespace {
constexpr float pi=3.14159265f;
constexpr int N=18,limit=400;
constexpr u16 paper=0xff37,amber=0xfcc6,red=0xfa48,teal=0x6638,white=65535;
inline u16 lcd(u16 n){return (n<<8)|(n>>8);}
inline float sq(float x){return x*x;}
struct Glyph {u8 width,alpha[36];};
struct Dash {u16 wood[13][120],perks[3][25][28];Glyph font[256];} ui;
struct Scene {
    u16 palette[256];u8 floor[192][448];
    u16 colors[256];u32 offset[20];u8 geometry[85000];
};
union Background {u16 title[135][240];Scene scene;} bg;
u8 depth[135][240];
u8 road[120][280];
struct Car {
    float x,z,angle,gx,gz,speed,turn,width,length;
    u8 flags,engine,horn,ignition;
    char name[20],story[240];
} cars[N];
static_assert(sizeof(Car)==300);
struct Bonus {float x,z;int first,value;} bonus[12];
struct Pose {float x,z,a;};
struct Progress {
    char magic[8];u8 bank,level,done,cleared;
    u32 serial,checksum,remaining,taken,best[8];
    u16 length[N];
    u8 mute,zoom;
};
union Header {Progress p;u8 data[512];} header;
Progress& game=header.p;
// 13 + 11 bits store 1/16 metre coordinates, 8 bits store the heading.
union Paths {u32 frame[N][limit];u8 bytes[64*512];} ghosts;
enum Mode {Radio,Replace,Quit,Brief,Drive,Paused,Rewind,TimeUp,Replay,Complete,Help};
Mode mode=Radio,fromHelp;
int level,driver,choice,perk,step,rewindTo,clockTicks,damage,impact,earned,toast;
int carCount,bonusCount,loaded=-1;
bool practice,saveError,shield,ready,wide,mute,finishedReplay;
unsigned previous,collected;
float age,carry,speed,turn,heading,flash;
Pose player;
const char *error,*message;
FILE *radio;
bool localBank;
static_assert(clips[musicBase].offset==1923584);
struct Channel {int id=-1;unsigned offset=0;};
Channel music,motor,event;
void play(int id){event={id,0};}
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
    constexpr int n=512;
#else
    constexpr int n=320;
    if(!recording)return;
#endif
    static int16_t samples[n*4];static int8_t bytes[n];
    memset(samples,0,sizeof samples);
    auto voice=[&](Channel& v,int gain,bool loop){
        if(v.id<0||!radio||mute)return;
        auto clip=clips[v.id];unsigned i=0;
        while(i<n){
            unsigned count=min(n-i,clip.count-v.offset);
            if(!count||fseek(radio,clip.offset+v.offset,SEEK_SET)||fread(bytes,1,count,radio)!=count){v.id=-1;break;}
            for(unsigned j=0;j<count;j++,i++)samples[i*4]+=bytes[j]*gain;
            v.offset+=count;
            if(v.offset>=clip.count){v.offset=0;if(!loop){v.id=-1;break;}}
        }
    };
    if(localBank)voice(music,mode==Drive?46:68,true);
    if(mode==Drive)voice(motor,53,true);
    voice(event,110,false);
    for(int i=0;i<n;i++)samples[4*i+1]=samples[4*i+2]=samples[4*i+3]=samples[4*i];
    effectSamples(samples,n*2);
#ifndef __XTENSA__
    fwrite(samples,4,n*2,recording);
#endif
}
void enter(Mode s){mode=s;age=0;choice=0;carry=0;}
void toastMsg(const char* text){message=text;toast=44;}
void title(){
    auto f=fopen(DATA "DASH.BIN","rb");
    if(!f || fread(bg.title,1,sizeof bg.title,f)!=sizeof bg.title ||
       fseek(f,64800+17*480,SEEK_SET)||fread(ui.wood,1,sizeof ui.wood,f)!=sizeof ui.wood||
       fseek(f,64800+52*480,SEEK_SET)||fread(ui.perks,1,sizeof ui.perks,f)!=sizeof ui.perks||
       fread(ui.font,1,sizeof ui.font,f)!=sizeof ui.font)error="DASH.BIN";
    if(f)fclose(f);
    loaded=-1;practice=false;level=game.level;
    enter(Radio);
    if(music.id!=musicBase+level)music={musicBase+level,0};
}
bool load(int id){
    level=id;carCount=levels[id].count;bonusCount=levels[id].bonus;
    if(loaded==id)return true;
    auto f=fopen(DATA "ROADS.BIN","rb");
    bool ok=f&&!fseek(f,levels[id].offset+560*240+512,SEEK_SET);
    auto read=[&](void* p,size_t n){if(ok)ok=fread(p,1,n,f)==n;};
    read(road,sizeof road);read(bonus,bonusCount*sizeof(Bonus));
    for(int i=0;i<carCount&&ok;i++){
        read(&cars[i],sizeof(Car));if(fseek(f,1024,SEEK_CUR))ok=false;
    }
    if(f)fclose(f);
    for(int i=0;ok && i<carCount;i++){
        auto& c=cars[i];ok=!c.name[19]&&!c.story[239]&&c.engine<musicBase&&c.horn<musicBase&&
            c.ignition<musicBase&&c.speed>=5&&c.speed<=32&&c.turn>0&&c.turn<3&&
            c.width>0&&c.width<20&&c.length>0&&c.length<32&&
            abs(c.x-92)<140&&abs(c.gx-92)<140&&abs(c.z)<58&&abs(c.gz)<58&&abs(c.angle)<7;
    }
    if(!ok){error="ROADS.BIN";return false;}
    f=fopen(DATA "MESH.BIN","rb");ok=f!=nullptr;
    struct Index {char magic[8];u32 pos[8];} info;
    read(&info,sizeof info);
    auto& scene=bg.scene;
    if(ok)ok=!memcmp(info.magic,"DNC3D002",8)&&!fseek(f,info.pos[id],SEEK_SET);
    read(scene.palette,sizeof scene.palette);read(scene.floor,sizeof scene.floor);
    read(scene.geometry,sizeof road);
    if(ok)for(int z=0;z<120;z++)for(int x=0;x<280;x++)road[z][x]|=scene.geometry[z*280+x]<<3;
    read(scene.colors,sizeof scene.colors);read(scene.offset,sizeof scene.offset);
    for(int i=0;ok&&i<=carCount;i++)ok=scene.offset[i+1]>scene.offset[i]&&scene.offset[i+1]<=sizeof scene.geometry;
    if(ok)read(scene.geometry,scene.offset[carCount+1]);
    if(f)fclose(f);
    if(!ok){error="MESH.BIN";return false;}
    loaded=id;
    if(music.id!=musicBase+level)music={musicBase+level,0};
    return true;
}
int sectors(){return (int(game.done)*limit*4+511)/512;}
u32 checksum(){
    u32 v=2166136261u;
    auto hash=[&](const u8* s,int n){while(n--)v=(v^*s++)*16777619u;};
    u32 original=game.checksum;game.checksum=0;hash(header.data,512);game.checksum=original;
    hash(ghosts.bytes,game.done*limit*4);return v;
}
bool readBank(int b){
#ifdef __XTENSA__
    auto f=fopen(DATA "TRIPS.SAV","rb");
    if(!f)return false;
    bool ok=!fseek(f,b*65*512,SEEK_SET)&&fread(&header,1,512,f)==512;
    if(ok&&game.done<=N)ok=fread(ghosts.bytes,512,sectors(),f)==unsigned(sectors());
    fclose(f);if(!ok)return false;
#else
    memcpy(&header,simulation[b],512);memcpy(&ghosts,simulation[b]+512,sizeof ghosts);
#endif
    if(memcmp(game.magic,"DNCADV01",8)||!game.serial||game.bank!=b||game.level>7||
       game.done>levels[game.level].count||game.remaining>50000||game.checksum!=checksum())return false;
    for(int i=0;i<game.done;i++)if(game.length[i]<2||game.length[i]>limit)return false;
    return true;
}
void restore(){
    u32 a=readBank(0)?game.serial:0;
    if(!readBank(1)||game.serial<a){
        if(!a||!readBank(0)){header={};memcpy(game.magic,"DNCADV01",8);game.bank=1;}
    }
    mute=game.mute;wide=game.zoom;
}
void save(){
    if(practice)return;
    int old=game.bank;game.bank^=1;game.serial++;game.mute=mute;game.zoom=wide;
    game.checksum=checksum();
    saveError=!writeTrip(game.bank,&header,ghosts.bytes,sectors());
    if(saveError){game.bank=old;game.serial--;}
}
#include "play.inc"
#include "render.inc"
}
void loading(int p){
    memset(screen,0,sizeof screen);
    fallback(75,58,"DOES NOT COMMUTE");rect(46,79,148*p/100,2,amber);
}
void bootError(const char* why){
    memset(screen,0,sizeof screen);fallback(18,45,"CHECK GAMES/COMMUTE");fallback(18,65,why);
}
const char* gameStatus(){return "COMMUTE MS";}
void tick(unsigned keys,float dt){
    if(!ready){
        ready=true;restore();title();radio=fopen(DATA "RADIO.PCM","rb");
        localBank=radio&&!fseek(radio,0,SEEK_END)&&ftell(radio)==7313408;
        if(!localBank){
            if(radio)fclose(radio);
            radio=fopen(DATA "RADIO.DAT","rb");
            if(!radio)error="RADIO.DAT";
        }
        dt=0;
    }
    if(error){bootError(error);if(keys&Pause)exitRequested=true;return;}
    dt=clamp(dt,0.f,.15f);age+=dt;
    update(keys,keys&~previous,dt);previous=keys;
    if(error){bootError(error);return;}
    mix();draw();
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
