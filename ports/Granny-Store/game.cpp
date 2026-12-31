#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#define BASE "BinDeck/Games/GRANNY/"
#undef NDEBUG
#include <cassert>
#else
#define BASE "/games/GRANNY/"
bool storeSector(unsigned,const void*);
extern "C" void software_reset();
#endif
using std::min;
using std::max;
using std::clamp;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
using s16=int16_t;
alignas(4) u16 screen[135][240];
namespace {
#include "lcd.inc"
#include "nav.inc"
#include "counts.inc"
#include "ui.inc"
struct V{
    float x,y,z;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float s)const{return {x*s,y*s,z*s};}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    float len()const{return sqrtf(dot(*this));}
    float cross(V v)const{return x*v.z-z*v.x;}
};
struct Frame{u32 off;u16 size,n;};
#include "frames.inc"
struct Door{V p,extent;float x,z;V slide;float angle;};
#include "doors.inc"
constexpr int ND=sizeof doors/sizeof doors[0],NI=34;
constexpr int doorID(int i){return i<17?NI+i:120+i;}
constexpr int doorIndex(int id){return id>=137?id-120:id-NI;}
constexpr uint64_t doorBit(int i){return 1ULL<<i;}
constexpr float pi=3.14159265f;
enum Mode{Title,Setup,Info,Day,Game,Paused,Help,Hit,End,Gallery,Confirm,Opening,Outro,Leave};
Mode mode=Title,back;
struct Options{u8 en,level,theme,dark,extra,music,fx,speed,quality;};
struct Run{
    Options opt;
    u8 day,outcome,live,crouch,hidden,ammo,seen,route;
    s16 loc,held,items[NI],trap,enemy,goal,beastNode;
    V pos,foe,beast;
    float yaw,pitch,stun,hunt,beastRest;
    uint64_t opened;
    u32 done,events;
};
struct Save{u32 magic,seq;Options settings;Run run;u32 wins,losses,reserved,crc;};
static_assert(__builtin_offsetof(Save,crc)+4==sizeof(Save));
static_assert(sizeof(Save)<496);
Save data;
Run& g=data.run;
Options& opt=data.settings;
float age,clockTime,notice,doorAngle[ND],stepTime,trapTime,aiYaw,trapDelay;
float animalWarning,footstep;
int attacker,noticeArt=-1;
int menu,focus=-1,page=-1,actorOff=-1,tab,indexID,routeTarget=-1,cutID;
bool failed,saveError,chasing,moving;
const char* msg="";
FILE *world,*art,*actors,*textures,*models,*motion;
alignas(4) u8 memory[164000],pose[2048];
u16 depth[H][W];
struct Poly{u16 v[6],next[6];};
struct Nav{ s16 vert[NV][3];Poly poly[NP];} nav;
static_assert(sizeof(nav)==25122);
void enter(Mode s,int sel=0){mode=s;menu=sel;age=0;notice=0;}
void say(const char* s,int sprite=-1){msg=s;notice=2;noticeArt=sprite;}
bool block(FILE* f,int id,void* out,unsigned capacity){
    Clip c;
    if(!readAt(f,8*id,&c,8)||!c.size||c.size>capacity)return false;
    if(f!=world)return readAt(f,c.offset,out,c.size);
    // Keep the original table offsets. A cell can straddle two 8 MiB parts.
    constexpr unsigned part=8388608;
    while(c.size){
        unsigned i=c.offset/part,offset=c.offset%part,n=min<unsigned>(c.size,part-offset);
        if(i>=15)return false;
        char path[]=BASE "w00.bin";
        path[sizeof(BASE)]='0'+i/10;path[sizeof(BASE)+1]='0'+i%10;
        FILE* file=i?fopen(path,"rb"):world;
        if(!file)return false;
        bool ok=readAt(file,offset,out,n);
        if(i)fclose(file);
        if(!ok)return false;
        out=static_cast<u8*>(out)+n;c.size-=n;c.offset+=n;
    }
    return true;
}
#include "locale.inc"
#include "render.inc"
#include "play.inc"
#include "menu.inc"
}
bool typeKey(int){return false;}
void loading(int){fill(0,0,W,H,0);center(62,"GRANNY",paper,120,2);}
void bootError(const char* s){fill(0,0,W,H,0);center(64,s,scarlet);}
const char* gameStatus(){return "GRN FRAME MS";}
void tick(unsigned keys,float dt){
    static bool loaded;static unsigned old;
    if(!loaded){loaded=true;old=keys;failed=!init();}
    if(failed){bootError("CHECK GAMES/GRN");return;}
    dt=clamp(dt,.001f,.14f);age+=dt;clockTime+=dt;notice-=dt;
    if(clockTime>3600)clockTime-=3600;
    unsigned tap=keys&~old;old=keys;
    if(mode==Game)simulate(keys,tap,dt);else handle(tap,keys,dt);
    fxVolume=opt.fx?5:0;musicVolume=opt.music?4:0;
    int theme=g.opt.theme;
    int loopID=chasing?(theme==1?58:theme==2?60:5):(theme==1?57:theme==2?59:4);
    backgroundAudio(mode==Game||mode==Hit||mode==Paused||mode==Opening?loopID:(mode==End||mode==Outro)?(g.outcome?24:33):opt.theme);
    pump();paint();pump();
}
#ifndef __XTENSA__
#include "test.inc"
#endif
