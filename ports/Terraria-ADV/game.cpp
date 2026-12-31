#include "game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cmath>
#ifndef __XTENSA__
#define BASE "BinDeck/Games/TER/"
#undef NDEBUG
#include <cassert>
#include <map>
#include <array>
#else
#define BASE "/games/TER/"
extern "C" void software_reset();
bool writePage(FILE*,int,int,const void*);
#endif
using std::min;
using std::max;
using std::clamp;
using std::abs;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
using i16=int16_t;
alignas(4) u16 screen[135][240];
namespace {
#include "lcd.inc"
#include "art.inc"
constexpr int MW=4200,MH=1200,CW=28,CH=16,Chunks=11250;
constexpr u16 white=0xffff,sky=0x9e9f,yellow=0xff4b,lav=0xcdff,blue=0x2191;
enum Page{Title,Slots,Create,Confirm,Play,Paused,Pack,Craft,Atlas,Journal,Shop,Stash,Dead,Help,Options,Victory,Quit,Failure,Book,Workshop,Ending,Details,Bestiary};
constexpr int Capacity=255,LastItem=6195,MaxRecipes=3800;
constexpr unsigned LibraryKey=1u<<31;
bool libraryKey;
Page page=Title,back=Title;
struct Box{u16 x,y;u8 id[12];u16 qty[12];};
struct Fixture{u16 x,y,item;};
struct State{
    u32 seq,seed,coins,kills;
    float time,x,y;
    u16 day,hp,maxhp,mp,maxmp,spawnX,spawnY,bosses,orbCount;
    u8 style,en,music,volume,hints,slot,bar[10],equipped[8],town,flags;
    u16 qty[Capacity],houseX[2],houseY[2];
    u8 looted[22],seen[(Chunks+7)/8],version[(Chunks+3)/4];
    Box boxes[18];
    float potion,owl,regen,skin;
    u16 extra[Capacity-ItemCount];
    u32 progress;
    Fixture fixtures[228];
    u16 wave,killed,altarCount,summonId;
    float eventTime,lunarTime;
    struct Wire{u16 x,y;} wires[96];
    float swift,gills,obsidian,archery,magicPower,spelunker;
    u16 homes[10][2],timerX,timerY;
}s;
constexpr int statePages=(sizeof(State)+479)/480;
static_assert(statePages<=16);
struct Body{float x,y,vx,vy;};
struct Mob:Body{float timer,hit,cool;int type,hp,life,phase;};
struct Shot:Body{float timer;int power,style;};
struct Particle:Body{float age;u16 color;int amount;};
struct Player:Body{
    float grace,swing,use,fall,breath,regen,magic,air,coyote,hookX,hookY;
    int face,cx,cy,tool,jumps;
    bool ground,hook,swingLeft;
}p;
Mob mobs[14],boss,twin;
Shot shots[32];Particle dust[40];
int slot,menu,number=-1,phase,container,npc,recipeCount,chosen,buildStyle;
int mapX,mapY;
float age,anim,toast,repeat,mobClock,saveClock,starClock,deathTime,flowClock;
float summonClock,wireClock,bite,castX,castY,timerClock;
bool inWorld,dirty,fault,manualAim;
const char* note="";
u32 rng=15485863,worldSeed=2829;
u32 hash32(u32 n){n=(n^(n>>16))*0x7feb352du;n=(n^(n>>15))*0x846ca68bu;return n^(n>>16);}
int roll(int n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return int(rng%n);}
int wrap(int n,int m){return (n%m+m)%m;}
float sq(float v){return v*v;}
float dist(float x,float y){return sq(x-p.x)+sq(y-p.y);}
int tx(){return int(p.x);}
int ty(){return int(p.y-.05f);}
bool night(){return s.time<4.5f||s.time>=19.5f;}
const char* tr(const char* ru,const char* en){return s.en?en:ru;}
const char* label(int id);
char notice[40];
void say(const char* msg,float t=1.8f){strncpy(notice,msg,38);notice[38]=0;note=notice;toast=t;}
void enter(Page v,int i=0){page=v;menu=i;age=0;repeat=.32f;toast=0;}
bool ok(unsigned k){return k&(Start|Action|Hand);}
int step(unsigned k){return !!(k&(Brake|Right))-!!(k&(Gas|Left));}
void nav(unsigned k,int count){int d=step(k);if(d){menu=wrap(menu+d,count);play(sMenu_Tick);}}
void volume(){musicVolume=s.music;fxVolume=s.volume;}
FILE *art,*world,*file,*library;
struct Landscape{u16 pal[256];u8 pixels[208*72];};
alignas(4) Landscape bg[2];
alignas(4) u16 sprites[resident],overlay[187*55],secondary[67*65];
int scenery=-1,cached=-1,alternate=-1;
#include "world.inc"
#include "library.inc"
#include "items.inc"
#include "workshop.inc"
#include "play.inc"
#include "menus.inc"
#include "draw.inc"
bool openGame(){
    art=fopen(BASE "art.bin","rb");audio=fopen(BASE "audio.bin","rb");world=fopen(BASE "world.bin","rb");
    library=fopen(BASE "items.bin","rb");
    u16 header[8];
    if(!readAt(library,0,header,10)||memcmp(header,"LIB3",4)||header[2]!=LastItem||header[3]>MaxRecipes||!header[3]||header[4]!=696)return false;
    formulaCount=header[3];
    if(!readAt(art,0,sprites,sizeof sprites)||!readAt(audio,0,clips,sizeof clips)||
       !readAt(world,0,header,sizeof header)||memcmp(header,"TER2",4)||
       header[2]!=MW||header[3]!=MH||header[6]!=CW||header[7]!=CH)return false;
    for(int id=0;id<logoPic;id++){
        auto a=pics[id];unsigned n=sprites[a.off];
        if(!n||n>16||a.off+1+n+(a.w*a.h+3)/4!=pics[id+1].off)return false;
    }
    if(fseek(audio,0,SEEK_END))return false;
    for(int i=0;i<=sItem_11;i++)if(!clips[i].size||clips[i].offset>u32(ftell(audio))||
        clips[i].size>u32(ftell(audio))-clips[i].offset)return false;
    s.en=systemLocale()==1;s.music=3;s.volume=4;s.hints=1;volume();backgroundAudio(s6);
    scanSaves();return true;
}
}
bool typeKey(int i){
    if(i==20){libraryKey=true;return true;}
    if(i>0&&i<=10){number=i%10;return true;}
    return false;
}
void loading(int v){fill(0,0,W,H,0);center(57,"TERRARIA",mint);fill(49,77,v*142/100,3,mint);}
void bootError(const char* s){fill(0,0,W,H,0);center(63,s,scarlet);}
const char* gameStatus(){return "TERRARIA FRAME MS";}
void tick(unsigned keys,float dt){
    static int loaded;static unsigned last;
    if(!loaded){loaded=openGame()?1:-1;last=keys;}
    if(loaded<0){bootError("CHECK GAMES/TER");return;}
    dt=clamp(dt,.001f,.18f);age+=dt;anim+=dt;toast-=dt;roll(16);
    unsigned tap=keys&~last;last=keys;
    if(libraryKey){tap|=LibraryKey;libraryKey=false;}
    if(page!=Play){
        if(keys&(Left|Right|Gas|Brake)){
            repeat-=dt;if(repeat<=0){tap|=keys&(Left|Right|Gas|Brake);repeat=.123f;}
        }else repeat=.32f;
    }
    if(page==Play)simulate(tap,keys,dt);else handle(tap,keys,dt);
    number=-1;
    if(fault&&page!=Failure)enter(Failure);
    pump();draw();pump();
}
#ifndef __XTENSA__
#include "test.inc"
#endif
