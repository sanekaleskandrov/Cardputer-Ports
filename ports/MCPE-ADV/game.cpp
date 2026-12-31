#include "game.h"
#include "resources.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cassert>
using std::min;
using std::max;
using std::clamp;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
alignas(4) u16 screen[135][240];
bool exitRequested;
#ifdef __XTENSA__
#define DATA "/games/MC/"
extern "C" void sound_pump();
namespace FX {bool canMix();}
bool writeWorld(int slot,int bank,const void* metadata,const void* data,int sectors);
#else
#define DATA "BinDeck/Games/MC/"
void sound_pump(){}
FILE* recording;
u8 hostSave[3][2][33*512];
bool writeWorld(int slot,int bank,const void* metadata,const void* data,int sectors){
    auto p=hostSave[slot][bank];
    memcpy(p+512,data,sectors*512);memcpy(p,metadata,512);return true;
}
#endif
enum Key:unsigned {Up=1,Down=2,West=4,East=8,LookU=16,LookD=32,LookW=512,LookE=128,
    Stats=1<<8,Hop=1<<10,Dig=1<<11,Build=1<<12,Bag=1<<13,Craft=1<<14,Okay=1<<15,
    Previous=1<<16,Next=1<<17,Sneak=1<<18,Fly=1<<19,Interact=1<<20,Erase=1<<21};
