#include "game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#define BASE "BinDeck/Games/SDV/"
#undef NDEBUG
#include <cassert>
#else
#define BASE "/games/SDV/"
bool storeSector(unsigned,const void*);
bool storeStory(unsigned,const void*);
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
struct Area{u32 pos;u8 w,h,x,y;u16 first,count;};
struct Gate{int16_t x,y;u8 zone,x2,y2,door;};
struct Crop{u8 season,reg;u16 cost;u8 count,phase[5];};
struct Item{const char* name;int price;};
#include "world.inc"
#include "goods.inc"
#include "events.inc"
constexpr int N=sizeof items/sizeof(Item),people=29;
constexpr int Wood=62,Stone=63,Fiber=64;
constexpr int Copper=65,Coal=68,Diamond=69,Fish=70,Egg=88,Milk=89,Bar=92;
constexpr unsigned OK=Start|Hand;
constexpr u16 brown=0x69c2,edge=0x4121,cream=0xfe91,honey=0xfcc6,red=0xc944,green=0x3c46;
enum Mode{Splash,Title,Create,Replace,Letter,Play,Bag,PauseMenu,MapView,Store,Dialog,Fishing,Sleep,Report,Journal,Make,Bundle,Victory,Help,Friends,Lift,Ship,Gift,Festival,Scene,Book,Project,Puzzle,Voyage};
enum Tool{Hoe,Can,Axe,Pick,Scythe,Rod,Sword,Seeds};
struct Plot{
    u8 p[3];
    int data()const{return p[0]+256*p[1]+65536*p[2];}
    int pos()const{return data()&8191;}
    int crop()const{return (data()>>13&31)-1;}
    int days()const{return data()>>18&31;}
    bool wet()const{return p[2]&128;}
    void set(int loc,int c,int d,bool water){
        int n=loc|((c+1)<<13)|(d<<18)|(int(water)<<23);
        for(int i=0;i<3;i++)p[i]=n>>(8*i);
    }
};
struct State{
    u32 sig,seq,money,shipped,talked,given;
    u16 day,time,energy,hp,harvest,fish,kills,water;
    u8 zone,x,y,dir,style,tool,seed,level,deep,volume,fx;
    u8 owned,animals,produce,bundles,upgrade,sprinklers,skill[5];
    u8 inventory[104],friendship[people],removed[32],foraged[10];
    Plot plots[80];
    u8 event,won,request,delivered;
    u16 eggs;
    u32 check;
}s;
static_assert(sizeof(State)<=496);
struct Chapter{
    u32 seq,link,met,flags;
    u8 seen[32],answers[16],quests[17],letters[8],nuts[9],extra[N-104],friends[16];
    u8 total,spent,fish,harvest,gourmet,crystals,birdie,boat,repairs,witch,qi,skull,depth,spouse,joja;
    u8 candles,seed,islandFish,donations,slimes,bridge,volcano,lab,job,parrot,gem,skullBest;
    u16 lastLeo,visits,married,cooled[40];
    u8 count,plant[80],levelNuts[2],artifact;
    u16 lastStump;
    u32 check;
}ch;
static_assert(sizeof(Chapter)<=496);
constexpr u32 legacy=0x31564453,signature=0x32564453;
u8& bag(int i){return i<104?s.inventory[i]:ch.extra[i-104];}
int icon(int i){return i<104?240+i:640+i-104;}
u8& bond(int i){return i<people?s.friendship[i]:ch.friends[i-people];}
bool bit(const u8* a,int j){return a[j/8]&(1<<(j%8));}
void mark(u8* a,int j){a[j/8]|=1<<(j%8);}
int eventIndex(u32 id){for(int i=0;i<eventTotal;i++)if(eventIDs[i]==id)return i;return -1;}
bool seen(u32 id){
    for(int i=0;i<eventTotal;i++)if(eventIDs[i]==id&&bit(ch.seen,i))return true;
    return false;
}
bool done(int n){return bit(ch.quests,n);}
int maxHealth(){return done(30)?125:100;}
bool failed,hasSave;
#ifndef __XTENSA__
u8 mock[2][496],bookMock[2][496];
bool storeSector(unsigned i,const void* p){memcpy(mock[i],p,496);return true;}
bool storeStory(unsigned i,const void* p){memcpy(bookMock[i],p,496);return true;}
#endif
template<class T> u32 hash(const T& v){
    u32 h=2166136261u;
    for(size_t j=0;j<__builtin_offsetof(T,check);j++)h=(h^reinterpret_cast<const u8*>(&v)[j])*16777619u;
    return h;
}
void save(){
    s.sig=signature;s.seq++;s.check=hash(s);
    alignas(4) u8 bytes[496]={};
    ch.seq=s.seq;ch.link=s.check;ch.check=hash(ch);
    memcpy(bytes,&ch,sizeof ch);
    if(!storeStory(s.seq&1,bytes)){failed=true;s.seq--;return;}
    memset(bytes,0,sizeof bytes);
    memcpy(bytes,&s,sizeof s);
    failed=!storeSector(s.seq&1,bytes);
    if(!failed)hasSave=true;else s.seq--;
}
void restore(){
    s={};ch={};s.fx=s.volume=4;hasSave=false;
    FILE* f=fopen(BASE "state.sav","rb");
    FILE* b=fopen(BASE "chapter.sav","rb");
    for(int j=0;j<2;j++){
        State v{};Chapter c{};
#ifdef __XTENSA__
        if(!readAt(f,512*j,&v,sizeof v))continue;
#else
        memcpy(&v,mock[j],sizeof v);
#endif
        if((v.sig==signature||v.sig==legacy)&&v.seq>s.seq&&hash(v)==v.check&&v.day&&v.zone<(v.sig==legacy?40:82)&&v.level<=120&&v.seed<31&&v.dir<4&&v.tool<8&&v.style<6){
            if(v.sig==signature){
#ifdef __XTENSA__
                if(!b||!readAt(b,j*512,&c,sizeof c))continue;
#else
                memcpy(&c,bookMock[j],sizeof c);
#endif
                if(c.link!=v.check||c.seq!=v.seq||c.check!=hash(c))continue;
            }else{
                for(int id:{60367,80005,611439,80008,112})mark(c.seen,eventIndex(id));
                if(v.bundles==63)mark(c.seen,eventIndex(191393));
            }
            s=v;ch=c;hasSave=true;
        }
    }
    if(f)fclose(f);
    if(b)fclose(b);
}
int wrap(int v,int n){return (v%n+n)%n;}
int axis(unsigned k,unsigned a,unsigned b){return bool(k&b)-int(bool(k&a));}
int dx(unsigned k){return axis(k,Left,Right);}
int dy(unsigned k){return axis(k,Gas,Brake);}
int mag(int a){return a<0?-a:a;}
int season(){return (s.day-1)/28%4;}
int date(){return (s.day-1)%28+1;}
int year(){return (s.day-1)/112+1;}
int distance(int x,int y){return mag(s.x-x)+mag(s.y-y);}
constexpr int eventDays[]={13,11,16,25};
bool holiday(){return date()==eventDays[season()];}
bool rain(){return season()!=3&&!holiday()&&(date()==3||(date()>4&&(s.day*73%31)<6));}
u32 rng=37;
int roll(int n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng%n;}
Mode page=Splash;
int menu,person,hotkey=-1,storeID;
unsigned last;
float age,clockTime,anim,repeat,step,swing,notice,fatigue;
const char* message="";
bool walking;
void enter(Mode p,int at=0){page=p;menu=at;age=0;repeat=.3f;notice=0;}
void say(const char* t){notice=1.65f;message=t;}
#include "media.inc"
#include "locale.inc"
}
bool typeKey(int i){
    if(i>0&&i<=8){hotkey=i-1;return true;}
    return false;
}
void loading(int){fill(0,0,W,H,0x2435);center(62,"STARDEW VALLEY",cream);}
void bootError(const char* t){fill(0,0,W,H,0);center(62,t,scarlet);}
const char* gameStatus(){return "SDV MS";}
void tick(unsigned keys,float dt){
    static int loaded;
    if(!loaded){restore();loaded=openMedia()?1:-1;last=keys;}
    if(loaded<0){bootError("CHECK GAMES/SDV");return;}
    dt=clamp(dt,.001f,.2f);
    unsigned tap=keys&~last;last=keys;
    if(tap&15)repeat=.32f;
    else if((repeat-=dt)<0){tap|=keys&15;repeat=.13f;}
    age+=dt;anim+=dt;notice-=dt;
    if(page==Play)update(tap,keys,dt);
    else controls(tap,keys,dt);
    hotkey=-1;
    mix(dt);draw();
}
#ifndef __XTENSA__
#include "test.inc"
#endif
