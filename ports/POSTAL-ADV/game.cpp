#include "game.h"
#include "levels.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <cstdlib>
#ifdef __XTENSA__
#define DATA "/games/P1/"
namespace FX {bool canMix();}
extern "C" void sound_pump();
bool storeProfile(unsigned,const void*);
#else
#define DATA "BinDeck/Games/P1/"
inline void sound_pump(){}
FILE* recording;
#endif
using std::min;
using std::max;
using std::clamp;
using u8=uint8_t;
using s8=int8_t;
using u16=uint16_t;
using s16=int16_t;
alignas(4) u16 screen[135][240];
bool exitRequested;
constexpr unsigned AimUp=1<<17,AimDown=1<<18,AimLeft=1<<19,AimRight=1<<20;
unsigned boundKeys(uint64_t down){
    auto key=[&](int i){return (down>>i)&1;};
    unsigned k=0;
    for(int i=1;i<=10;i++)if(key(i))k|=1u<<(21+i);
    if(key(16))k|=Gas;
    if(key(31))k|=Brake;
    if(key(30))k|=Left;
    if(key(32))k|=Right;
    if(key(39)||key(22))k|=AimUp;
    if(key(53)||key(37))k|=AimDown;
    if(key(52)||key(36))k|=AimLeft;
    if(key(54)||key(38))k|=AimRight;
    if(key(55))k|=Hand;
    if(key(41))k|=Start;
    if(key(0)||key(13)||key(24))k|=Pause;
    if(key(15))k|=PrevWeapon;
    if(key(17))k|=NextWeapon;
    if(key(46))k|=Duck;
    if(key(14)||key(50))k|=Map;
    if(key(34))k|=Action;
    if(key(33))k|=Use;
    if(key(45))k|=Collect;
    if(key(18))k|=Reset;
    return k;
}
namespace {
constexpr int N=31000, W=240,H=135, stride=127*512, maxActors=148, turret=40;
constexpr float demoLength=481*.066f;
constexpr u16 ivory=0xff37,gold=0xfe04,red=0xf164,black=0x0800,white=0xffff,green=0x8fa6;
const char* fault;
FILE *maps,*art,*sound,*actorsFile,*scriptFile;
bool read(FILE* f,int offset,void* out,size_t n){
    if(f && !fseek(f,offset,SEEK_SET) && fread(out,1,n,f)==n)return true;
    fault="SD READ ERROR";return false;
}
unsigned seed=7123;
int rnd(int n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
// Audio buffer availability and LCD refresh must not change combat rolls.
int cosmetic(int n){
    static unsigned state=42;
    state=state*1664525u+1013904223u;
    return (state>>8)%n;
}
enum State {Title,Menu,Choose,Settings,Help,Diary,Playing,PauseMenu,Overview,Dead,Complete,Ending,Credits};
State state=Title;
int level,difficulty=1,focus,menuFrom,selection;
unsigned prevKeys;
float age,clockTime,elapsed;
bool manualAim,muted,carry;
int volume=8;
struct Piece {unsigned start,size;} clips[90];
struct Voice {int id=-1;unsigned at;};
Voice voices[4];
void play(int id,int ch=1){voices[ch]={id,0};}
void music(int id){if(voices[0].id!=id)play(id,0);}
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    if(muted)return;
    unsigned count=1024;
#ifndef __XTENSA__
    if(recording)count=640;
#endif
    // The display buffer is free between present() and the next raster pass.
    auto block=reinterpret_cast<s16*>(screen);
    auto buffer=reinterpret_cast<s8*>(block+2048);
    memset(block,0,4096);
    bool any=false;
    for(int c=0;c<4;c++){
        auto& v=voices[c];if(v.id<0)continue;
        auto s=clips[v.id];
        unsigned n=min(count,s.size-v.at);
        if(!read(v.id>=80?scriptFile:sound,s.start+v.at,buffer,n))return;
        int gain=(c==0?34:c==1?91:c==2?72:48)*volume/10;
        if(v.id==80)gain=int(gain*clamp((demoLength+15-elapsed)/5,0.f,1.f));
        for(unsigned j=0;j<n;j++)block[j*2]+=buffer[j]*gain;
        v.at+=n;any=true;
        if(v.at==s.size){
            if(c==0 && v.id!=63 && v.id!=80)v.at=0;
            else v.id=-1;
        }
    }
    if(any){
        for(int i=0;i<2048;i+=2)block[i+1]=block[i];
        effectSamples(block,1024);
    }
#ifndef __XTENSA__
    if(recording)fwrite(block,4,count,recording);
#endif
}
struct Profile {
    char magic[12];u8 slot,active,stage,diff;
    unsigned serial;u8 vol,mute,manual,equipped;
    s16 items[20];unsigned cleared;u8 reserved[440];unsigned check;
};
static_assert(sizeof(Profile)==512);
Profile profile{};
bool writable;
unsigned checksum(const Profile& s){
    auto b=reinterpret_cast<const u8*>(&s);
    unsigned h=2166136261u;
    for(int i=0;i<508;i++)h=(h^b[i])*16777619u;
    return h;
}
void profiles(){
    auto f=fopen(DATA "GAME.SAV","rb");
    if(!f)return;
    for(int i=0;i<2;++i){
        Profile s;
        if(fread(&s,1,512,f)!=512 || memcmp(s.magic,"POSTAL-ADV01",12) || s.slot!=i)continue;
        writable=true;
        if(s.serial>profile.serial && s.check==checksum(s) && s.stage<23 && s.diff<3 && s.vol<=10 && s.equipped<10)profile=s;
    }
    fclose(f);
    if(profile.serial){volume=profile.vol;muted=profile.mute;manualAim=profile.manual;difficulty=profile.diff;}
}
void save(){
    memcpy(profile.magic,"POSTAL-ADV01",12);
    profile.vol=volume;profile.mute=muted;profile.manual=manualAim;
    profile.slot=++profile.serial&1;profile.check=checksum(profile);
#ifdef __XTENSA__
    if(writable && !storeProfile(profile.slot,&profile))writable=false;
#endif
}
struct Motion {u16 sector;u8 count,step;};
struct Model {int nv,nt;const u8* tri;Motion clip[16];};
alignas(4) u8 bank[63000];
Model models[42];
struct Cue {u16 show,release;} cues[2];
struct Skin {int id;const u8* colors;};
Skin skin[70];
u16 barsPal[256],palette[256];
u8 bars[60][240];
struct PosePage {unsigned use,sector;alignas(4) s8 buf[1024];};
PosePage pages[24];
unsigned useCounter,poseStart;
int creditCount;
alignas(4) u8 rules[1536];
unsigned demo[481];
bool unpack(){
    unsigned h[3];u16 script[4];
    if(!read(actorsFile,0,h,sizeof h) || memcmp(h,"P1C3",4) || h[1]<3072 || h[1]>sizeof bank ||
       !read(actorsFile,12,cues,sizeof cues) ||
       !read(actorsFile,512,bank,h[1]))return false;
    poseStart=1+((h[1]+511)/512);
    auto p=bank+3072,end=bank+h[1];
    for(auto& m:models){
        if(end-p<4)return false;
        m.nv=p[0]+256*p[1];m.nt=p[2]+256*p[3];m.tri=p+4;
        if(!m.nv || m.nv>268 || !m.nt || m.nt>524 || end-p<68+m.nt*4)return false;
        for(int i=0;i<m.nt*4;i+=4)for(int j=0;j<3;j++)
            if(m.tri[i+j]+(m.nv>255?256*((m.tri[i+3]>>j)&1):0)>=m.nv)return false;
        p+=4+4*m.nt;
        memcpy(m.clip,p,sizeof m.clip);p+=sizeof m.clip;
        if(!m.clip[0].count)return false;
        for(auto c:m.clip)if(c.count && (!c.step || (c.sector+c.count*(m.nv>165?2:1))*512u>h[2]))return false;
    }
    for(auto& s:skin){
        if(p>=end)return false;
        int id=*p++;
        if(id>=40 || end-p<models[id].nt)return false;
        s={id,p};p+=models[id].nt;
    }
    if(p!=end || !read(scriptFile,0,script,8) || memcmp(script,"DIR3",4))return false;
    creditCount=script[2];
    return creditCount>0 && creditCount<=221 && read(scriptFile,8,clips+80,80) &&
        read(scriptFile,512,rules,sizeof rules) && read(scriptFile,4608,demo,sizeof demo);
}
const s8* getPose(const Model& m,Motion clip,int frame){
    unsigned count=m.nv>165?2:1;
    unsigned sector=poseStart+clip.sector+frame*count;
    PosePage* oldest=pages;
    for(auto& page:pages){
        if(page.sector==sector){page.use=++useCounter;return page.buf;}
        if(page.use<oldest->use)oldest=&page;
    }
    if(read(actorsFile,sector*512,oldest->buf,count*512)){
        oldest->sector=sector;oldest->use=++useCounter;
    }
    return oldest->buf;
}
struct Position {float x,y;};
struct Entity:Position {
    float angle,delay,frame,hit,alert;
    int hp;u8 type,gun,act,variant;
    float think,panic,wound,fire,turn,muzzle;
    u8 action,user,logic,origin;
};
struct Spawn {u16 x,y;u8 type,gun;u16 amount;};
struct Realm {u16 x,y,goal,people,items,barrels;s16 stock[20];Spawn entries[256];};
static_assert(sizeof(Realm)==2100);
Realm realm;
Entity npc[maxActors],hero;
int population;
struct Generator {u8 source,mode,count,pad;unsigned lo,hi,period,start;};
struct Plan {u8 count,num,zones,towers,script[124];Generator gen[18];};
static_assert(sizeof(Plan)==488);
Plan plan;
struct Pylon {s16 x,y,tx,ty,rx,ry;u8 kind,bits[79];};
static_assert(sizeof(Pylon)==92);
Pylon pylons[25];
struct Tower {u16 x,y,rounds,delay,weapon,rate;unsigned rangeSq;};
static_assert(sizeof(Tower)==16);
Tower towers[12];
float tilt,vertical;
Spawn* items;Spawn* barrels;
int width,height,gw,gh,tileBase,cx,cy,flowCell;
unsigned offsets[24];
// The largest routing grid and the largest collision mask occur in different
// levels. Pack both grids and the variable-length rows into one level arena.
alignas(4) u8 nav[78000];
u8* layers;
const u16* rows;
struct Tile {u8 pixel[4096],mask[512];};
union Cache {Tile tiles[15];u16 card[135][240];} cache;
int tags[15],backdrop=-1;
alignas(4) u8 effects[7548];
int cell(float x,float y){return int(x)/6+int(y)/6*gw;}
const u16* walkSpan(int x,int y){
    if(unsigned(y)>=unsigned(gh*6) || unsigned(x)>=unsigned(gw*6))return nullptr;
    int lo=rows[y],hi=rows[y+1];
    while(lo<hi){
        int i=lo+2*((hi-lo)/4);
        if(x<rows[i])hi=i;
        else if(x>=rows[i+1])lo=i+2;
        else return rows+i;
    }
    return nullptr;
}
bool freeAt(float x,float y){return walkSpan(int(x),int(y))!=nullptr;}
int routeCell(float x,float y){
    int p=cell(x,y);
    if(nav[p]!=255)return p;
    // At door edges the actor can fit between routing grid centers.
    int best=-1,dist=N*100;
    for(int r=1;r<max(gw,gh);r++){
        for(int j=max(1,p/gw-r);j<=min(gh-2,p/gw+r);j++)
            for(int i=max(1,p%gw-r);i<=min(gw-2,p%gw+r);i++){
                int q=j*gw+i;
                if(nav[q]==255)continue;
                int dx=i*6+3-int(x),dy=j*6+3-int(y),d=dx*dx+dy*dy;
                if(d<dist){best=q;dist=d;}
            }
        if(best>=0)return best;
    }
    return p;
}
int ground(float x,float y){
    int h=x>=0 && y>=0 && x<gw*6 && y<gh*6?nav[cell(x,y)]:255;
    return int(y)-(h==255?0:h*2);
}
void enter(State next,int cursor=0){state=next;age=0;focus=cursor;}
void init(){
    maps=fopen(DATA "MAPS.BIN","rb");art=fopen(DATA "ART.BIN","rb");sound=fopen(DATA "SOUND.PCM","rb");
    actorsFile=fopen(DATA "CAST.BIN","rb");scriptFile=fopen(DATA "SCRIPT.BIN","rb");
    auto file=fopen(DATA "FX.BIN","rb");
    if(!read(file,0,effects,sizeof effects)){fault="BAD FX.BIN";return;}
    fclose(file);
    if(!unpack()){fault="BAD CAST OR SCRIPT";return;}
    if(!read(maps,0,offsets,sizeof offsets) || memcmp(offsets,"P1M3",4)){fault="BAD MAPS.BIN";return;}
    if(!read(sound,0,clips,80*sizeof(Piece)) || !read(art,27*stride,barsPal,512) ||
       !read(art,27*stride+512,bars,sizeof bars))return;
    profiles();music(39);
}
#include "play.inc"
#include "render.inc"
}
void bootError(const char* msg){memset(screen,0,sizeof screen);center(51,msg,red);center(72,"CHECK GAMES/P1",ivory);}
void loading(int){memset(screen,0,sizeof screen);center(54,"POSTAL",ivory,2);}
const char* gameStatus(){return fault?fault:"POSTAL";}
void tick(unsigned keys,float dt){
    static bool first=true;
    if(first){first=false;init();}
    if(!fault){
        dt=clamp(dt,.001f,.1f);clockTime+=dt;age+=dt;
        update(keys,keys&~prevKeys,dt);prevKeys=keys;
        if(!fault)mix();
        if(!fault)render();
    }
    if(fault)bootError(fault);
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
