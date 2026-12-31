#include "game.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
using std::min;using std::max;using std::clamp;
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
alignas(4) u16 screen[135][240];
#define CUSTOM_MIXER
#include "lcd.inc"
#include "art.inc"
#include "scenes.inc"
#include "menu.inc"
#ifdef __XTENSA__
extern "C" void software_reset();
#define DIR "/games/TLD/"
bool storeTrip(unsigned,const void*);
#else
#undef NDEBUG
#include <cassert>
#define DIR "BinDeck/Games/TLD/"
u8 mock[3072];
bool storeTrip(unsigned i,const void* ptr){memcpy(mock+i*512,ptr,496);return true;}
#endif

constexpr float PI=3.14159265f;
float sq(float a){return a*a;}
float approach(float x,float y,float step){return x+clamp(y-x,-step,step);}
u32 mix(u32 x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;return x^(x>>16);}
enum Page{Boot,Title,Setup,Play,Paused,Options,Help,Album,Pack,Dead,Finish,Confirm,Trunk,Slots,Rules,Credits,Quit,Offline};
Page page=Boot,back=Title;
enum Item{Petrol,Oil,Water,Loaf,Meat,Tools,Spare,Motor,Battery,Cooler,Count};
#include "cargo.inc"
struct Stop{int id;u16 taken;u8 dead,spare;};
struct Core{
    u32 seed;int base,km;
    float x,z,angle,v,px,pz,look,clock,fuel,oil,water,temp,condition,health,food,drink,tired,bladder,bowel;
    u8 bag[Count],vehicle,inside,engine,brake,light,cam,manual,lang,volume,installed,door,hood,trunk;
    int8_t gear;
};
struct State:Core{
    Stop visited[28];
    u16 held,cargo[12],dropped;
    float dropX,dropZ,turn;
} s;
static_assert(sizeof(State)<480);
int cursor,sub,seed=2412,goal=0,vehicle;
bool validSave,failed;
enum Rule{Peaceful=1,NoHunger=2,NoThirst=4};
unsigned rules,selectedRules;
int menuFrame=-1;
float menuTime;
float anim,steer,wheel,orbit,door,hood,trunk,notice,damage,stepClock,autosave,tilt;
const char* msg;
const char* tr(const char* ru,const char* en){return s.lang?en:ru;}
void say(const char* t){msg=t;notice=2;}
void show(Page next,int pos=0){
    if(next==Title&&(page==Boot||page==Paused||page==Finish||page==Dead))menuTime=0;
    if(next==Title&&!validSave&&!pos)pos=1;
    page=next;cursor=pos;menuFrame=-1;
}
struct Bank{FILE* file;u32 count,dir;} banks[4];
struct Row{u32 pos,bytes;u16 frames,ms;char name[36];};
static_assert(sizeof(Row)==48);
alignas(4) u8 art[Resident];
struct Cache{int key;Row row;alignas(4) u8 bytes[28000];};
Cache building,vehicleCache;
bool record(int,int,Row&);
constexpr int cargoCount=sizeof cargoIDs/sizeof *cargoIDs;
constexpr int vertexLimit=1680,firstSupply=cargoCount+1;
constexpr Hull supplies[Count]={
    {670,14,24,14,0},{370,12,17,12,0},{200,16,39,16,0},{10,16,11,16,0},
    {40,6,17,4,0},{400,39,39,39,0},{1800,30,30,30,1},{8000,29,24,22,0},
    {1400,12,9,12,0},{700,26,23,14,0}};
