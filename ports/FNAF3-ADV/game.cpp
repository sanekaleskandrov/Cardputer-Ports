#include "game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#define BASE "BinDeck/Games/FN3/"
#undef NDEBUG
#include <cassert>
#else
#define BASE "/games/FN3/"
bool storeSector(unsigned,const void*);
extern "C" void software_reset();
#endif
using std::max;
using std::min;
using std::clamp;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
alignas(4) u16 screen[135][240];
namespace {
#define CUSTOM_MIXER
#include "lcd.inc"
#include "data.inc"
enum Page{Intro,Title,Confirm,Ad,Ready,Night,Paused,Help,Options,Extras,Gallery,Cheats,
          ArcadeList,Arcade,Follow,Scare,Lost,Won,Ending,Fire,Rare,Quit};
Page page=Intro,helpBack=Title;
constexpr u16 white=0xffff,green=0xcf64,ice=0xbff6;
struct Save{
    u32 magic,seq;
    u8 night,stars,secrets,cheats,en,vol,music,subs,hints,flash,calls,started;
    u32 check;
}s;
bool badSave;
#ifndef __XTENSA__
u8 mock[2][496];
bool storeSector(unsigned i,const void* p){memcpy(mock[i],p,496);return true;}
#endif
u32 checksum(const Save& v){
    auto b=(const u8*)&v;u32 h=2166136261u;
    for(unsigned i=0;i<__builtin_offsetof(Save,check);i++)h=(h^b[i])*16777619u;
    return h;
}
void save(){
    s.magic=0x01334e46;s.seq++;s.check=checksum(s);
    alignas(4) u8 slot[496]={};memcpy(slot,&s,sizeof s);
    badSave=!storeSector(s.seq&1,slot);
}
void restore(){
    s={};s.night=1;s.vol=5;s.music=3;s.en=systemLocale()==1;s.subs=s.hints=s.flash=s.calls=1;
    FILE* f=fopen(BASE "state.sav","rb");badSave=!f;
    for(int k=0;k<2;k++){
        Save v{};
#ifdef __XTENSA__
        if(!readAt(f,k*512,&v,sizeof v))continue;
#else
        memcpy(&v,mock[k],sizeof v);
#endif
        if(v.magic==0x01334e46&&v.night>=1&&v.night<=5&&v.en<=1&&v.seq>s.seq&&v.check==checksum(v))s=v;
    }
    if(f)fclose(f);
}
const char* tr(const char* ru,const char* en){return s.en?en:ru;}
u32 seed=0x35fe9;
int roll(int n){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%n;}
int wrap(int v,int n){return (v+n)%n;}
int menu,number=-1,night=1,selected,kind,variant;
float age,toast;
const char* note="";
void say(const char* str,float t=1.5f){note=str;toast=t;}
void enter(Page p,int at=0){page=p;age=0;menu=at;toast=0;}
#include "media.inc"
void audioOff(){music(-1);speak(-1);channels[2]={};}
void title(int i=0){audioOff();enter(Title,i);music(60,68);}
void ready(int n){night=n;audioOff();enter(Ready);play(15);}
unsigned fxSeed=411;
void snow(int count){
    for(int i=0;i<count;i++){
        fxSeed=fxSeed*1664525u+1013904223u;
        int j=(fxSeed>>16)%32400;
        screen[j/240][j%240]^=u16((fxSeed&1)?0x8421:0x4208);
    }
}
bool confirm(unsigned t){return t&(Start|Action|Hand);}
void navigate(unsigned t,int count){
    int step=(!!(t&(Brake|Right)))-(!!(t&(Gas|Left)));
    if(step){menu=wrap(menu+step,count);play(74);}
}
#include "night.inc"
#include "arcade.inc"
#include "render.inc"
#include "menu.inc"
}
bool typeKey(int i){
    if(i>0&&i<=10){number=i%10;return true;}
    return false;
}
void loading(int){fill(0,0,W,H,0);center(62,"FIVE NIGHTS AT FREDDY'S 3",green);}
void bootError(const char* t){fill(0,0,W,H,0);center(62,t,scarlet);}
const char* gameStatus(){return "FNAF3 FRAME MS";}
void tick(unsigned keys,float dt){
    static int loaded;static unsigned last;
    if(!loaded){restore();loaded=openMedia()?1:-1;last=keys;}
    if(loaded<0){bootError("CHECK GAMES/FN3");return;}
    dt=clamp(dt,.001f,.25f);age+=dt;toast-=dt;
    unsigned tap=keys&~last;last=keys;roll(16);
    if(page==Night)simulate(tap,keys,dt);
    else if(page==Arcade||page==Follow)retro(tap,keys,dt);
    else handle(tap,dt);
    number=-1;mix();draw();mix();
}
#ifndef __XTENSA__
#include "test.inc"
#endif
