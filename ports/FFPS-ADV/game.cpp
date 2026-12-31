#include "game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#define BASE "BinDeck/Games/PIZ/"
#undef NDEBUG
#include <cassert>
#else
#define BASE "/games/PIZ/"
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
enum Page{Warning,Title,MainMenu,Replace,Options,Gallery,Quit,Retro,Recipe,Design,Feed,Intro,Film,Day,Shop,Plan,Parts,Offer,Ready,
          Office,Scare,Lost,Report,Court,Alley,Tape,Result,Arcade,Score,Secret,Ending,Certificate,Credits};
Page page;
constexpr u16 white=0xffff,sky=0x9eff,navy=0x08ca,rose=0xf9d1,blue=0x2214;
constexpr unsigned ok=Start|Hand;
struct Run{
    int cash,spent,rating,profit,claim,visitors;
    u8 day,phase,items[60],mods[60],slots[12],tokens,ads,robots,gear,space,ach,lore,maze,puppet,prize;
    u8 sale[5];
};
struct Save{
    u32 magic,seq;
    Run r;
    u8 vol,music,subs,en,fast,rich,certs,badges,seen,assist;
    u8 settings,controls; // previously padding, keep the old checksum offset
    u32 check;
}s;
Run& r=s.r;
static_assert(sizeof(Save)==200);
bool badSave,paused;
#ifndef __XTENSA__
u8 mock[2][496];
bool storeSector(unsigned i,const void* p){memcpy(mock[i],p,496);return true;}
#endif
u32 hashSave(const Save& v){
    u32 h=2166136261u;auto p=(const u8*)&v;
    for(unsigned i=0;i<__builtin_offsetof(Save,check);i++)h=(h^p[i])*16777619u;
    return h;
}
void save(){
    s.magic=0x315a4950;s.seq++;s.check=hashSave(s);
    alignas(4) u8 slot[496]={};memcpy(slot,&s,sizeof s);
    badSave=!storeSector(s.seq&1,slot);
}
void restore(){
    s={};s.vol=4;s.music=3;s.subs=1;
    FILE* f=fopen(BASE "state.sav","rb");badSave=!f;
    for(int k=0;k<2;k++){
        Save v{};
#ifdef __XTENSA__
        if(!readAt(f,k*512,&v,sizeof v))continue;
#else
        memcpy(&v,mock[k],sizeof v);
#endif
        if(v.magic==0x315a4950&&v.seq>s.seq&&v.check==hashSave(v)&&v.r.day<=6&&v.en<2)s=v;
    }
    if(f)fclose(f);
}
u32 seed=1865387;
int roll(int n){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%n;}
int wrap(int n,int m){return (n%m+m)%m;}
int axis(unsigned k,unsigned a,unsigned b){return int(bool(k&b))-int(bool(k&a));}
int dx(unsigned k){return axis(k,Left,Right);}
int dy(unsigned k){return axis(k,Gas,Brake);}
int count(int bits){int n=0;for(;bits;bits&=bits-1)n++;return n;}
float age,repeat,toast;
const char* note="";
int menu,pausesel,number=-1,item,cell,pick,ending,slide,killer;
bool recPaper();
#include "media.inc"
void enter(Page p,int at=0){page=p;age=0;menu=at;toast=0;repeat=.34f;}
void say(const char* t,float time=1.6f){note=t;toast=time;}
void error(const char* t){say(t);play(22);}
void title(){paused=false;enter(Title);speak(-1);music(17);}
void mainMenu(int at=-1){enter(MainMenu,at<0?(r.day?0:1):at);speak(-1);music(17);}
void cut(int id);
void beginNight();
void beginArcade(int i);
void beginSalvage();
void goDay();
void label(int x,int y,const char* t,int n,u16 c=white){
    text(x,y,t,c);num(x+6*strlen(t),y,n,c);
}
void bar(int x,int y,int w,int h,int value,int total,u16 c){
    fill(x,y,w,h,ink);fill(x,y,w*clamp(value,0,total)/total,h,c);
}
void line(int x,int y,int w,const char* t,bool sel,u16 col=white){
    fill(x,y,w,12,sel?gold:navy);center(y+2,t,sel?ink:col,x+w/2);
}
void footer(const char* t){fill(0,123,240,12,ink);center(126,t,white);}
void checker(u16 a,u16 b,int size=9){
    int d=int(age*8)%(2*size);
    for(int y=0;y<135;y+=size)for(int x=-2*size;x<240;x+=size)
        fill(x+d,y,size,size,((x+y)/size)&1?a:b);
}
#include "business.inc"
#include "office.inc"
#include "salvage.inc"
#include "arcade.inc"
#include "interface.inc"
}
bool typeKey(int i){
    if(i>0&&i<=10){number=i%10;return true;}
    return false;
}
void loading(int){fill(0,0,W,H,0);center(61,"FAZBEAR ENTERTAINMENT",white);}
void bootError(const char* t){fill(0,0,W,H,0);center(62,t,scarlet);}
const char* gameStatus(){return "PIZ FRAME MS";}
void tick(unsigned keys,float dt){
    static int loaded;static unsigned last;
    if(!loaded){restore();loaded=openMedia()?1:-1;last=keys;}
    if(loaded<0){bootError("CHECK GAMES/PIZ");return;}
    dt=clamp(dt,.001f,.25f);
    unsigned tap=keys&~last;last=keys;roll(16);
    if(tap&(Gas|Brake|Left|Right))repeat=.32f;
    else if((repeat-=dt)<0){tap|=keys&(Gas|Brake|Left|Right);repeat=.12f;}
    if(paused){
        pausesel=wrap(pausesel+dy(tap),6);
        if(tap&(Pause|SaveGame))paused=false;
        else if(pausesel>=3&&(dx(tap)||tap&ok)){
            if(pausesel==5)s.assist^=1;
            else{
                auto& v=pausesel==3?s.vol:s.music;
                v=wrap(v+(dx(tap)?dx(tap):1),6);
            }
            if(page!=Court&&r.day)save();
        }
        else if(tap&ok){
            paused=false;
            if(pausesel==1){restore();title();}
            if(pausesel==2){restore();enter(Quit);music(-1);speak(-1);}
        }
    }else if((tap&(Pause|SaveGame))&&page>=Retro&&page!=Parts&&page!=Offer&&page!=Ready){
        pausesel=0;paused=true;
    }else{
        age+=dt;toast-=dt;
        handle(tap,keys,dt);
    }
    number=-1;
#ifndef __XTENSA__
    samplesDue+=int(dt*16000+.5f);
    while(samplesDue>=1024)mix();
#endif
    mix();draw();mix();
}
#ifndef __XTENSA__
#include "test.inc"
#endif
