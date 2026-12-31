// Native SA runtime for BinDeck / Cardputer ADV. All game data lives on FAT32.
#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#ifndef __XTENSA__
#undef NDEBUG
#include <cassert>
#include <cstdlib>
#else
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
constexpr int W=160,H=90,S=48,N=128,X=-3072,Y=-3072;
constexpr float pi=3.14159265f, focal=101.f,deg=pi/180;
struct Face {int8_t pos[3][5];u8 tex;u16 color;};
struct Surface {u8 index[128];u16 palette[16];};
struct Cell {
    u32 id,n;float base,step;u32 lines,page[9];u8 pad[72];
    u8 floor[S*S];Surface atlas[16];u8 roads[64][8];Face face[576];
};
struct Vehicle {
    u16 id,kind;float limit,accel,brake,lock;char name[12];
    float mass,turnMass,drag,traction,loss,bias,inertia,brakeBias,spring,damping,damage;
    u8 gears,drive;u16 flags;u8 mesh[12208];
};
struct Door {float x,y,z;int16_t u,v,a,exitHeading;int8_t dx,dy;u8 kind,pad;};
static_assert(sizeof(Door)==24);
struct Obj {int16_t x,y,z;u16 kind,amount,id;};
static_assert(sizeof(Cell)==15872 && sizeof(Vehicle)==12288 && sizeof(Obj)==12);
Cell cells[9];
Vehicle active;
// This tail is outside both the 160x90 image and transformed vertex array.
// Its contents expire when drawWorld scales the image to the physical LCD.
static_assert(sizeof(Vehicle)<=26*240*2);
auto& extra=*reinterpret_cast<Vehicle*>(screen[109]);
const Surface *textures;
u16 depth[H][W];
// Pedestrians are drawn between vehicle and player passes.
auto& ped=*reinterpret_cast<u8(*)[4096]>(screen[109]);
alignas(4) u8 mapbits[64*64];
constexpr int motionBase=182*8192+1024+6*8*4096+27*8192+2048;
constexpr int runners=motionBase+414*12288;
FILE *city,*inside,*actors,*cars,*objects,*script;
FILE *menus,*atlas,*tiles,*movie;
FILE *weatherFile,*damageFile;
FILE *travel,*effects;
u32 songStart;
int effect;
float reloadDelay;
int railIndex,towModel;
float towAngle,railDistance;
int sceneIndex,sceneEnd,sceneFrame,sceneCount,menuPage=1,menuRow,screenId=-1;
bool options[4]={true,true,true,false},fromPause,showMap;
enum Language {Automatic,English,Russian};
int languageMode;
bool savedEnglish,languageError;
#include "russian.inc"
// Audio is queued after rasterization; cinematic packets use the first 7680 bytes.
auto samples=reinterpret_cast<int16_t*>(depth[60]);
static_assert(sizeof depth-60*W*2>=2560*2);
float waitFrame;
float splashTime=1.35f;
int loadingArt;
void playScene(int first,int end);
const char *fault,*message;
float msgTime;
void notice(const char* msg,float t=2){message=msg;msgTime=t;}
bool loaded,driving,paused,armed;
int lastCell=-1,camMode,frames,fps;
struct Stride {float window,landing;bool fast;} stride;
unsigned previous;
float px,py,pz,yaw,speed,jump,vz,timeGame,phase,minutes,fpsTime;
float carX,carY,carZ,heading;
float viewX,viewY,viewZ,cs,sn,horizon;
float ding,bump,attack,wantedTime,hurt;
int health,armor,money,ammo,stars,respect,collected;
u8 taken[256];
Door doors[224];int doorCount,room=-1,nearDoor=-1;
struct Passage {int index;float time,x,y,angle;bool outside;} passage;
float returnX,returnY,returnZ;
Obj nearby[96];int objectCount;
u16 objectIndex[1025];
struct Point{float x,y;};
struct People {float x,y,z,angle,dx,dy,limit;int model,hp;bool vehicle;u32 dents;};
People crowd[12];
unsigned shownPanels,loosePanel;
#ifdef __XTENSA__
#pragma GCC push_options
#pragma GCC optimize ("O2")
#endif
#include "render.inc"
#ifdef __XTENSA__
#pragma GCC pop_options
#endif
#include "equipment.inc"
bool got(unsigned id){return (taken[id/8]>>(id%8))&1;}
void take(unsigned id){taken[id/8]|=1u<<(id%8);}
bool vehicle(Vehicle& v,int id){
    if(id==v.id&&id)return true;
    if(id<400||id>611||!readAt(cars,(id-400)*sizeof v,&v,sizeof v)||v.id!=id||v.kind>7){
        v.id=0;fault="CARS.BIN";return false;
    }
    if(!v.gears||v.gears>6||v.mass<=0||v.turnMass<=0||memcmp(v.mesh+10624,"CAR5",4)){fault="UPDATE CARS.BIN";return false;}
    v.name[11]=0;return true;
}
Cell& cell(int x,int y){return cells[(y%3)*3+x%3];}
float ground(float x,float y){
    int i=int(x-X),j=int(y-Y);
    if(i<S||j<S||i>=(N-1)*S||j>=(N-1)*S)return -100;
    auto& c=cell(i/S,j/S);
    // Jefferson: the sector grid selects the pavement underneath the stairs.
    if(room<0&&x>=2460&&x<2469&&y>=-1404&&y<-1401)return 23.06f+(x-2459.3f)*.47f;
    int h=c.floor[(j%S)*S+i%S];
    return h&&c.id==unsigned(i/S+j/S*N)?c.base+(h-1)*c.step:-100;
}
// Preserve the level of approach at overpasses. The regular grid stays in
// SRAM; consult two cached 16x16 pages only when the default level is wrong.
float surface(float x,float y,float z){
    float h=ground(x,y);
    if(room>=0||h<-90||fabsf(h-z)<.85f)return h;
    int i=int(x-X),j=int(y-Y);
    auto& c=cell(i/S,j/S);
    unsigned offset=c.page[j%S/16*3+i%S/16];
    if(!offset)return h;
    struct Tile {u32 offset;u8 heights[256][2];};
    static Tile cache[2];static int last;
    if(cache[last].offset!=offset){
        last^=1;
        if(cache[last].offset!=offset){
            if(!readAt(city,offset,cache[last].heights,512)){fault="ROAD LAYER";return h;}
            cache[last].offset=offset;
        }
    }
    for(int k:cache[last].heights[j%16*16+i%16])if(k){
        float alt=c.base+(k-1)*c.step;
        if(fabsf(alt-z)<fabsf(h-z))h=alt;
    }
    return h;
}
void refreshObjects(int i,int j){
    objectCount=0;
    if(room>=0)return;
    for(int y=(j-1)/4;y<=(j+1)/4;y++)for(int x=(i-1)/4;x<=(i+1)/4;x++){
        int idx=y*32+x;
        Obj list[32];
        for(int p=objectIndex[idx];p<objectIndex[idx+1];){
            int n=min(32,objectIndex[idx+1]-p);
            if(!readAt(objects,sizeof objectIndex+p*sizeof(Obj),list,n*sizeof(Obj))){fault="OBJECT READ";return;}
            for(int k=0;k<n;k++){
                Obj o=list[k];
                if(o.id>=2048||o.kind<300||o.kind>611){fault="OBJECT DATA";return;}
                if(objectCount<96&&fabsf(o.x/8.f-(X+i*S+24))<76&&fabsf(o.y/8.f-(Y+j*S+24))<76)
                    nearby[objectCount++]=o;
            }
            p+=n;
        }
    }
}
bool stream(){
    int i=int(px-X)/S,j=int(py-Y)/S;
    if(i<1||j<1||i>=N-1||j>=N-1)return false;
    int current=i+N*j;
    if(lastCell==current)return true;
    FILE* fp=room<0?city:inside;
    for(int y=j-1;y<=j+1;y++){
        u32 row[4];
        if(!readAt(fp,508+4*(y*N+i-1),row,sizeof row))return false;
        for(int x=i-1;x<=i+1;x++){
            Cell& c=cell(x,y);unsigned id=y*N+x;
            if(id==c.id)continue;
            int k=x-i+1;unsigned n=row[k+1]-row[k];
            if(!n){memset(&c,0,sizeof c);c.id=id;continue;}
            if(n<5504||n>sizeof c||!readAt(fp,row[k],&c,n)||c.id!=id||c.lines>64||
               c.n>576||c.n*18+5504>n||!(c.step>0))return false;
            for(unsigned k=0;k<c.n;k++)if((c.face[k].tex&31)>16)return false;
        }
        if(loadingArt)progress(35+18*(y-j+1));
    }
    lastCell=current;refreshObjects(i,j);loadLights(i,j);
    return !fault;
}
void warp(float x,float y,float z,int interior=-1){
    if(room!=interior){for(auto& c:cells)c.id=~0u;lastCell=-1;}
    room=interior;nearDoor=-1;px=x;py=y;speed=jump=vz=0;driving=false;stride={};
    memset(crowd,0,sizeof crowd);
    if(!stream()){fault="SECTOR READ";return;}
    float h=surface(x,y,z);
    pz=fabsf(h-z)<2?h:z;
}
void park(int model,float x,float y,float z,float a){
    towModel=0;
    if(damageMask||paintJob)active.id=0;
    damageMask=paintJob=0;wreck={};vehicle(active,model);carX=x;carY=y;carZ=z;heading=a;
    motorState={};vehicleHP=maxVehicleHP;
    float h=surface(x,y,z);
    if(fabsf(h-z)<2)carZ=h;
}
void restart();
void crime(int);
#include "mission.inc"
#include "dialogue.inc"
#include "guide.inc"
#include "sweet.inc"
#include "seville.inc"
#include "los_santos.inc"
#include "travel.inc"
#include "cheats.inc"
#include "simulation.inc"
#include "display.inc"
#include "save.inc"
#include "player.inc"
void restart(){
    effect=0;talking=-1;resetCheats();weapon=346;memset(rounds,0,sizeof rounds);
    greenShirt=false;
    memset(taken,0,sizeof taken);timeGame=minutes=phase=attack=hurt=wantedTime=0;
    money=ammo=armor=stars=respect=camMode=collected=tagCount=0;health=100;spray=0;
    paused=armed=false;room=-1;lastCell=-1;active.id=0;msgTime=0;
    for(auto& c:cells)c.id=~0u;
    intro();guidance(0);
}
void init(){
    loaded=true;
    city=openFile("state.bin");inside=openFile("inside.bin");actors=openFile("actors.bin");
    cars=openFile("cars.bin");objects=openFile("objects.bin");script=openFile("main.scm");
    menus=openFile("menus.bin");atlas=openFile("hud.bin");tiles=openFile("map.bin");
    voices=openFile("speech.bin");travel=openFile("routes.bin");
    if(!travel){fault="ROUTES.BIN";return;}
    effects=openFile("effects.bin");
    u32 sig;
    if(!readAt(effects,0,&sig,4)||sig!=0x31584653||!readAt(effects,512,&songStart,4)){
        fault="EFFECTS.BIN";return;
    }
    damageFile=openFile("damage.bin");weatherFile=openFile("light.bin");
    if(!damageFile||!readAt(weatherFile,23*8*204,moon,sizeof moon)){fault="LIGHT / DAMAGE";return;}
    if(!readAt(voices,0,&line,sizeof line)||line.offset!=8192){fault="UPDATE SPEECH.BIN";return;}
    if(!menus||!readAt(atlas,0,&icons,sizeof icons)||!readAt(tiles,29184,mapColors,512)){fault="HUD / MENUS / MAP";return;}
    fontReady=readAt(atlas,32768,smallFont,sizeof smallFont);
    if(!fontReady||!readAt(atlas,36352,extraBlips,sizeof extraBlips)){fault="UPDATE HUD.BIN";return;}
    progress(42);
    char magic[4];
    for(auto f:{city,inside})if(!readAt(f,0,magic,4)||memcmp(magic,"SAN3",4)){fault="WORLD DATA";return;}
    if(!actors||!cars||!script){fault="MISSING DATA";return;}
    if(fseek(actors,0,SEEK_END)||ftell(actors)!=runners+72*4096){fault="UPDATE ACTORS.BIN";return;}
    if(!readAt(objects,0,objectIndex,sizeof objectIndex)||objectIndex[1024]>2048){fault="OBJECTS.BIN";return;}
    FILE* f=openFile("doors.bin");
    if(!readAt(f,0,magic,4)||memcmp(magic,"DOR2",4)||!readAt(f,4,&doorCount,4)||unsigned(doorCount)>224||
       !readAt(f,8,doors,sizeof(Door)*doorCount)){fault="DOORS.BIN";return;}
    fclose(f);f=openFile("logic.bin");
    if(!readAt(f,0,&logic,sizeof logic)||memcmp(logic.magic,"SCM3",4)){fault="LOGIC.BIN";return;}
    fclose(f);progress(76);restart();
    if(!fault){restoreGame();loadLanguage();menuRow=sequence?1:0;msgTime=0;progress(100);}
}
#include "effects.inc"
}
void bootError(const char* reason){
    box(0,0,240,135,black);text(15,35,"SA-STATE",gold,2);text(15,68,reason);text(15,90,"CHECK GAMES/SA2");
}
bool typeKey(int k){return letterKey(k);}
void loading(int percent){
    if(percent<16){box(0,0,240,135,0);return;}
    int id=loadingArt?loadingArt:percent<42?0:percent<76?1:2;
    if(screenId!=id){
        FILE* fp=openFile("menus.bin");
        if(readAt(fp,id*65024,screen,sizeof screen))screenId=id;
        if(fp)fclose(fp);
    }
    if(id){box(18,120,87,6,0);box(19,121,85,4,0x2285);box(19,121,85*percent/100,4,0x66ee);}
}
const char* gameStatus(){return fault?fault:driving?"DRIVE":"WALK";}
void tick(unsigned keys,float dt){
    if(!loaded)init();
    if(fault){bootError(fault);return;}
    unsigned tap=keys&~previous;previous=keys;
    fpsTime+=dt;frames++;
    if(fpsTime>=1){fps=int(frames/fpsTime+.5f);fpsTime=0;frames=0;}
    dt=clamp(dt,.001f,.14f);
    if(splashTime>0){
        if(tap&Pause)splashTime=0;
        else if((splashTime-=dt)<=0||tap&(Start|Hand)){splashTime=0;playScene(13,14);}
        panel(0);return;
    }
    if(movie){cinematic(tap,dt);return;}
    if(!menuPage&&!passage.time)doorsNear(tap);
    if(passage.time){
        doorStep(dt);
        if(passage.time){
            timeGame+=dt;
            if(passage.time==.8f)box(0,0,240,135,0);
            else{
                drawWorld(0);
                int shade=clamp(int(32-96*fabsf(passage.time-.8f)),0,32);
                if(shade)for(auto& row:screen)for(auto& pixel:row)pixel=swap(blend(swap(pixel),0,shade));
            }
            audio(0,dt);return;
        }
        keys=tap=0;
    }
    if(frontEnd(tap,dt)){
        if(!movie)audio(tap,dt,true);
        return;
    }
    if(tap&Reset)rescue();
    float realTime=dt;dt*=gameRate;
    if(!paused){
        timeGame+=dt;minutes+=dt*clockRate;if(minutes>=1440)minutes-=1440;
        msgTime-=dt;hurt-=dt;attack-=dt;
        auto before=stage;
        physics(keys,tap,dt);ambient(dt);fight(keys,tap);mission(dt,tap,keys);
        conversation(before);
        if(movie){cinematic(0,dt);return;}
        if(tap&SaveGame)saveGame();
        if(tap&Reload)restoreGame();
        guidance(dt);
        if(!fault)drawWorld(keys);
    }
    if(fault){bootError(fault);return;}
    hud();
    if(talking>=0)subtitles(words);
    audio(keys,realTime);
}
#ifndef __XTENSA__
#include "host.inc"
#endif