// Split containers carry their fill in the same 16-bit item field, including
// in the boot and on the ground. Ordinary full bottles retain their base ID.
int kindOf(int id){return id>=512?firstSupply+(id-512)%3:id;}
int liquid(int id){return kindOf(id)-firstSupply;}
bool bottle(int id){return unsigned(liquid(id))<=Water;}
int capacity(int type){return type==Petrol?5000:2000;}
int amount(int id){return id>=512?(id-512)/3:capacity(liquid(id));}
int container(int type,int ml){return ml==capacity(type)?firstSupply+type:512+3*ml+type;}
u16 partial[3];
int bagID(int type){
    return type<=Water&&partial[type]?container(type,partial[type]):firstSupply+type;
}
const Hull& hull(int id){
    id=kindOf(id);return id>=firstSupply?supplies[id-firstSupply]:hulls[id-1];
}
float mass(int id){
    if(!id)return 0;
    float kg=hull(id).grams10*.01f;
    if(id>=512){
        int t=liquid(id);
        kg-=(capacity(t)-amount(id))*(t==Petrol?.00074f:t==Oil?.00085f:.00095f);
    }
    return kg;
}
struct Body{
    int id,origin;
    float x,y,z,vx,vy,vz,yaw,roll,spin;
    float localZ()const{return (origin-s.base)+z;}
};
Body bodies[12];
float charge=-1,lateral;
FILE *props,*rigs,*menus;
struct Prop{
    int id;
    Row row;
    alignas(4) u8 bytes[2048];
    bool get(int code){
        if(!code||code>cargoCount)return false;
        if(id==code)return true;
        id=0;
        if(!record(0,cargoIDs[code-1],row)||!readAt(props,4096*(code-1),bytes,sizeof bytes))return false;
        auto p=(u16*)bytes;
        if(p[0]*6+p[1]*8+4>sizeof bytes)return false;
        id=code;return true;
    }
} handheld,found,extra[2];
alignas(4) u8 creature[6400];
int lastMotion=-1;
bool record(int k,int i,Row& row){
    auto b=banks[k];
    if(unsigned(i)>=b.count||!readAt(b.file,b.dir+i*48,&row,48)||!row.frames||row.bytes%row.frames||
       row.pos>b.dir||row.bytes>b.dir-row.pos){failed=true;return false;}
    row.name[35]=0;return true;
}
bool frame(int k,const Row& row,int i,void* dst,int limit){
    int n=row.bytes/row.frames;
    if(n>limit||n<4||!readAt(banks[k].file,row.pos+n*(i%row.frames),dst,n)){failed=true;return false;}
    auto v=(u16*)dst;
    if(k==2?(!v[0]||v[0]>232||v[1]>106||4+2*v[0]*v[1]!=n):
            (!v[0]||v[0]>vertexLimit||4+v[0]*6+v[1]*8!=n)){failed=true;return false;}
    return true;
}
bool fetch(Cache& cache,int bank,int id){
    int key=1+bank*10000+id;
    if(key==cache.key)return true;
    cache.key=0;
    if(!record(bank,id,cache.row)||!frame(bank,cache.row,0,cache.bytes,sizeof cache.bytes))return false;
    cache.key=key;return true;
}
FILE* sounds;Clip clips[19],fx;
int8_t engineSound[16384],effect[512];int16_t samples[2048];
int pitch;unsigned phase;
void sound(int i){if(s.volume)fx=clips[i];}
void pump(){
    if(!s.volume||(!fx.size&&!pitch))return;
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    int n=min(512,int(fx.size));unsigned pos=phase;
    if(n&&!readAt(sounds,fx.offset,effect,n)){fx.size=0;return;}
    for(int i=0;i<512;i++){
        int v=(pitch?engineSound[(pos>>8)&16383]*11:0)+(i<n?effect[i]*26:0);
        for(int j=0;j<4;j++)samples[4*i+j]=v*s.volume;
        pos+=pitch;
    }
    if(effectSamples(samples,1024)){fx.offset+=n;fx.size-=n;phase=pos;}
}
#include "snapshot.inc"
u32 serial,stamp[3];
int slot,slotMetres[3],slotSeed[3];
template<class T> u32 checksum(const T& a){
    u32 h=2166136261u;auto ptr=reinterpret_cast<const u8*>(&a);
    for(unsigned i=0;i<sizeof(a)-4;i++)h=(h^ptr[i])*16777619u;
    return h;
}
bool save(){
    alignas(4) u8 raw[496]={};
    // Alternate sectors as before. The high byte identifies the payload and rule bits.
    Save a{};a.tag=0x42444c54u^(rules<<24);a.serial=serial+1;
    if(stamp[slot]&&(stamp[slot]&1)==(a.serial&1))a.serial++;
    packState(a);a.sum=checksum(a);memcpy(raw,&a,sizeof a);
    if(!storeTrip(slot*2+(a.serial&1),raw)){say(tr("ОШИБКА STATE.SAV","STATE.SAV ERROR"));return false;}
    stamp[slot]=serial=a.serial;slotMetres[slot]=s.base+int(s.z);slotSeed[slot]=s.seed;
    validSave=true;autosave=100;return true;
}
bool load(bool apply){
    Save best={};
#ifdef __XTENSA__
    FILE* fp=fopen(DIR "state.sav","rb");if(!fp)return false;
#endif
    for(int i=0;i<2;i++){
        Save a;
#ifdef __XTENSA__
        if(!readAt(fp,(slot*2+i)*512,&a,sizeof a))continue;
#else
        memcpy(&a,mock+(slot*2+i)*512,sizeof a);
#endif
        if(a.serial<=best.serial)continue;
        if((a.tag&0xf8ffffff)==0x30444c54){
            Legacy old;memcpy(&old,&a,sizeof old);
            if(old.sum!=checksum(old)||old.data.health<=0)continue;
            upgrade(old,a);
        }else if((a.tag&0xf8ffffff)!=0x40444c54||a.sum!=checksum(a))continue;
        if(a.data.health>0)best=a;
    }
#ifdef __XTENSA__
    fclose(fp);
#endif
    if(!best.serial)return false;
    serial=max(serial,best.serial);stamp[slot]=best.serial;
    slotMetres[slot]=best.data.base+int(best.data.z);slotSeed[slot]=best.data.seed;
    if(apply){unpackState(best);rules=((best.tag^0x42444c54u)>>24)&7;}
    return true;
}
void loading(int pct){
    if(pct<20){fill(0,0,W,H,ink);center(57,"THE LONG DRIVE",gold);}
    fill(10,125,220,4,ink);fill(10,125,220*pct/100,4,gold);
}
void bootError(const char* why){fill(0,0,W,H,ink);center(50,"THE LONG DRIVE",gold);center(73,why,scarlet);}
bool boot(){
    auto f=fopen(DIR "art.bin","rb");
    if(!readAt(f,Resident,screen,sizeof screen))return false;
    progress(22);
    if(!readAt(f,0,art,sizeof art))return false;
    fclose(f);progress(60);
    const char* names[]={DIR "scenes.bin",DIR "meshes.bin",DIR "textures.bin",DIR "motion.bin"};
    for(int i=0;i<4;i++){
        auto& b=banks[i];b.file=fopen(names[i],"rb");u32 hdr[3];
        if(!readAt(b.file,0,hdr,12)||hdr[0]!=0x32444c54||!hdr[1]||hdr[1]>9999)return false;
        b.count=hdr[1];b.dir=hdr[2];
    }
    sounds=fopen(DIR "audio.bin","rb");
    props=fopen(DIR "cargo.bin","rb");if(!props)return false;
    rigs=fopen(DIR "rigs.bin","rb");if(!rigs)return false;
    menus=fopen(DIR "menu.bin","rb");if(!menus)return false;
    if(!readAt(sounds,0,clips,sizeof clips)||!readAt(sounds,clips[0].offset,engineSound,sizeof engineSound))return false;
    progress(92);s.volume=4;s.lang=systemLocale()==1;s.clock=9;
    int last=0;
    for(slot=0;slot<3;slot++)if(load(false)){
        validSave=true;if(stamp[slot]>stamp[last])last=slot;
    }
    slot=last;
    progress(100);show(Title,validSave?0:1);return true;
}
#include "drive.inc"
#include "render.inc"
#include "locale.inc"
const char* gameStatus(){return "LONGDRIV";}
bool beginBenchmark(){return false;}
bool rotateBenchmark(int){return false;}
#ifndef __XTENSA__
#include "test.inc"
#endif
