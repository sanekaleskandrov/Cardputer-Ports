#include "game.h"
#include <algorithm>
#include <iterator>
#include <cstdio>
#include <cstring>
#include <cassert>
#include "data.h"
using namespace std;
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
alignas(4) u16 screen[135][240];
bool exitRequested;
#ifdef __XTENSA__
#define DATA "/games/FNAF/"
namespace FX {bool canMix();}
bool writeNight(int,const void*,const void*);
#else
#define DATA "BinDeck/Games/FNAF/"
FILE* recording;
u8 saves[2][1024];
bool writeNight(int b,const void* hdr,const void* data){
    memcpy(saves[b]+512,data,512);memcpy(saves[b],hdr,512);return true;
}
#endif
constexpr unsigned Go=Start,Up=Gas,Down=Brake,Flip=Map,LD=Use,RD=Action,LL=Hand,RL=Collect,
    Help=Horn,Mute=Jump,Sound=Reload,Season=Reset,Num=1u<<21;
unsigned boundKeys(uint64_t d){
    auto key=[&](int i){return (d>>i)&1;};unsigned m=0;
    if(key(30)||key(52))m|=Left;if(key(32)||key(54))m|=Right;
    if(key(16)||key(39))m|=Up;if(key(31)||key(53))m|=Down;
    if(key(41))m|=Go;if(key(55))m|=Flip;
    if(key(15))m|=LD;if(key(17))m|=RD;
    if(key(45))m|=LL;if(key(47))m|=RL;
    if(key(0)||key(24))m|=Pause;
    if(key(35))m|=Help;if(key(51))m|=Mute;
    if(key(48))m|=Sound;
    if(key(19))m|=Season;
    for(int i=1;i<=11;i++)if(key(i))m|=Num<<(i-1);
    return m;
}
namespace {
enum Page {Warning,Title,Confirm,Ad,Intro,Office,Scare,Static,GameOver,Dawn,End,Custom,
           Options,Unlocks,Paused,Guide,Quit,Creepy,Waiting};
struct Profile {
    int night=1,stars=0,ai[4]={1,3,3,1},language=7;
    bool full=true,perspective=true,shake=true,subs=true,forced=true,mute=false;
    bool unlimited=false,fast=false,radar=false,toys[4]={},halloween=false;
} user;
struct Shift {
    int night,elapsed,hour,power,ai[4],room[3],camera,pan,target,flip,light;
    int gate[2],fox,foxDelay,cool,freddyDelay,breach,black,blackTime,glitchTime;
    int gold,shake,roll,viewAge,hallucination;
    bool closed[2],raised,phone,seen[2];
} b;
Page page=Warning,previous;
const char* error;
u32 seed=317,seq,held,lastKeys;
int age,sel,menu,pausedSel,attacker,bank;
float accumulator;
bool ready,saveError;
int randomN(int n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
void enter(Page p,int at=0){page=p;age=0;sel=at;}
union Header {
    struct {char magic[8];u32 bank,seq,hash;} h;
    u8 raw[512];
} hdr;
alignas(4) u8 payload[512];
static_assert(sizeof(Profile)<=512);
u32 checksum(){
    u32 h=2166136261u;
    for(u8 v:payload)h=(h^v)*16777619u;
    return h^hdr.h.seq^hdr.h.bank;
}
void save(){
    memset(payload,0,512);memcpy(payload,&user,sizeof user);
    memcpy(hdr.h.magic,"FNAFADV1",8);hdr.h.bank=bank^1;hdr.h.seq=seq+1;
    hdr.h.hash=checksum();
    saveError=!writeNight(bank^1,&hdr,payload);
    if(!saveError){seq++;bank^=1;}
}
void restore(){
    user=Profile{};seq=bank=0;
#ifdef __XTENSA__
    FILE* f=fopen(DATA "NIGHT.SAV","rb");
    if(!f){saveError=true;return;}
#endif
    for(int k=0;k<2;k++){
#ifdef __XTENSA__
        if(fseek(f,1024*k,SEEK_SET)||fread(&hdr,512,1,f)!=1||fread(payload,512,1,f)!=1)continue;
#else
        memcpy(&hdr,saves[k],512);memcpy(payload,saves[k]+512,512);
#endif
        if(memcmp(hdr.h.magic,"FNAFADV1",8)||hdr.h.bank!=unsigned(k)||hdr.h.seq<=seq||hdr.h.hash!=checksum())continue;
        Profile v;memcpy(&v,payload,sizeof v);
        if(v.night<1||v.night>5||unsigned(v.language)>=11||unsigned(v.stars)>3)continue;
        user=v;seq=hdr.h.seq;bank=k;
    }
#ifdef __XTENSA__
    fclose(f);
#endif
}
FILE *audio,*graphics,*subtitles;
struct Voice {int id=-1;unsigned position=0;int volume=0;bool loop=false;};
enum Channel {Bed,Phone,Motor,Noise,Fx,Steps,Ambient,Surprise,Eerie,Robot,Run};
Voice voices[11];
void play(int id,int ch=Fx,int vol=100,bool repeat=false){voices[ch]={id,0,vol,repeat};}
void stop(){for(auto& v:voices)v=Voice{};}
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
    constexpr unsigned n=1024;
#else
    if(!recording)return;
    constexpr unsigned n=640;
#endif
    static int16_t samples[n*2];static int8_t pcm[n];static int total[n];
    memset(total,0,sizeof total);
    if(page!=Paused&&!(page==Guide&&previous==Paused))for(auto& v:voices){
        if(v.id<0)continue;
        auto clip=clips[v.id];
        for(unsigned i=0;i<n;){
            unsigned q=min(n-i,clip.length-v.position);
            if(!q||fseek(audio,clip.offset+v.position,SEEK_SET)||fread(pcm,1,q,audio)!=q){v.id=-1;break;}
            for(unsigned j=0;j<q;j++,i++)total[i]+=int(pcm[j])*v.volume;
            v.position+=q;
            if(v.position==clip.length){v.position=0;if(!v.loop){v.id=-1;break;}}
        }
    }
    for(unsigned i=0;i<n;i++)samples[2*i]=samples[2*i+1]=user.mute?0:clamp(total[i],-32000,32000);
    effectSamples(samples,n);
#ifndef __XTENSA__
    fwrite(samples,4,n,recording);
#endif
}
void home(){
    stop();play(35,Bed,96,true);play(34,Noise,24,true);enter(Title);menu=user.night>1?1:0;
}
#include "play.inc"
#include "controls.inc"
#include "render.inc"
void displayOrder(){
#ifdef __XTENSA__
    for(auto& row:screen)for(auto& p:row)p=__builtin_bswap16(p);
#endif
}
}
void loading(int p){
    memset(screen,0,sizeof screen);center(55,"FIVE NIGHTS AT FREDDY'S");box(40,76,p*160/100,2,65535);displayOrder();
}
void bootError(const char* why){
    memset(screen,0,sizeof screen);center(46,"CHECK GAMES/FNAF");center(63,why);displayOrder();
}
const char* gameStatus(){return "FNAF MS";}
void tick(unsigned keys,float dt){
    if(!ready){
        ready=true;
        graphics=fopen(DATA "VIEWS.BIN","rb");audio=fopen(DATA "AUDIO.PCM","rb");subtitles=fopen(DATA "CAPTIONS.BIN","rb");
        char id[8];
        if(!graphics||fread(id,1,8,graphics)!=8||memcmp(id,"FNAF206A",8))error="VIEWS.BIN";
        if(!audio)error="AUDIO.PCM";if(!subtitles)error="CAPTIONS.BIN";
        restore();enter(Warning);
    }
    if(error){bootError(error);if(keys&Pause)exitRequested=true;return;}
    dt=clamp(dt,0.f,.25f);
    unsigned edge=keys&~lastKeys;
#ifdef __XTENSA__
    if(edge)seed^=u32(dt*10000000)+age;
#endif
    if(keys==lastKeys){
        unsigned old=held;held+=int(dt*1000);
        if(held>290&&held/110!=old/110)edge|=keys&(Up|Down|Left|Right);
    }else held=0;
    lastKeys=keys;controls(edge);
    accumulator+=dt*100;
    while(accumulator>=.99999f){accumulator-=1;age+=10;step();}
    mix();draw();displayOrder();
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
