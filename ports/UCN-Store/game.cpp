#include "game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#define BASE "BinDeck/Games/UCN/"
#undef NDEBUG
#include <cassert>
#else
#define BASE "/games/UCN/"
bool storeSector(unsigned,const void*);
extern "C" void software_reset();
#endif
using std::min;
using std::max;
using std::clamp;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
alignas(4) u16 screen[135][240];
namespace {
#define CUSTOM_MIXER
#include "lcd.inc"
#include "data.inc"
enum Page{Intro,Grid,Profile,Challenges,Offices,Power,Options,Help,Unlocks,Gallery,Ready,Night,Paused,Scare,Lost,Won,Gift,Movie,Lake,Quit};
Page page=Intro,helpBack,after;
constexpr u16 white=0xffff,sky=0x9eff,lime=0xbfe5;
struct Save{
    u32 magic,seq,high,stars,films,best,won,lost;
    u8 levels[50],items[4],en,subs,vol,music,office,pan,flashes,hints;
    u32 check;
}s;
u32 hashSave(const Save& v){
    u32 h=2166136261u;auto p=(const u8*)&v;
    for(unsigned i=0;i<__builtin_offsetof(Save,check);i++)h=(h^p[i])*16777619u;
    return h;
}
static_assert(sizeof(Save)<496);
bool badSave;
#ifndef __XTENSA__
u8 mock[2][496];
bool storeSector(unsigned i,const void* p){memcpy(mock[i],p,496);return true;}
#endif
void save(){
    s.magic=0x314e4355;s.seq++;s.check=hashSave(s);
    alignas(4) u8 slot[496]={};memcpy(slot,&s,sizeof s);
    badSave=!storeSector(s.seq&1,slot);
}
void restore(){
    s={};s.en=systemLocale()==1;s.vol=4;s.music=3;s.subs=s.pan=s.flashes=s.hints=1;
    FILE* f=fopen(BASE "state.sav","rb");
    badSave=!f;
    for(int k=0;k<2;k++){
        Save v{};
#ifdef __XTENSA__
        if(!readAt(f,k*512,&v,sizeof v))continue;
#else
        memcpy(&v,mock[k],sizeof v);
#endif
        if(v.magic==0x314e4355&&v.seq>s.seq&&v.check==hashSave(v)&&v.office<4&&v.en<2)s=v;
    }
    if(f)fclose(f);
}
const char* tr(const char* ru,const char* en){return s.en?en:ru;}
u32 seed=2751879;
int roll(int n){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%n;}
int wrap(int n,int m){return (n%m+m)%m;}
float age,repeat,toast;
const char* note="";
int menu,cell,side=-1,challenge=-1,armed,number=-1,film=-1,prize;
void cut(int,Page);
void enter(Page p,int at=0){page=p;age=0;menu=at;toast=0;repeat=.35f;}
void say(const char* t,float time=1.6f){note=t;toast=time;}
int score(const u8* a){int p=0;for(int i=0;i<50;i++)p+=10*a[i];return p;}
#include "media.inc"
#include "night.inc"
#include "office.inc"
#include "menus.inc"
}
bool typeKey(int i){
    if(page==Night&&active(54)&&(i==38||i==23)){
        if(i==(g.lol==1?23:38)){g.lol++;play(11);}else g.lol=i==38;
        return true;
    }
    if(i>0&&i<=10){number=i%10;return true;}
    return false;
}
void loading(int){fill(0,0,W,H,0);center(61,"ULTIMATE CUSTOM NIGHT",white);}
void bootError(const char* t){fill(0,0,W,H,0);center(62,t,scarlet);}
const char* gameStatus(){return "UCN FRAME MS";}
void tick(unsigned keys,float dt){
    static int loaded;static unsigned last;
    if(!loaded){restore();loaded=openMedia()?1:-1;last=keys;}
    if(loaded<0){bootError("CHECK GAMES/UCN");return;}
    dt=clamp(dt,.001f,.25f);age+=dt;toast-=dt;
    unsigned tap=keys&~last;last=keys;roll(16);
    if(page==Night)simulate(tap,keys,dt);else handle(tap,keys,dt);
    number=-1;
    mix();draw();mix();
}
#ifndef __XTENSA__
#include "test.inc"
#endif