char typed;
unsigned boundKeys(uint64_t d){
    static uint64_t old;
    constexpr char layout[]=" 1234567890-= " " qwertyuiop[]\\" "  asdfghjkl;' " "   zxcvbnm,./ ";
    constexpr char shifted[]=" !@#$%^&*()_+ " " QWERTYUIOP{}|" "  ASDFGHJKL:\" " "   ZXCVBNM<>? ";
    typed=0;
    for(int i=1;i<56;i++)if(((d&~old)>>i)&1 && (layout[i]!=' '||i==55))
        typed=(d&(1ULL<<29))?shifted[i]:layout[i];
    old=d;
    auto k=[&](int i){return (d>>i)&1;};unsigned b=0;
    for(int i=1;i<=10;i++)if(k(i))b|=1u<<(21+i);
    if(k(16))b|=Up;if(k(31))b|=Down;if(k(30))b|=West;if(k(32))b|=East;
    if(k(22)||k(39))b|=LookU;if(k(37)||k(53))b|=LookD;
    if(k(36)||k(52))b|=LookW;if(k(38)||k(54))b|=LookE;
    if(k(55))b|=Hop;if(k(41))b|=Okay;if(k(33))b|=Dig;if(k(34))b|=Build;
    if(k(17))b|=Bag;if(k(47))b|=Craft;if(k(15))b|=Previous;if(k(14))b|=Next;
    if(k(46))b|=Sneak;if(k(45))b|=Fly;if(k(18))b|=Interact;
    if(k(0)||k(24))b|=Pause;if(k(13))b|=Erase;
    if(k(35))b|=Stats;
    return b;
}
namespace {
constexpr float pi=3.14159265f;
constexpr int W=240,H=135,editMax=4096,waterline=28;
constexpr u16 white=0xffff,black=0,grey=0x9cf3,gold=0xff46,green=0x8769,red=0xfa69;
inline u16 lcd(u16 n){return (n<<8)|(n>>8);}
inline float sq(float x){return x*x;}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline int floori(float x){return int(x)-(x<int(x));}
inline u32 scramble(u32 k){k^=k>>16;k*=0x7feb352du;k^=k>>15;k*=0x846ca68bu;return k^(k>>16);}
u32 rng=1541;
int rnd(int n){rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
enum Item {Air,Grass,Dirt,Stone,Cobble,Log,Leaves,Sand,Water,Bedrock,CoalOre,IronOre,DiamondOre,
    BlueFlower,Flower,Plank,Glass,Bench,Furnace,Torch,Brick,Books,Moss,Obsidian,Sponge,Wool,Ice,Snow,
    Gravel,GoldOre,IronBlock,GoldBlock,GemBlock,TNT,Glow,Pumpkin,Pine,Birch,Cactus,Pink,Blue,Brown,
    Lime,Yellow,Magenta,SkyBlue,DarkBrick,Nether,Lava,Reed,Smooth,RedOre,Lapis,Rock,
    Stick,Diamond,Iron,Coal,WoodPick,StonePick,IronPick,GemPick,WoodSword,StoneSword,IronSword,GemSword,
    WoodAxe,StoneAxe,IronAxe,GemAxe,Apple,Pork,Steak,Bread,Bow,Flint,ItemCount};
static_assert(ItemCount==76);
constexpr const char* names[]={
    "Hand","Grass Block","Dirt","Stone","Cobblestone","Oak Wood","Leaves","Sand","Water","Bedrock",
    "Coal Ore","Iron Ore","Diamond Ore","Cyan Flower","Dandelion","Wood Planks","Glass","Crafting Table",
    "Furnace","Torch","Bricks","Bookshelf","Moss Stone","Obsidian","Sponge","White Wool","Ice","Snow",
    "Gravel","Gold Ore","Iron Block","Gold Block","Diamond Block","TNT","Glowstone","Pumpkin","Spruce Wood",
    "Birch Wood","Cactus","Pink Wool","Blue Wool","Brown Wool","Lime Wool","Yellow Wool","Magenta Wool",
    "Light Blue Wool","Stone Bricks","Nether Brick","Lava","Sugar Cane","Smooth Stone","Redstone Ore",
    "Lapis Ore","Netherrack","Stick","Diamond","Iron Ingot","Coal","Wooden Pickaxe","Stone Pickaxe",
    "Iron Pickaxe","Diamond Pickaxe","Wooden Sword","Stone Sword","Iron Sword","Diamond Sword",
    "Wooden Axe","Stone Axe","Iron Axe","Diamond Axe","Apple","Raw Porkchop","Cooked Porkchop","Bread",
    "Bow","Flint and Steel"};
static_assert(sizeof names/sizeof(*names)==ItemCount);
struct Art {
    u16 palette[256];u8 faces[54][3],font[128][8],tex[texCount][256],icons[76][256],skin[6][2048];
    u8 slot[400],outline[576],empty[81],heart[81],half[81],dirt[256];
    u8 sound[2][252],button[2][429],pause[144],bubble[81];
} art;
static_assert(sizeof(Art)==((artSize+1)&~1));
struct MenuArt {
    u8 logo[98*25],tile[3][56*56],tabs[4][24*24],close[14*14],world[28*21];
};
static_assert(sizeof(MenuArt)==menuSize);
struct Clip {unsigned pos,len;} clips[soundCount];
struct Voice {int id=-1;unsigned at;int gain;};
Voice voices[3];
FILE* audio;
bool muted;
const char* error;
void play(int id,int ch=0,int gain=95){voices[ch]={id,0,gain};}
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    // The previous image is already on the LCD. Reuse it for mixing.
    auto samples=reinterpret_cast<int16_t*>(screen);auto scratch=reinterpret_cast<int8_t*>(samples+2048);
    memset(samples,0,4096);unsigned count=1024;
#ifndef __XTENSA__
    count=640;
#endif
    bool active=false;
    for(auto& v:voices)if(v.id>=0){
        Clip c=clips[v.id];unsigned size=min(c.len-v.at,count);
        if(!muted && !fseek(audio,c.pos+v.at,SEEK_SET) && fread(scratch,1,size,audio)==size){
            for(unsigned i=0;i<size;i++)samples[2*i]+=scratch[i]*v.gain;
            active=true;
        }
        v.at+=size;if(v.at>=c.len)v.id=-1;
    }
    if(active){
        for(unsigned i=0;i<count;i++)samples[i*2+1]=samples[i*2];
        effectSamples(samples,count);
    }
#ifndef __XTENSA__
    if(recording)fwrite(samples,4,count,recording);
#endif
}
enum State {Title,Worlds,Create,Options,Help,Playing,Inventory,Recipes,Paused,Dead,Confirm,Join,ExitGame};
State state=Title,returnTo=Title;
int focus,slot,quality=1,distance=20,lookRate=2;
bool showStats;
int fps;
unsigned previous;
float age,clockTime,noticeTime;
const char* notice;
void notify(const char* msg){notice=msg;noticeTime=1.6f;}
void enter(State s,int i=0){state=s;focus=i;age=0;}
struct Player {
    char magic[8];u8 slot,bank,creative,selected;
    u32 serial,seed,edits,check;
    float x,y,z,yaw,pitch,time;
    int hp;u8 belt[9],flying,detail,range,speed,mute;
    u16 items[ItemCount],wear[12];
    u8 stats;
    char name[17];
    char seedText[25];
    u8 spawnX,spawnY,spawnZ;
};
union Record {Player p;u8 bytes[512];};
static_assert(sizeof(Record)==512);
Record current;
Player& p=current.p;
struct Slot {unsigned serial,seed;int bank;bool creative;char name[17],seedText[25];} slots[3];
char newName[17]="My World";
char seedInput[25];
unsigned edits[editMax];
bool readBank(int i,int bank,Record& r,bool data){
#ifdef __XTENSA__
    char path[]=DATA "WORLD1.SAV";path[sizeof(path)-6]='1'+i;
    auto file=fopen(path,"rb");if(!file)return false;
    bool ok=!fseek(file,bank*33*512,SEEK_SET) && fread(r.bytes,1,512,file)==512;
    if(data && ok && r.p.edits<=editMax)ok=fread(edits,4,r.p.edits,file)==r.p.edits;
    fclose(file);return ok;
#else
    auto src=hostSave[i][bank];memcpy(r.bytes,src,512);
    if(data && r.p.edits<=editMax)memcpy(edits,src+512,r.p.edits*4);
    return true;
#endif
}
u32 checksum(Record r){
    r.p.check=0;unsigned hash=2166136261u;
    for(auto b:r.bytes)hash=(hash^b)*16777619u;
    for(unsigned i=0;i<r.p.edits;i++)hash=(hash^edits[i])*16777619u;
    return hash;
}
bool valid(const Player& a,int i,int bank){
    if(memcmp(a.magic,"MCPE030!",8)||a.slot!=i||a.bank!=bank||!a.serial||a.edits>editMax||
       a.selected>=9||a.hp<0||a.hp>20||!(a.x>=0 && a.x<256 && a.y>=0 && a.y<130 && a.z>=0 && a.z<256))return false;
    for(auto b:a.belt)if(b>=ItemCount)return false;
    if(a.name[16] || a.seedText[24])return false;
    for(char c:a.name)if(c && (c<32 || c>126))return false;
    for(char c:a.seedText)if(c && (c<32 || c>126))return false;
    return true;
}
void scan(){
    for(int i=0;i<3;i++)for(int b=0;b<2;b++){
        Record r;auto& a=r.p;
        if(readBank(i,b,r,true)&&valid(a,i,b)&&a.serial>slots[i].serial&&checksum(r)==a.check){
            slots[i]={a.serial,a.seed,b,bool(a.creative)};
            memcpy(slots[i].name,a.name,sizeof a.name);
            memcpy(slots[i].seedText,a.seedText,sizeof a.seedText);
        }
    }
}
float saveTimer;
bool save(){
    auto& s=slots[slot];p.slot=slot;p.bank=1-s.bank;p.serial=s.serial+1;
    p.detail=quality;p.range=distance;p.speed=lookRate;p.mute=muted;
    p.stats=showStats;
    p.check=checksum(current);saveTimer=60;
    if(!writeWorld(slot,p.bank,current.bytes,edits,(p.edits+127)/128)){
        notify("Save failed - check SD");return false;
    }
    s={p.serial,p.seed,p.bank,bool(p.creative)};
    memcpy(s.name,p.name,sizeof p.name);memcpy(s.seedText,p.seedText,sizeof p.seedText);return true;
}
#include "world.inc"
#include "play.inc"
#include "render.inc"
#include "gui.inc"
void init(){
    auto f=fopen(DATA "ART.BIN","rb");
    if(!f || fread(&art,1,artSize,f)!=artSize){error="ART.BIN";return;}
    fclose(f);audio=fopen(DATA "SOUND.PCM","rb");
    for(auto& face:art.faces)for(auto texture:face)if(texture>=cracks){error="ART.BIN";return;}
    if(!audio || fread(clips,sizeof(Clip),soundCount,audio)!=soundCount){error="SOUND.PCM";return;}
    scan();
    int recent=-1;
    for(int i=0;i<3;i++)if(slots[i].serial && (recent<0 || slots[i].serial>slots[recent].serial))recent=i;
    if(recent>=0){
        Record r;if(readBank(recent,slots[recent].bank,r,false)){
            quality=clamp<int>(r.p.detail,0,2);distance=clamp<int>(r.p.range,12,24);
            lookRate=clamp<int>(r.p.speed,1,4);muted=r.p.mute;showStats=r.p.stats;
        }
    }
}
}
void bootError(const char* msg){
    memset(screen,0,sizeof screen);
    for(int i=0;i<240;i++)screen[55][i]=lcd(red);
    #include "font.inc"
    auto label=[](const char* s,int y,u16 c){
        int x=120-3*int(strlen(s));
        for(;*s;s++,x+=6){
            auto k=strchr(alphabet,*s);if(!k)continue;
            for(int j=0;j<5;j++)for(int b=0;b<7;b++)
                if(letters[k-alphabet][j]&(1<<b))dot(x+j,y+b,c);
        }
    };
    label(msg,62,red);label("CHECK GAMES/MC",78,white);
}
void loading(int){memset(screen,0,sizeof screen);}
const char* gameStatus(){return error?error:"MCPE";}
void tick(unsigned keys,float dt){
    static bool started=false;
    if(!started){started=true;init();}
    if(error){bootError(error);return;}
    static int frames;
    static float interval;
    if(state==Playing){
        if(keys&~previous&Stats)showStats=!showStats;
        interval+=dt;frames++;
        if(interval>=1){fps=int(frames/interval+.5f);interval=0;frames=0;}
    }else{interval=0;frames=0;}
    dt=clamp(dt,.001f,.12f);age+=dt;clockTime+=dt;noticeTime-=dt;
    update(keys,keys&~previous,dt);previous=keys;mix();draw();
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
