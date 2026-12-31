// GoldDeck: common, allocation-free GoldSrc map and Studio runtime.
#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#undef NDEBUG
#include <cassert>
#define BASE "BinDeck/Games/" GAME "/"
#else
#define BASE "/games/" GAME "/"
bool storeSector(unsigned,const void*);
#endif
using std::min;
using std::max;
using std::clamp;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
alignas(4) u16 screen[135][240];
namespace {
#include "font.inc"
#include "locale.inc"
constexpr int W=160,H=90,capacity=CS?10400:7600;
constexpr float rad=.01745329252f;
constexpr u16 amber=CS?0xfda0:0xfd04,red=0xf9e4,white=0xffff,green=0x9fe9;
constexpr const char* maps[]={
#if CS
"DE_DUST2","DE_DUST","DE_INFERNO","DE_AZTEC","DE_NUKE","DE_TRAIN","DE_VERTIGO","DE_PIRANESI","DE_CHATEAU","DE_STORM",
"DE_AIRSTRIP","DE_CBBLE","DE_PRODIGY","DE_SURVIVOR","DE_TORN","CS_OFFICE","CS_ITALY","CS_ASSAULT","CS_747","CS_BACKALLEY","CS_ESTATE","CS_MILITIA","CS_SIEGE","CS_HAVANA","AS_OILRIG"
#else
"C1A1A","C1A1B","C1A2","C1A2A","C1A2B","C1A2C","C1A3","C1A3A","C2A1","C2A5",
"C1A3B","C1A4","C2A3","C2A3D","C2A4A","C2A4E","C2A4F","C2A5F","C2A5G","C4A1A",
"C1A0","C1A0D","C1A0A","C1A0B","C1A0E","C1A1","C0A0","C0A0A","C0A0B","C0A0C","C0A0D","C0A0E",
"C1A2D","C1A3D","C1A4B","C1A4D","C1A4F","C1A4I","C2A1A","C2A1B","C2A2A","C2A2B2","C2A2C","C2A2D","C2A2E","C2A2F","C2A2G","C2A2H",
"C2A4D","C2A4G","C2A5W","C3A1B","C3A2","C3A2A","C3A2D","C3A2E","C4A1B","C4A1C","C4A2","C4A3","C5A1"
#endif
};
constexpr int mapCount=sizeof maps/sizeof *maps;
struct Gun {const char* label;int clip;float damage;int price;float speed,reload,cycle,divisor;};
#include "rules.inc"
constexpr int slots=sizeof guns/sizeof *guns;
struct Node {int16_t z;u8 x,y,links,path;};
struct Entity {u16 type,id,angle;};
struct Page {int8_t x,y,z,pad;u32 offset,size;};
struct Actor {float x,y,z,angle,wait,walk,attack,hit;int id,target,kind,hp;};
struct Player {
    float x,y,z,yaw,pitch,vx,vy,up,vz,kick,walk;
    int id,hp,armor,gun,clip[slots],ammo[slots],burst;
    float cycle,reload,last;
};
struct Save {u32 magic,version,level,side,wins,losses,complete,check,extra;};
static_assert(mapCount<=64);
static_assert(sizeof(Node)==6&&sizeof(Page)==12&&sizeof(Entity)==6);
Node nav[capacity];
u16 rows[257];
Entity ent[64];
Page pages[192];
constexpr int modelSize=CS?4608:4224,modelCount=CS?9:5;
alignas(4) u8 geo[77824],atlas[64][1024],models[modelCount][modelSize];
u8 modelSlot[15];
alignas(4) u8 props[CS?1:7][1280];
u16 colors[16][256],sky[32][64];
// In-place upscaling overwrites depth only after the last 3D draw.
static_assert(2*W*H<=240*135);
auto& depth=*reinterpret_cast<u16 (*)[W*H]>(&screen[60][0]);
u8 hudGlyph[CS?24:16][10][10],ammoIcon[slots][10][10],reticle[CS?1:slots][13][13],radar[CS?40:1][40];
struct Weapon {u16 pal[256];u8 pixels[W*H];} weapon;
struct Clip {int offset,n;} clips[64],sound;
int8_t audioBlock[512];
int16_t stereo[2*1024];
int sample,priority;
FILE *mapFile,*gunFile,*soundFile;
u32 nodes,zones,entities,bytes;
int zone=-1,view=-1,route=-1;
enum Mode {Menu,Playing,Paused,Won,Lost,Fault};
Mode mode=Menu;
Player p;
Save saved;
Actor bots[24],civilians[12];
int level,side,botCount,alive,money,owns,roundNo,site,bomb=-1,frags;
constexpr int playerId=9;
int quota=9,opponents=5,skinChoice[2]={1,3},playerSkin;
Actor fallen;
constexpr const char* skins[]={"TERROR","LEET","ARCTIC","GUERILLA","URBAN","GSG9","SAS","GIGN","VIP"};
int enemyCount(){return quota?1+quota/2:0;}
bool solo(){return CS&&!quota;}
bool ally(int i){return CS&&i>=opponents;}
int teamOf(int i){return side^!ally(i);}
int score[2],kills[10],deaths[10],watch=-1,carrier=-1,dropped=-1,worker=-1;
int feedFrom=-1,feedTo,secondaryRoute=-1,difficulty=1,menuPage,selection;
float feedTime,secondaryTime;
bool training;
int lesson;
bool guided(){return !CS||training;}
int friendsAlive(){
    int n=p.hp>0;
    for(int i=opponents;i<botCount;i++)n+=bots[i].hp>0;
    return n;
}
float timeLeft,clockSec,plant,botPlant,beep,flash,hurt,marker,hintTime,pathTime;
float dx,dy,eye,horizon,focal=80;
int civilianCount,rescued,shop=-1,stage,stageCount,voiceStep;
float rideTime,railYaw,freeLook,cutscene;
bool scoped,kit;
bool tram(){return !CS&&level>=26&&level<32;}
bool ending(){return !CS&&level==60;}
bool story(){return !CS&&level>=20&&level<26;}
bool combat(){return !CS&&!tram()&&!story()&&!ending();}
bool rescue(){return CS&&level>=15&&level<24;}
bool vip(){return CS&&level==24;}
int selectedSkin(){return vip()&&side?8:4*side+skinChoice[side];}
bool demolition(){return CS&&level<15;}
struct Missile {float x,y,z,vx,vy,vz,t;int kind;} shot;
float blast,smoke,blind;
float fxX,fxY,fxZ;
int altModes,burstLeft,launcher;
bool secondShot;
float burstDelay;
int climbFrom,climbTo=-1;
float climbing,chargeTime;
unsigned oldKeys,seed=1701;
bool first=true,quiet;
bool broken[256];
const char *hint="",*errorText="";
unsigned random16(){seed=seed*1664525u+1013904223u;return seed>>16;}
float sq(float a){return a*a;}
float distance(float x,float y){return sqrtf(sq(x)+sq(y));}
float nx(int id){return (nav[id].x-128)*32+16;}
float ny(int id){return (nav[id].y-128)*32+16;}
float range(int id){return distance(nx(id)-p.x,ny(id)-p.y);}
u16 swap(u16 a){return u16((a<<8)|(a>>8));}
u16* pixels(){return &screen[0][0];}
void rect(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(135,y+h);j++)for(int i=max(x,0);i<min(240,x+w);i++)screen[j][i]=swap(c);
}
void text(int x,int y,const char* s,u16 c=white,int scale=1){
    s=localized(s);
    while(*s){
        u8 ch=*s++;
        const char* glyph=strchr(alphabet,ch);
        bool ru=ch>=128&&ch<160;
        if(glyph||ru)for(int i=0;i<5;i++){
            unsigned bits=ru?cyrillic[ch-128][i]:letters[glyph-alphabet][i];
            for(int j=0;bits;j++,bits>>=1)if(bits&1)rect(x+scale*i,y+scale*j,scale,scale,c);
        }
        x+=6*scale;
    }
}
void number(int x,int y,int value,u16 c=amber,int scale=1,int digits=1){
    char buf[12];int n=11;buf[n]=0;
    do{buf[--n]=char(48+value%10);value/=10;}while(value||11-n<digits);
    text(x-6*scale*(11-n),y,buf+n,c,scale);
}
void note(const char* msg){hint=msg;hintTime=1.6f;}
bool fail(const char* s){mode=Fault;errorText=s;return false;}
bool readAt(FILE* f,int offset,void* out,int n){
    return f&&fseek(f,offset,SEEK_SET)==0&&fread(out,1,n,f)==size_t(n);
}
bool file(const char* path,void* dst,int n){
    FILE* f=fopen(path,"rb");if(!f)return false;
    bool ok=readAt(f,0,dst,n);fclose(f);return ok;
}
bool loadHUD(){
    auto f=fopen(BASE "hud.bin","rb");if(!f)return false;
    bool ok=fread(hudGlyph,1,sizeof hudGlyph,f)==sizeof hudGlyph&&fread(ammoIcon,1,sizeof ammoIcon,f)==sizeof ammoIcon;
    if(CS)ok=ok&&fread(radar,1,sizeof radar,f)==sizeof radar;
    else ok=ok&&fread(reticle,1,sizeof reticle,f)==sizeof reticle;
    fclose(f);return ok;
}
void sfx(int id,int rank=1){
    if(quiet||!soundFile||(sample<sound.n&&priority>rank))return;
    sound=clips[id];if(sound.n<0||sound.n>800000)sound.n=0;
    sample=0;priority=rank;
}
void pump(){
    if(sample>=sound.n||mode==Paused)return;
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    int n=min(512,sound.n-sample);
    if(!readAt(soundFile,sound.offset+sample,audioBlock,n)){sound.n=0;return;}
    for(int i=0;i<n;i++)for(int k=0;k<4;k++)stereo[i*4+k]=audioBlock[i]*144;
    if(effectSamples(stereo,2*n))sample+=n;
}
u32 checksum(const Save& s){
    return s.magic+31*s.version+47*s.level+101*s.side+103*s.wins+107*s.losses+109*s.complete+113*s.extra;
}
u32& completed(){return level<32?saved.complete:saved.extra;}
u32 levelBit(){return 1u<<(level&31);}
void readSave(const u8* raw){
    for(int i:{0,512}){
        Save s;memcpy(&s,raw+i,sizeof s);
        if(s.magic==0x47533230+CS&&s.version>saved.version&&s.check==checksum(s)&&s.level<mapCount&&s.side<=CS)saved=s;
    }
}
void restore(){
    u8 raw[1024];
    if(file(BASE "state.sav",raw,sizeof raw))readSave(raw);
    level=!CS&&!saved.version?26:saved.level;side=saved.side;
}
void persist(){
    saved.magic=0x47533230+CS;saved.version++;saved.level=level;saved.side=side;saved.check=checksum(saved);
#ifdef __XTENSA__
    u8 raw[496]={};memcpy(raw,&saved,sizeof saved);
    if(!storeSector(saved.version&1,raw))note("SAVE ERROR");
#endif
}
// Search one sorted corridor row; keep vertically stacked passages separate.
int neighbor(int id,int d){
    auto& a=nav[id];
    if(!(a.links&(1<<d)))return -1;
    if(d==4){
        for(unsigned i=1;i<entities;i++)if(ent[i].type==30){
            if(ent[i].id==id)return ent[i].angle;
            if(ent[i].angle==id)return ent[i].id;
        }
        return -1;
    }
    int x=a.x+(d==0)-(d==1),y=a.y+(d==2)-(d==3);
    if(unsigned(y)>255)return -1;
    int l=rows[y],r=rows[y+1];
    while(l<r){int m=(l+r)/2;if(nav[m].x<x)l=m+1;else r=m;}
    for(;l<rows[y+1]&&nav[l].x==x;l++)if(abs(nav[l].z-a.z)<=40)return l;
    return -1;
}
int pathAt(int j,bool second=false){return second?nav[j].links>>5:nav[j].path;}
int makePath(int dest,bool second=false){
    // Breadth-first flow field. Reuse the Z buffer before rasterization.
    // The top three unused bits of links hold the independent escort field.
    auto set=[second](int j,int dir){
        if(second)nav[j].links=(nav[j].links&31)|(dir<<5);
        else nav[j].path=dir;
    };
    for(unsigned i=0;i<nodes;i++)set(i,7);
    int head=0,end=1;depth[0]=dest;set(dest,5);
    while(head<end){
        int j=depth[head++];
        for(int d=0;d<5;d++){
            int k=neighbor(j,d);
            if(k>=0&&pathAt(k,second)==7){set(k,d==4?4:d^1);depth[end++]=k;}
        }
        if(!(head&1023))pump();
    }
    if(second){secondaryRoute=dest;secondaryTime=.55f;}
    else {route=dest;pathTime=.46f;}
    return end;
}
struct Rail {int16_t x,y,z;};
Rail rail(int i){Rail a;memcpy(&a,nav+i,6);return a;}
bool page(){
    auto b=rail(p.id);
    int x=int(floorf((tram()?b.x:nx(p.id))/384)),y=int(floorf((tram()?b.y:ny(p.id))/384)),z=int(floorf((tram()?b.z:nav[p.id].z)/256.f));
    for(unsigned i=0;i<zones;i++){
        auto& a=pages[i];
        if(x!=a.x||y!=a.y||z!=a.z)continue;
        if(int(i)==zone)return true;
        if(a.size>sizeof geo||!readAt(mapFile,a.offset,geo,a.size))return fail("PAGE READ");
        zone=i;bytes=a.size;return true;
    }
    return fail("ZONE MISSING");
}
int enemyKind(int type){return type>=20&&type<=28?type-16:type>=4&&type<8?type-4:-1;}
bool load(){
    progress(20);
    if(mapFile)fclose(mapFile);
    char path[]=BASE "map00.bin";auto digits=path+sizeof(path)-7;
    if(level<10)strcpy(digits+1,".bin");else *digits++='0'+level/10;
    *digits='0'+level%10;
    mapFile=fopen(path,"rb");
    u32 h[4];
    if(!readAt(mapFile,0,h,sizeof h)||memcmp(h,"GSV2",4))return fail("MAP FORMAT");
    nodes=h[1];zones=h[2];entities=h[3];
    if(!nodes||nodes>capacity||!zones||zones>192||entities<(vip()?3:CS?4:tram()?1:2)||entities>64)return fail("MAP SIZE");
    auto get=[](void* dst,size_t n){return fread(dst,1,n,mapFile)==n;};
    if(!get(ent,entities*6))return fail("ENTITIES");
    progress(38);
    size_t navBytes=nodes*6+(tram()?ent[0].id:!CS&&level==24?ent[0].type+ent[1].angle:0);
    if(navBytes>sizeof nav||!get(nav,navBytes)||!get(atlas,sizeof atlas)||!get(colors,sizeof colors)
       ||!get(sky,sizeof sky)||!get(pages,zones*12))return fail("MAP DATA");
    if(!tram()){
        for(unsigned i=0;i<entities;i++)if(ent[i].id>=nodes||(ent[i].type==30&&ent[i].angle>=nodes))return fail("ENTITY");
        unsigned n=0;
        for(int y=0;y<=256;y++){while(n<nodes&&nav[n].y<y)n++;rows[y]=n;}
        auto f=fopen(BASE "actors.bin","rb");
        if(!f)return fail("ACTORS");
        bool ok=true;int count=0;
        memset(modelSlot,255,sizeof modelSlot);
        auto fetch=[&](int kind,int model){
            if(modelSlot[kind]!=255)return;
            if(count>=modelCount){ok=false;return;}
            modelSlot[kind]=count;
            ok=ok&&readAt(f,model*5632,models[count],modelSize);
            count++;
        };
        if(CS){
            for(int i=0;i<8;i++)fetch(i,i);
            if(!demolition())fetch(8,vip()?9:8);
        }
        else if(ending())fetch(0,15);
        else if(story()){fetch(0,4);fetch(1,5);}
        else for(unsigned i=1;i<entities;i++){
            int kind=enemyKind(ent[i].type);
            if(kind>=0)fetch(kind,kind<4?kind:kind+2);
            if(ent[i].type==31||ent[i].type==32)fetch(ent[i].type-18,ent[i].type-27);
        }
        fclose(f);if(!ok)return fail("ACTOR DATA");
    }
    progress(78);
    zone=view=route=-1;return true;
}
void spawn(int kind,int node){
    if(botCount>=24)return;
    auto& a=bots[botCount++];
    a={nx(node),ny(node),float(nav[node].z),0,1.1f+.24f*botCount,0,0,0,node,node,kind,CS?100:npcHP[kind]};
}
void squad(int team){
    int base=ent[team].id;
    makePath(base);
    int total=team==side?quota-opponents+1:opponents;
    int available=0;
    // Spread out across the spawn area using distinct cells from the BFS queue.
    for(int i=team==side;i<total;i++){
        int at=i;
        if(i){
            float best=-1;
            for(unsigned k=1;k<nodes&&k<70;k++){
                int j=depth[k];float x=nx(j),y=ny(j);
                float gap=sq(x-nx(base))+sq(y-ny(base));
                if(gap>190*190||abs(nav[j].z-nav[base].z)>48)continue;
                for(int n=0;n<botCount;n++)gap=min(gap,sq(x-bots[n].x)+sq(y-bots[n].y));
                if(gap>best){at=k;best=gap;}
            }
        }
        int skin=8;
        if(!(vip()&&team&&!i)){
            // Draw without replacement within each group of four.
            if(!available)available=15;
            int choice=random16()%4;
            while(!(available&(1<<choice)))choice=(choice+1)%4;
            available&=~(1<<choice);
            skin=team*4+choice;
        }
        spawn(skin,depth[at]);
        bots[botCount-1].angle=ent[team].angle*rad;
    }
}
void trainCamera();
void faceOpenLane();
void start(bool next=false){
    if(!load())return;
    bool carry=CS&&next&&mode==Won&&p.hp>0;
    int lastGun=p.gun,lastArmor=p.armor,inventory=owns,settings=altModes;
    if(!carry)kit=false;
    p={};p.id=tram()?0:ent[side].id;p.x=nx(p.id);p.y=ny(p.id);p.z=nav[p.id].z;
    p.yaw=ent[side].angle*rad;p.hp=100;p.armor=CS?0:25;
    botCount=frags=alive=0;mode=Playing;
    altModes=burstLeft=0;launcher=3;secondShot=false;
    climbTo=-1;chargeTime=0;
    memset(broken,0,sizeof broken);
    plant=botPlant=beep=clockSec=flash=hurt=marker=pathTime=hintTime=0;
    timeLeft=rescue()?180:120;bomb=-1;sample=sound.n;shop=-1;scoped=false;focal=80;
    civilianCount=rescued=stage=stageCount=voiceStep=0;
    rideTime=railYaw=freeLook=cutscene=smoke=blind=blast=0;shot={};
    if(tram()){trainCamera();page();return;}
    for(unsigned i=1;i<entities;i++){
        auto e=ent[i];
        if(story()&&e.type==16)stageCount++;
        if(combat()&&(e.type==33||e.type==34))ent[i].angle=e.type==33?healthcharger:suitcharger;
        if((rescue()&&e.type==4)||((story()||ending())&&(e.type==17||e.type==18))||(combat()&&(e.type==31||e.type==32))){
            if(civilianCount>=12)continue;
            auto& a=civilians[civilianCount++];
            a={nx(e.id),ny(e.id),float(nav[e.id].z),e.angle*rad,0,0,1,0,e.id,e.id,CS?8:e.type-(combat()?18:17),100};
        }
    }
    if(CS){
        if(!next){
#ifdef __XTENSA__
            unsigned ticks;asm volatile("rsr.ccount %0":"=a"(ticks));seed^=ticks;
#endif
            money=3500;roundNo=0;score[0]=score[1]=0;
            memset(kills,0,sizeof kills);memset(deaths,0,sizeof deaths);
        }
        opponents=enemyCount();playerSkin=selectedSkin();fallen={};
        lesson=0;if(training)money=16000;
        watch=worker=dropped=feedFrom=secondaryRoute=-1;secondaryTime=feedTime=0;
        carrier=demolition()?(side?(solo()?-1:0):playerId):-1;
        roundNo++;site=ent[2+(demolition()?((roundNo-1)&1):0)].id;
        p.gun=side*2;owns=(1<<p.gun)|(1<<24);
        if(carry){
            owns=inventory;p.armor=lastArmor;altModes=settings;
            if(owns&(1<<lastGun))p.gun=lastGun;
        }
        if(vip()&&side)p.armor=200;
        if(nodes<5){fail("TEAM SPAWN");return;}
        squad(1-side);squad(side);
        note(rescue()?(side?"E / ESCORT HOSTAGES":"GUARD THE HOSTAGES"):
            vip()?(side?"REACH THE HELIPAD":"INTERCEPT THE VIP"):side?"CT / DEFEND A + B":"T / PLANT WITH E");
        sfx(7);
    }else if(ending()){
        owns=0;p.x+=32;p.pitch=-.22f;sfx(56,5);
    }else if(story()){
        if(!stageCount){fail("NO GOAL");return;}
        p.armor=level>=22?100:0;owns=0;
        if(level==20)sfx(37,4);
    }else{
        for(unsigned i=1;i<entities;i++){
            int kind=enemyKind(ent[i].type);
            if(kind>=0)spawn(kind,ent[i].id);
        }
        if(level==59){p.yaw=atan2f(-p.y,-p.x);p.pitch=.38f;p.gun=6;sfx(54,4);}
        owns=(1<<slots)-1;note("CLEAR THE SECTOR");
    }
    for(int i=0;i<slots;i++){p.clip[i]=guns[i].clip;p.ammo[i]=guns[i].reload>0?guns[i].clip*3:0;}
    alive=CS?opponents:botCount;
    if(!page())return;
    eye=p.z+28;
    if((combat()&&level!=59)||CS)faceOpenLane();
    makePath(story()?ent[1].id:CS?site:p.id);
    progress(100);
}
#include "action.inc"
#include "renderer.inc"
#include "interface.inc"
}
bool typeKey(int){return false;}
const char* gameStatus(){return GAME;}
void loading(int n){
    if(n==3)memset(screen,0,sizeof screen);
    else if(n==16||n==20||n==100)background(0);
    panel(39,48,162,39);
    text(47,54,"LOADING",white);if(n>=20)text(116,54,maps[level],0xdedb);
    panel(47,68,124,11,true);
    for(int i=0;i<30*n/100;i++)rect(49+4*i,70,3,7,0xc5aa);
    number(194,70,n,0xdedb);
}
void bootError(const char* reason){memset(screen,0,sizeof screen);text(12,60,reason,red);}
void tick(unsigned keys,float dt){
    dt=clamp(dt,.001f,.14f);
    unsigned tap=keys&~oldKeys;oldKeys=keys;
    pump();
    if(first){
        first=false;restore();russian=systemLocale()!=1;
        gunFile=fopen(BASE "guns.bin","rb");soundFile=fopen(BASE "audio.bin","rb");
        if(!gunFile||!readAt(soundFile,0,clips,sizeof clips)||!loadHUD()
            ||!file(BASE "props.bin",props,sizeof props))fail("INSTALL GAME DATA");
        else title();
    }
    if(mode==Menu){
        if(tap)menuInput(tap);
    }else if(mode==Playing){
        if((tap&Pause)&&shop>=0)shop=-1;
        else if(tap&Pause){mode=Paused;selection=0;}
        else update(keys,tap,dt);
    }else if(mode!=Fault){
        if(mode==Paused&&(tap&(Gas|Brake)))selection^=1;
        if((tap&Pause)||(mode==Paused&&selection&&(tap&Start))){mode=Menu;selection=menuPage=0;sound.n=0;title();}
        else if(tap&Start){
            if(mode==Paused)mode=Playing;
            else if(ending()){level=26;mode=Menu;selection=menuPage=0;title();}
            else {if(!CS&&mode==Won)level=nextSector();start(CS);}
        }
    }
    if(mode!=Fault&&mode!=Menu&&page()){
        render();hud(keys);
    }
    if(mode==Fault)bootError(errorText);
    pump();
}
#ifndef __XTENSA__
#include "host.inc"
#endif
