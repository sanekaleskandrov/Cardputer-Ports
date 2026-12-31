#include "game.h"
#include <algorithm>
#include <iterator>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cassert>
#include "data.h"
#include "clips.h"
#include "motion.h"
#include "library.h"
using namespace std;
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
alignas(4) u16 screen[135][240];
bool exitRequested;
#ifdef __XTENSA__
#define DATA "/games/PVZ/"
namespace FX {bool canMix();}
bool writeLawn(int,const void*,const void*,int);
#else
#define DATA "BinDeck/Games/PVZ/"
FILE* recording;
u8 saves[2][65*512];
bool writeLawn(int bank,const void* hdr,const void* data,int n){
    memcpy(saves[bank]+512,data,n*512);memcpy(saves[bank],hdr,512);return true;
}
#endif
constexpr unsigned Go=Start,Up=Gas,Down=Brake,Prev=Use,Next=Action,Dig=Hand,Grab=Map,
    HelpKey=Horn,Fast=Jump,Sound=Duck,Auto=Collect,Clear=Reset,Num=1u<<22;
unsigned boundKeys(uint64_t d){
    auto k=[&](int i){return (d>>i)&1;};unsigned m=0;
    if(k(30)||k(52))m|=Left;if(k(32)||k(54))m|=Right;
    if(k(16)||k(39))m|=Up;if(k(31)||k(53))m|=Down;
    if(k(41))m|=Go;if(k(55)||k(47))m|=Grab;
    if(k(15))m|=Prev;if(k(17)||k(14))m|=Next;
    if(k(46)||k(13))m|=Dig;if(k(0)||k(24))m|=Pause;
    if(k(35))m|=HelpKey;if(k(33))m|=Fast;if(k(51))m|=Sound;
    if(k(18))m|=Clear;if(k(19))m|=Auto;
    for(int i=1;i<=10;i++)if(k(i))m|=Num<<(i-1);
    return m;
}
namespace {
constexpr int hz=20,cols=9,MaxRows=6;
constexpr int PEA=0,FLOWER=1,CHERRY=2,NUT=3,MINE=4,SNOW=5,CHOMP=6,DOUBLE=7,
    PUFF=8,SUNSH=9,FUME=10,GRAVE=11,HYPNO=12,SHY=13,ICE=14,DOOM=15,
    LILY=16,SQUASH=17,THREE=18,KELP=19,PEPPER=20,SPIKE=21,TORCH=22,TALL=23,
    SEA=24,LAMP=25,CACTUS=26,BLOW=27,SPLIT=28,STAR=29,PUMPKIN=30,MAGNET=31,
    CABBAGE=32,POT=33,CORN=34,COFFEE=35,GARLIC=36,LEAF=37,MARIGOLD=38,MELON=39,
    GATLING=40,TWIN=41,GLOOM=42,CAT=43,WINTER=44,GOLD=45,ROCK=46,COB=47,COPY=48;
constexpr int FLAG=1,CONE=2,POLE=3,BUCKET=4,PAPER=5,DOOR=6,FOOT=7,DANCE=8,
    BACKUP=9,DUCK=10,SNORKEL=11,ZAMBONI=12,SLED=13,DOLPHIN=14,JACK=15,
    BALLOON=16,DIGGER=17,POGO=18,YETI=19,BUNGEE=20,LADDER=21,CATAPULT=22,
    GIANT=23,IMP=24,BOSS=25;
enum Kind {Adventure,Quick,Survive,Mini,Vase,Invasion,Stand};
enum Rule {Normal,War,Bowling,Slot,Rain,Match,Invisible,Stars,Aquarium,Twist,Small,Portal,
    Column,Bobsled,Rush,Whack,Last,War2,Extreme,Pogos,DrZ,ArtNut,Sunny,Unsod,Big,ArtSun,
    AirRaid,IceLane,Gravity,Graves,DigMode,Storm,Drop,Vases,Brains};
enum Page {Home,List,Seeds,Play,Paused,Win,Loss,Help,Book,Shop,Garden,Achievements,Confirm,Quit,Theater,Letter,Article,Speaking,Digging};
// All simulation state is POD: saving includes projectiles, timers and RNG.
struct Cell {
    int8_t type,base,vase;
    bool asleep,grave,ladder;
    int hp,armor,wait,age,anim,ice,crater;
};
struct Zombie {
    int type,row,hp,guard,stun,cold,age,action,hit,phase,gun,warp;
    float x;
    bool ally,metal,angry,mini;
};
struct Shot {float x,y,vx,vy;int kind,damage,life,target;};
struct DropItem {float x,y,stop;int value,life;};
struct Effect {int x,y,id,life;};
struct Battle {
    Kind kind;Rule rule;int level,field,rows,flags,round,waves,wave,timer,ticks,sun,score,goal;
    int row,col,slot,slots,cards[10],cool[10],copy,imitate,conveyor,freeze,wind,flash,sky;
    int mowers[6],brains[6],pending,budget,spawnDelay,combo,held,cannon;
    bool belt,planning,storm;
    u32 rng;
    Cell cells[6][9];Zombie zombies[72];Shot shots[118];DropItem drops[30];Effect effects[24];
};
struct PotPlant {int type,stage,water;};
struct Profile {
    int cleared,coins,slots,bonus,best[7],kills,suns,wins,flowers,grown,visits,flags;
    u32 bought,awards,miniWins,survWins,puzzleWins;
    bool mute,automatic,resume,fast;
    PotPlant pots[32];
};
constexpr int sectors=(sizeof(Battle)+511)/512;
static_assert(sectors<=64);
union Payload {Battle state;u8 data[sectors*512];} payload;
Battle& b=payload.state;
Profile user;
struct Header {char magic[8];u8 bank;u32 seq,hash,length;};
union Record {Header h;u8 bytes[512];} record;
u32 sequence;int activeBank;
bool saveError,ready;
const char *error,*hint;
int hintTime,over,sel,menu,option,sub,clockUI,seedCursor,bookIndex,gardenIndex,heldTime,field=-1;
Page page=Home,previousPage;
float accumulator;
unsigned lastKeys;
alignas(4) u16 bg[135][240],pixels[spritePixels];
FILE* motions;
u8 mist[44][96];
#include "motion.inc"
struct Glyph {u8 width,alpha[36];} font[256];
inline u16 lcd(u16 c){return (c>>8)|(c<<8);}
int rnd(int n){b.rng=b.rng*1664525u+1013904223u;return (b.rng>>8)%max(1,n);}
void msg(const char* s,int t=28){hint=s;hintTime=t;}
void enter(Page p){page=p;sel=0;over=0;hintTime=0;accumulator=0;}
void loadField(int i){
    if(i==field)return;
    auto f=fopen(DATA "LAWNS.BIN","rb");
    if(!f||fseek(f,i*sizeof bg,SEEK_SET)||fread(bg,1,sizeof bg,f)!=sizeof bg)error="LAWNS.BIN";
    if(f)fclose(f);field=i;
    for(auto& row:bg)for(auto& x:row)x=lcd(x);
}
FILE* audio;
struct Voice {int id=-1;unsigned position;};
Voice music,fx[2];
void song(int id){if(id!=music.id)music={id,0};}
void sound(int id,int channel=0){fx[channel]={id,0};}
struct BookPage {u8 pages,pose;char lines[510];} copyText;
int article,leafIndex,talkIndex,lastLine,storedPage=-1;
Page afterTalk;
void readPage(int index){
    if(index==storedPage)return;
    auto f=fopen(DATA "LAWNS.BIN","rb");
    if(!f||fseek(f,(libraryBlock+index)*512,SEEK_SET)||fread(&copyText,512,1,f)!=1)error="LAWNS.BIN";
    if(f)fclose(f);
    copyText.lines[509]=0;storedPage=index;
}
void say(int line){
    talkIndex=line;over=0;
    readPage(4*(75+awardCount)+line);
    sound(copyText.pose==5?s_crazydavecrazy:copyText.pose==10?s_crazydavelong1+line%3:s_crazydaveshort1+line%3);
}
void converse(int first,int last,Page next){
    afterTalk=next;lastLine=last;enter(Speaking);say(first);
}
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
    constexpr int n=512;
#else
    if(!recording)return;
    constexpr int n=320;
#endif
    static int16_t samples[n*4];static int8_t buf[n];
    memset(samples,0,sizeof samples);
    auto fill=[](Voice& voice,int volume,bool loop){
        if(voice.id<0||user.mute||!audio)return;
        auto c=clips[voice.id];
        for(unsigned i=0;i<n;){
            unsigned q=min(n-i,c.length-voice.position);
            if(!q||fseek(audio,c.offset+voice.position,SEEK_SET)||fread(buf,1,q,audio)!=q){voice.id=-1;break;}
            for(unsigned j=0;j<q;j++,i++)samples[4*i]+=buf[j]*volume;
            voice.position+=q;
            if(voice.position==c.length){voice.position=0;if(!loop){voice.id=-1;break;}}
        }
    };
    fill(music,68,true);fill(fx[0],95,false);fill(fx[1],65,false);
    for(int i=0;i<n;i++)samples[4*i+1]=samples[4*i+2]=samples[4*i+3]=samples[4*i];
    effectSamples(samples,n*2);
#ifndef __XTENSA__
    fwrite(samples,4,n*2,recording);
#endif
}
// The first sector is the commit marker. Profile data follows the battle
// in the payload, so changing a garden never invalidates a suspended board.
struct Snapshot {Battle battle;Profile profile;};
constexpr int blocks=(sizeof(Snapshot)+511)/512;
static_assert(blocks<=64);
union Backup {Snapshot s;u8 bytes[blocks*512];} backup;
u32 checksum(){
    u32 h=2166136261u;
    for(u8 v:backup.bytes)h=(h^v)*16777619u;
    return h^record.h.seq^record.h.bank;
}
bool readSave(int k){
#ifdef __XTENSA__
    FILE* f=fopen(DATA "LAWN.SAV","rb");
    if(!f)return false;
    bool ok=!fseek(f,k*65*512,SEEK_SET)&&fread(&record,1,512,f)==512&&
        record.h.seq&&fread(&backup,512,blocks,f)==blocks;
    fclose(f);if(!ok)return false;
#else
    memcpy(&record,saves[k],512);memcpy(&backup,saves[k]+512,sizeof backup);
#endif
    auto& h=record.h;
    return !memcmp(h.magic,"PVZADV01",8)&&h.bank==k&&h.seq&&h.length==sizeof(Snapshot)&&h.hash==checksum();
}
void restore(){
    sequence=0;
    for(int i=0;i<2;i++)if(readSave(i)&&record.h.seq>sequence){
        sequence=record.h.seq;activeBank=i;user=backup.s.profile;b=backup.s.battle;
    }
    if(!sequence){
        user={};user.slots=6;user.automatic=true;user.pots[0]={MARIGOLD+1,1,0};
    }
}
void save(){
    backup.s.battle=b;backup.s.profile=user;auto& h=record.h;
    memcpy(h.magic,"PVZADV01",8);h.bank=1-activeBank;h.seq=sequence+1;h.length=sizeof(Snapshot);h.hash=checksum();
    saveError=!writeLawn(h.bank,&record,&backup,blocks);
    if(!saveError){activeBank=h.bank;sequence=h.seq;}
}
void home(){enter(Home);loadField(9);song(s_crazydave);}
void award(int id){
    if(!(user.awards&(1u<<id))){user.awards|=1u<<id;user.coins+=100;sound(s_achievement);}
}
#include "modes.inc"
#include "play.inc"
#include "controls.inc"
#include "render.inc"
}
void loading(int p){
    memset(screen,0,sizeof screen);tiny(58,57,"PLANTS VS. ZOMBIES",0xa7a4);box(40,76,p*160/100,2,0xa7a4);
}
void bootError(const char* why){
    memset(screen,0,sizeof screen);tiny(20,46,"CHECK GAMES/PVZ",65535);tiny(20,63,why,65535);
}
const char* gameStatus(){return "PVZ MS";}
void tick(unsigned keys,float dt){
    if(!ready){
        ready=true;
        auto f=fopen(DATA "SPRITES.BIN","rb");
        if(!f||fread(pixels,1,sizeof pixels,f)!=sizeof pixels||fread(font,1,sizeof font,f)!=sizeof font)error="SPRITES.BIN";
        if(f)fclose(f);
        audio=fopen(DATA "AUDIO.PCM","rb");if(!audio)error="AUDIO.PCM";
        motions=fopen(DATA "MOTION.BIN","rb");
        if(!motions||fread(mist,1,sizeof mist,motions)!=sizeof mist||!openMotion())error="MOTION.BIN";
        restore();home();
    }
    if(error){bootError(error);if(keys&Pause)exitRequested=true;return;}
    dt=clamp(dt,0.f,.15f);
    unsigned edge=keys&~lastKeys;
    if((keys&(Left|Right|Up|Down))&&keys==lastKeys){
        int prev=heldTime;heldTime+=int(dt*1000);
        if(heldTime>290&&heldTime/110!=prev/110)edge|=keys&(Left|Right|Up|Down);
    }else heldTime=0;
    lastKeys=keys;
    controls(edge);
    accumulator+=dt*hz;
    while(accumulator>=1){
        accumulator-=1;clockUI++;over++;if(hintTime)hintTime--;
        if(page==Play&&!b.planning){
            int count=user.fast?2:1;
            for(int i=0;i<count&&page==Play&&!b.planning;i++)step();
        }
    }
    mix();draw();
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
