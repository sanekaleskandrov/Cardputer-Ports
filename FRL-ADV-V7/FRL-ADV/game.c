// Shared software renderer for BinDeck, the optional Wi-Fi build and FRL Local.
#include <stdint.h>
#include <stdbool.h>
#ifdef WEB
#include <stddef.h>
void *memcpy(void *dest,const void *src,size_t n){
    uint8_t *d=dest;const uint8_t *s=src;while(n--)*d++=*s++;return dest;
}
void *memset(void *dest,int c,size_t n){
    uint8_t *d=dest;while(n--)*d++=c;return dest;
}
int memcmp(const void *p,const void *q,size_t n){
    const uint8_t *a=p,*b=q;while(n--){if(*a!=*b)return *a-*b;a++;b++;}return 0;
}
static const char *strchr(const char *p,int c){while(*p&&*p!=c)p++;return *p?p:NULL;}
#else
#include <string.h>
#ifdef HOST
#include <stdio.h>
#undef NDEBUG
#include <assert.h>
#else
#include "board.h"
#endif
#endif
#include "font.h"
typedef struct {const int16_t *v;const uint32_t *t;const uint16_t *pal;int nv,nt;float scale;} Mesh;
typedef struct {const uint16_t *px;int x,y,w,h,alpha;} Icon;
enum {PAINT,TRIM,LAMP,STOP,UNLIT,REVERSE,SEAT,DRIVER,LENS,WIN,HEADON,HEADOFF,NA_REAR,ENGINE_TEX};
#include "course.h"
#include "trees.h"
#include "fleet.h"
#include "steering.h"
#include "circuits.h"
#ifdef WEB
enum {SCALE=2};
#else
enum {SCALE=1};
#endif
enum {W=240*SCALE,H=135*SCALE, GAS=1,BRAKE=2,LEFT=4,RIGHT=8,HAND=16,RESET=32,
      VIEW=64,LOOKL=128,LOOKR=256,QUIT=512,PAUSE=1024,LIGHTKEY=2048,OK=4096,TAB=8192};
enum {HOME,GARAGE,OPTIONS,MODES,TRACKS,LESSON,CREDITS,RACE,RESULTS};
enum {TRAIN,PRACTICE,SOLO,BATTLE,TIMED,LINK};
enum {MODEL=0,WING=7,RIM=21,CALIPER,DAMPER,LUG,CHAIR,STEERING,SPEEDO,SHIFTER,LEVER,BELTS,
      GAUGE,CHARM,HOOK,RING,PLATE,DECAL,LIVERY,KIT,MOTOR,TURBO,COOLER,FILTER,INTAKE,SLOTS,
      COLOR=SLOTS,RIM_COLOR,TYRE,LOWER,CAMBER,REAR_CAMBER,OFFSET,REAR_OFFSET,TINT,
      SIZE,POSX,POSY,ROTATE,DRIVE_SIDE,POWER,CAMS,GEARBOX,ECU,PIPES,RIM_SIZE,TUNE_COUNT};
static int page,row,mode,track,model,triggers,camera,assist,meters,exitGame;
static uint8_t setup[24][TUNE_COUNT];
enum {LAYERS=12};
typedef struct {uint16_t id;uint8_t size,x,y,angle,side,flip,color,alpha,stretch,hidden;} Layer;
static Layer designs[24][LAYERS];
#define layers (designs[model])
static int selected,tool,english;
static uint8_t decals[LAYERS][544] __attribute__((aligned(4)));
static float phase;
#define tune (setup[model])
#define path raceData.points
// Distinct source bits keep W held when the up arrow is released, etc.
static int keyBit(int id){
    switch(id){
        case 16:return GAS;case 31:return BRAKE;case 30:return LEFT;case 32:return RIGHT;
        case 39:return GAS<<16;case 53:return BRAKE<<16;
        case 52:return LEFT<<16;case 54:return RIGHT<<16;
        case 55:return HAND;case 18:return RESET;case 48:return VIEW;
        case 15:return LOOKL;case 17:return LOOKR;case 24:return PAUSE;
        case 38:return LIGHTKEY;case 41:return OK;case 14:return TAB;
        case 0:case 13:return QUIT;
        default:return 0;
    }
}
static int controls(int raw,bool g0){
    int k=(raw&65535)|(raw>>16);
    if(page==RACE&&triggers){
        if(g0)k|=GAS;
        if(k&(OK|TAB))k|=BRAKE;
    }
    return k;
}
#define RGB(r,g,b) (((r)>>3)*2048+((g)>>2)*32+((b)>>3))
#define PI 3.14159265f
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static float limit(float x,float a,float b){return minf(b,maxf(a,x));}
static float absf(float x){return x<0?-x:x;}
static float wrap(float x){while(x>PI)x-=2*PI;while(x<-PI)x+=2*PI;return x;}
static float sn(float a){
    a=wrap(a);if(a>PI*.5f)a=PI-a;if(a<-PI*.5f)a=-PI-a;
    float b=a*a;
    return a*(1+b*(-.16666666f+b*(.008333331f+b*(-.000198409f+b*.000002752f))));
}
static float cs(float a){return sn(a+PI*.5f);}
#include "imu.h"
static uint16_t frame[H][W] __attribute__((aligned(4)));
#if defined(FRL_WIFI) || defined(BANDS)
enum {ROWS=48};
static int topRow;
#else
enum {ROWS=H,topRow=0};
#endif
static uint16_t depth[ROWS][W];
static float height(float x,float z);
static int16_t blockY[128],markerY[72];
#include "store.h"
static int stage(int id){
    return (id==FILTER?0:id==PIPES?6:id==COOLER?12:18)+(tune[id]?((tune[id]-1)%6):0);
}
static int stageValue(int id,int field){
    return levels[18*(id-POWER)+3*tune[id]+field];
}
static int limitRPM(void){return motors[36*engine()+2]+stageValue(ECU,2);}
static bool hasTurbo(void){return fitted[INTAKE].flags||tune[TURBO];}
static int torque(void){
    int total=motors[36*engine()+1]+fitted[INTAKE].bonus;
    for(int i=POWER;i<=ECU;i++)total+=stageValue(i,1);
    int pct=2*fitted[INTAKE].aux+intakeGain[stage(FILTER)]+intakeGain[stage(PIPES)]
           +intakeGain[stage(COOLER)]+intakeGain[stage(TURBO)];
    total=total*(200+pct)/200;
    int cap=stageValue(POWER,2);
    return total>cap?cap:total;
}
static inline int surfaceOffset(int x,int y){
    if((unsigned)x>=1536||(unsigned)y>=768)return -1;
    unsigned row=(unsigned)y/6;
    int block=((uint16_t*)ground)[(row>>2)*48+(x>>5)];
    if((unsigned)block>=960)return -1;
    if(block>=256)block=ground[3072+(block-256)*16+(row&3)*4+((x>>3)&3)];
    return 14336+block*24+(y-row*6)*4+((x&7)>>1);
}
static inline int surfaceAt(int x,int y){
    int k=surfaceOffset(x,y);
    return k<0?8:(ground[k]>>((x&1)*4))&15;
}
typedef struct {
    float x,z,yaw,speed,steer,slide,spin,look,score,clock,lapTime,best;
    float wear,rpm,boost,wheel,rear,lateral,roll,pitch,lock,lead,wheelspin;
    int checkpoint,laps,view,paused,started,keys,lamps,gear;
} Car;
static Car car;
#ifdef WEB
static int guest;
#endif
#include "link.h"
static float homeAngle,aimX,aimY,aimZ,aimRange,aimPitch,goalAngle;
static int tuning;
typedef struct {float x,z,y,yaw,age;} Trail;
// The editor snapshot expires on leaving the garage. reset() clears the
// trail cursor before any race uses the same memory.
static union {Trail marks[44];Layer edit[LAYERS];} scratch;
#define savedDesign scratch.edit
#define trail scratch.marks
static int cursor;
typedef struct {float angle,rate;} Pendulum;
typedef struct {
    float x,y,z,vx,vy,vz,yaw,spin,age,px,py,pz;
    int slot;
} Debris;
static Debris *loose;
static struct {
    Pendulum swing[2][2];
    float crush[4],offset[4];
    unsigned missing;
    Debris piece[5];
} damage;
static float grade,banking;
static float slope(float a,float b){
    return (height(car.x+a,car.z+b)-height(car.x-a,car.z-b))*.5f;
}
static void reset(void){
    if(page==RACE)prepareScene();
    if(page==RACE||page==HOME)memset(&damage,0,sizeof damage);
    cursor=0;
    grade=banking=0;
    car=(Car){.x=path[0]/32.f,.z=path[1]/32.f,.yaw=raceData.yaw,
              .checkpoint=10,.best=car.best,.rpm=1,.lamps=1,.gear=10,.view=camera,.lead=3};
#ifdef WEB
    if(guest){car.x+=5.5f*sn(car.yaw);car.z+=5.5f*cs(car.yaw);}
#endif
}
static void stock(int i){
    uint8_t *t=setup[i];const uint8_t *p=defaults[i];
    memset(t,0,sizeof setup[0]);memset(designs[i],0,sizeof designs[i]);
    t[COLOR]=44;t[LIVERY]=p[0];t[RIM_SIZE]=p[1];t[OFFSET]=t[REAR_OFFSET]=p[2];
    t[RIM_COLOR]=p[3];t[LOWER]=p[4];t[CAMBER]=p[5];t[REAR_CAMBER]=p[6];
}
static int paint(void){return tune[COLOR]==44?originalPaint[model]:paints[tune[COLOR]];}
static void initGame(void){
    peerTTL=0;received=0;
    loose=NULL;gyro=0;neutral=bank=steering=0;
    selected=tool=english=0;phase=0;
    section=opponent=tuning=0;homeAngle=PI-.93f;
    for(int i=0;i<24;i++)stock(i);
    page=HOME;mode=PRACTICE;track=1;model=row=triggers=camera=exitGame=0;assist=meters=1;
    openGarage();prepareScene();car.best=0;reset();
}
static void menuInput(int keys,int pressed,float dt);
static float sq(float x){return x*x;}
static float heading(float x,float z){
    float u=absf(x),v=absf(z),a=minf(u,v)/maxf(.001f,maxf(u,v));
    a*=.785398f+.273f*(1-a);
    if(u>v)a=PI*.5f-a;
    if(z<0)a=PI-a;
    return x<0?-a:a;
}
static void leader(float *x,float *z,float *yaw){
    int i=(int)car.lead;
    float t=car.lead-i;
    const int16_t *p=path+i*2;
    *x=(p[0]+t*(p[2]-p[0]))/32.f;*z=(p[1]+t*(p[3]-p[1]))/32.f;
    int j=2*((i+3)%200);
    *yaw=heading(path[j]-p[0],path[j+1]-p[1]);
}
static void detach(int slot,float x,float y,float z,float kick){
    if(!fitted[slot].bytes||(damage.missing&(1u<<slot)))return;
    damage.missing|=1u<<slot;
    float a=sn(car.yaw),b=cs(car.yaw);
    int i=0;
    for(int j=1;j<5&&damage.piece[i].slot;j++)if(!damage.piece[j].slot||damage.piece[j].age>damage.piece[i].age)i=j;
    float vx=car.lateral*.45f+kick,vz=car.speed*.35f+z;
    damage.piece[i]=(Debris){car.x+b*x+a*z,y,car.z+b*z-a*x,b*vx+a*vz,2.1f,b*vz-a*vx,
                              car.yaw,2.8f*kick,0,x,y,z,slot};
}
// Contact normal points away from the obstacle. Store the dent in car space.
static void hit(float side,float along,float at,float speed){
    if(speed<2.6f)return;
    bool end=absf(along)>absf(side);
    int zone=end?(along<0?0:1):(side>0?2:3);
    float *dent=damage.crush+zone;
    float offset=end?limit(-side,-.72f,.72f):at;
    if(!*dent||speed>6)damage.offset[zone]=offset;
    *dent=minf(.51f,*dent+(speed-2.6f)*.031f);
    for(int i=0;i<2;i++){
        damage.swing[i][0].rate-=side*minf(8,speed);
        damage.swing[i][1].rate-=along*minf(8,speed);
    }
    if(*dent<.23f)return;
    float kick=side<0?-1.5f:1.5f;
    if(end){
        detach(4+zone,0,.39f,zone?anchor(5)-.08f:1.84f,kick);
        if(*dent>.43f){
            if(zone)detach(WING,0,anchor(4)+.12f,anchor(5),-kick);
            else detach(6,0,.76f,1.18f,-kick);
        }
    }else{
        int right=zone==3;
        float x=right?.84f:-.84f;
        detach(13+right,x,.22f,0,kick);
        if(absf(at)>.4f||*dent>.38f)
            detach((at>=0?9:11)+right,x,.52f,at>=0?anchor(1):anchor(3),kick);
    }
}
static void dynamics(float lateral,float forward,float dt){
    for(int i=0;i<2;i++){
        if(!tune[i?RING:CHARM])continue;
        for(int j=0;j<2;j++){
            Pendulum *p=&damage.swing[i][j];
            float force=j?forward+(i?.005f*car.speed*absf(car.speed):0):lateral-(i?1.9f:0)*sq(car.spin);
            p->rate-=dt*((9.81f*sn(p->angle)+force*cs(p->angle))*(i?5.3f:8.f)+(i?2.7f:1.85f)*p->rate);
            p->angle+=p->rate*dt;
            if(absf(p->angle)>1.24f){p->angle=limit(p->angle,-1.24f,1.24f);p->rate*=-.23f;}
        }
    }
    for(int i=0;i<5;i++){
        Debris *p=damage.piece+i;
        if(!p->slot||p->age>=9)continue;
        p->age+=dt;p->vy-=9.81f*dt;p->y+=p->vy*dt;
        if(p->y<.14f){
            p->y=.14f;p->vy=p->vy<-.6f?-.32f*p->vy:0;
            float drag=1-4*dt;p->vx*=drag;p->vz*=drag;p->spin*=drag;
        }
        p->x+=dt*p->vx;p->z+=dt*p->vz;p->yaw=wrap(p->yaw+dt*p->spin);
    }
}
static void step(int k,float dt){
    Car *p=&car;
    int dir=!!(k&RIGHT)-!!(k&LEFT),pedal=k&BRAKE?-1:!!(k&GAS);
    float v=p->speed,mag=absf(v);
    bool dirt=surfaceAt((int)(768+raceData.sx*p->x),(int)(384+raceData.sz*p->z))>=8;
    bool hand=k&HAND;
    if(pedal)p->started=1;
    if(p->started)p->clock+=dt;
    float target=gyro>0&&!(k&(LEFT|RIGHT))?steering:dir;
    p->steer+=limit(target-p->steer,-dt*5.7f,dt*5.7f);
    p->keys=k;
    const uint16_t *motor=motors+36*engine();
    float redline=limitRPM()*.001f;
    static const float ratio[]={0,.57f,.36f,.25f,.19f,.15f};
    int gear=p->gear>5?1:p->gear;
    if(gear<5&&mag*ratio[gear]>redline*.96f)gear++;
    else if(gear>1&&mag*ratio[gear-1]<redline*.78f)gear--;
    p->gear=v<-.1f?11:mag<.1f?10:gear;
    float r=ratio[gear],rev=mag*r;
    if(pedal>0)rev=maxf(2.6f,rev+minf(2.4f,absf(p->lateral)*.27f));
    p->rpm+=(limit(rev,1,redline)-p->rpm)*dt*10;
    p->boost+=((pedal>0?limit((p->rpm-2)*.24f,0,1.3f):0)-p->boost)*dt*6;
    float curve=motor[3+(int)limit(32*(p->rpm-1)/(redline-1),0,32)]/160.f;
    float power=(motor[0]+(torque()-motor[0])*minf(1,p->boost))*curve;
    float drive=power*r*103/mass[model]*(stageValue(GEARBOX,2)/78.f);
    float grip=(dirt?.48f:1)*(.60f+.004f*rubber[2*tune[TYRE]+1])*(1-.39f*p->wear);
    // Rear slip builds under power as cornering consumes the tyre's grip.
    // Keep a rolling start and small steering corrections below breakaway.
    float load=limit((absf(p->steer)-.24f)*1.32f+absf(p->slide)*2,0,1);
    float slip=pedal>0&&!hand?load*limit((v-5)*.19f,0,1)*limit(.65f+drive/(12*grip),0,1):0;
    p->wheelspin+=(slip-p->wheelspin)*dt*(slip>p->wheelspin?17:6);
    float braking=(13+.3f*tune[CALIPER])*grip;
    float ax=pedal*v<0?braking:pedal>0?minf(9*grip,drive):4;
    float drag=.41f+.0033f*mag*mag+(dirt?mag*.64f:0)+(hand?7.2f:0)+absf(p->slide)*2;
    if((k&(BRAKE|GAS))==(BRAKE|GAS))v-=limit(v,-braking*dt,braking*dt);
    else v+=pedal*ax*dt;
    if(p->started)v-=9.81f*grade*dt;
    v-=limit(v,-drag*dt,drag*dt);
    p->wheel=wrap(p->wheel+v*dt/.325f);
    if(!hand)p->rear=wrap(p->rear+(v+9*p->wheelspin+(pedal>0?maxf(0,drive-6*grip)*2:0))*dt/.325f);
    // Two axle model in vehicle coordinates. The yaw moment is the
    // difference between lateral forces times their lever arms.
    float half=(anchor(1)-anchor(3))*.5f,den=maxf(4,mag);
    float steer=p->steer*(.64f/(1+.049f*mag));
    if(assist&&v>3){
        float into=limit(p->slide*p->steer*4,0,1);
        steer-=p->slide*(.89f+.49f*into)+.064f*p->spin;
        steer=limit(steer,-.95f,.95f);
    }
    p->lock=steer;
    float front=(v*steer-p->lateral-half*p->spin)/den;
    float rear=(half*p->spin-p->lateral)/den;
    float transfer=limit(p->pitch*4,-.14f,.14f);
    float fmax=6.9f*grip*(1-transfer+.012f*tune[LOWER]-.0075f*tune[CAMBER]);
    float rmax=7.2f*grip*(1+transfer-.0075f*tune[REAR_CAMBER]);
    if(hand)rmax*=.09f;
    else rmax*=1-.62f*p->wheelspin;
    float ff=limit(front*44,-fmax,fmax),fr=limit(rear*48,-rmax,rmax);
    float moment=(ff-fr)*half/(mass[model]*.001f*sq(half));
    p->spin+=dt*(moment-p->spin*(1.15f+maxf(0,4-mag)));
    p->spin=limit(p->spin,-2.8f,2.8f);
    float delta=p->spin*dt,co=cs(delta),si=sn(delta);
    p->yaw=wrap(p->yaw+delta);
    float side=p->lateral+dt*(ff+fr);
    dynamics(ff+fr,(v-p->speed)/dt,dt);
    p->speed=limit(v*co+side*si,-8,52);
    p->lateral=(side*co-v*si)*(1-dt*(.09f+maxf(0,3-mag)));
    p->slide=limit(-p->lateral/maxf(3,mag),-1.28f,1.28f);
    p->roll+=dt*8*((ff+fr)*.004f/(1+.065f*tune[DAMPER])-p->roll);
    p->pitch+=dt*7*(limit((pedal*ax-drag)*.002f,-.025f,.02f)-p->pitch);
    float sx=sn(p->yaw),cz=cs(p->yaw);
    float x=p->x+dt*(p->speed*sx+p->lateral*cz),z=p->z+dt*(p->speed*cz-p->lateral*sx);
    float xmax=raceData.xmax,zmax=raceData.zmax;
    if(absf(x)>xmax||absf(z)>zmax){
        float nx=absf(x)>xmax?(x<0?1:-1):0,nz=nx?0:(z<0?1:-1);
        float u=nx*cz-nz*sx,w=nx*sx+nz*cz;
        hit(u,w,0,-u*p->lateral-w*p->speed);
        x=limit(x,-xmax,xmax);z=limit(z,-zmax,zmax);
        p->speed=-v*.22f;p->lateral*=.25f;p->spin*=.4f;
    }
    // Test the longest horizontal edges of the original concrete blocks.
    for(int pass=track>=4;pass<2;pass++){
      const int16_t *edges=pass?raceData.blocks:walls;
      int end=pass?4*raceData.nb:(int)(sizeof walls/sizeof *walls);
      for(int i=0;i<end;i+=4){
        float u=edges[i]/64.f,w=edges[i+1]/64.f;
        if(absf(x-u)>8||absf(z-w)>8)continue;
        float dx=edges[i+2]/64.f,dz=edges[i+3]/64.f;
        for(int j=-1;j<=1;j++){
        float at=1.09f*j,a=x+at*sx-u,b=z+at*cz-w;
        float t=limit((a*dx+b*dz)/(dx*dx+dz*dz),0,1);
        a-=dx*t;b-=dz*t;
        float d=a*a+b*b;
        if(d<.81f&&d>.0001f){
            float push=(.81f-d)/(.81f+d);
            x+=a*push;z+=b*push;
            float along=a*sx+b*cz,cross=a*cz-b*sx;
            float impact=(p->speed*along+(p->lateral+at*p->spin)*cross)/d;
            if(impact<0){
                hit(cross,along,at,-impact*.9f);
                float impulse=1.12f*impact/(1+.53f*sq(at*cross)/d);
                p->speed-=impulse*along;p->lateral-=impulse*cross;
                p->spin=limit(p->spin-.53f*at*impulse*cross,-2.8f,2.8f);
            }
        }
        }
      }
    }
    p->x=x;p->z=z;
    for(int i=0;i<cursor&&i<44;i++)trail[i].age+=dt;
    if(mode==BATTLE&&p->started){
        float u,w,h;leader(&u,&w,&h);
        float distance=sq(x-u)+sq(z-w);
        if(distance>12&&distance<225&&v>4)p->score+=dt*(225-distance)*(.3f+absf(p->slide));
        p->lead+=dt*minf(16,3+p->clock*4)*200/raceData.length;
        if(p->lead>=200)p->lead-=200;
    }
    if(!dirt&&v>7&&absf(p->slide)>.25f){
        if(mode!=BATTLE&&mode!=TIMED)p->score+=dt*v*absf(p->slide)*12;
        p->wear=minf(1,p->wear+dt*v*absf(p->slide)*.08f/rubber[2*tune[TYRE]]);
        if(!cursor||trail[(cursor-1)%44].age>.047f){
            trail[cursor%44]=(Trail){x-sx*1.14f,z-cz*1.14f,0,p->yaw,0};cursor++;
        }
    }
    int n=p->checkpoint;
    if(sq(x-path[2*n]/32.f)+sq(z-path[2*n+1]/32.f)<sq(maxf(13,raceData.length*.006f))){
        if(n==200){
            p->laps++;p->lapTime=p->clock;
            if(!p->best||p->clock<p->best)p->best=p->clock;
            p->clock=0;p->checkpoint=10;
            if(mode!=PRACTICE&&mode!=LINK)page=RESULTS;
        }else p->checkpoint+=10;
    }
    if(k&(LOOKL|LOOKR))p->look=wrap(p->look+(!!(k&LOOKR)-!!(k&LOOKL))*2.2f*dt);
    else p->look*=1-minf(1,dt*6);
}
static void update(int keys,int pressed,float dt){
    if(peerTTL>0)peerTTL-=dt;
    if(page!=RACE||!loaded){menuInput(keys,pressed,dt);prepareScene();return;}
    if(pressed&QUIT){page=TRACKS;peerTTL=0;received=0;return;}
    if(pressed&RESET){reset();return;}
    if(pressed&PAUSE)car.paused=!car.paused;
    if(pressed&VIEW)camera=car.view=(car.view+1)%6;
    if(pressed&LIGHTKEY)car.lamps=!car.lamps;
    if(car.paused)return;
    grade=terrain==&detail?limit(slope(sn(car.yaw),cs(car.yaw)),-.35f,.35f):0;
    dt=minf(dt,.15f);
    while(dt>0&&page==RACE){float part=minf(.01f,dt);step(keys,part);dt-=part;}
}
// Camera-space clipping followed by perspective projection. Depth is
// reciprocal camera Z, interpolated in screen space, including on the car.
typedef struct {float x,y,z;} V;
static uint8_t masks[420];
// Behind the near plane store camera coordinates, otherwise screen coordinates.
static V vertices[420];
static float camX,camY,camZ,s,c,tilt,up,carY;
static const float nearZ=.55f,focus=155.f*SCALE;
static V world(float x,float y,float z){
    x-=camX;z-=camZ;y-=camY;
    float d=x*s+z*c;
    return (V){x*c-z*s,y*up+d*tilt,d*up-y*tilt};
}
static V project(V a){
    float iz=1/a.z;
    return (V){W*.5f+a.x*(focus*iz),H*.5f-a.y*(focus*iz),32000*iz};
}
static V unproject(int i){
    V p=vertices[i];if(masks[i]&1)return p;
    float z=32000/p.z;
    return (V){(p.x-W*.5f)*z/focus,(H*.5f-p.y)*z/focus,z};
}
static int ceilInt(float x){int i=(int)x;return i+(x>i);}
static uint16_t blend(unsigned a,unsigned b,unsigned t){
    unsigned rb=((a&0xf81f)*(32-t)+(b&0xf81f)*t)>>5;
    unsigned g=((a&0x07e0)*(32-t)+(b&0x07e0)*t)>>5;
    return (rb&0xf81f)|(g&0x07e0);
}
static unsigned roadColor(int x,int y){
    return raceData.palette[surfaceAt(x,y)];
}
typedef struct {float u,v,ux,vx,uy,vy,x,y;int mat,light;} Shader;
static Shader tex;
static uint16_t sample(const uint8_t *sheet,unsigned i){
    return ((const uint16_t*)sheet)[(sheet[32+(i>>1)]>>((i&1)*4))&15];
}
static unsigned highRes(const uint8_t *sheet,unsigned u,unsigned v){
    unsigned tile=sheet[2080+(v>>2)*64+(u>>2)];
    return sample(sheet,tile*16+(v&3)*4+(u&3));
}
static unsigned compactTex(const uint8_t *sheet,unsigned x,unsigned y){
    unsigned tile=sheet[1056+(y>>3)*32+(x>>3)]&127;
    return sample(sheet,tile*16+((y>>1)&3)*4+((x>>1)&3));
}
static unsigned vinyl(int i,int u,int v){
    const uint8_t *sheet=decals[i];
    int n=decalSize[i];
    if(n==32)return sample(sheet,v*32+u);
    if(n==60){
        unsigned k=(v>>1)*30+(u>>1),t=(sheet[64+(k>>1)]>>((k&1)*4))&15;
        return sample(sheet,4*t+2*(v&1)+(u&1));
    }
    int tile=sheet[544-(n*n>>4)+(v>>2)*(n>>2)+(u>>2)];
    return sample(sheet,tile*16+(v&3)*4+(u&3));
}
static uint16_t applyInk(int bg,unsigned ink){
    return blend(bg,RGB((ink>>12)*17,((ink>>8)&15)*17,((ink>>4)&15)*17),(ink&15)*2);
}
static float decalX,decalZ,decalS,decalC,rotC[LAYERS],rotS[LAYERS];
static int layerCount;
static int sticker(int col,int px,int py,float w){
    float r=32000*w,d=r*(up+(H*.5f-py)*tilt/focus),u=r*(px-W*.5f)/focus;
    float z=decalZ+d*decalC-u*decalS,x=decalX+u*decalC+d*decalS;
    float y=camY-carY+r*((H*.5f-py)*up/focus-tilt)-.025f-car.roll*x-car.pitch*z+.02f*tune[LOWER];
    for(int i=0;i<layerCount;i++){
        const Layer *l=&layers[i];
        if(!l->id||!l->alpha||l->hidden)continue;
        float u,v;
        if(l->side==3){
            if(y<.61f||absf(x)>.83f)continue;
            u=x;v=z;
        }else{
            if(absf(x)<.57f||(l->side&&l->side!=(x<0?1:2)))continue;
            u=x<0?-z:z;v=y-.57f;
        }
        u-=.05f*(l->x-40);v-=.05f*(l->y-40);
        unsigned n=decalSize[i];
        int a=(int)(n*.5f+u*rotC[i]+v*rotS[i]),b=(int)(n*.5f+(u*rotS[i]-v*rotC[i])*(l->stretch+1)*.1f);
        if((unsigned)a>=n||(unsigned)b>=n)continue;
        unsigned ink=vinyl(i,l->flip?(int)n-1-a:a,b);
        if(ink&15)col=blend(col,l->color?paints[l->color-1]:applyInk(0,ink|15),((ink&15)*l->alpha+7)/15);
    }
    return col;
}
static uint16_t material(int u,int v,int bg){
    int m=tex.mat;
    unsigned x=(unsigned)u&255,y=(unsigned)v&255;
    unsigned i=(y>>2)*64+(x>>2);
    if(m==WIN||m==LENS){
        unsigned mask=(garage[18608+(i>>2)]>>((i&3)*2))&3;
        // The APK's glass sheet is black with alpha used for the rubber trim.
        // Keep the windows clear and put a faint sky reflection over them.
        int tint=m==LENS?2:6+tune[TINT]*3;
        if(m==WIN&&((x+y*2+(int)(car.look*9))&63)<4)tint+=3;
        return blend(blend(bg,tint>10?RGB(28,54,76):RGB(131,187,216),tint),RGB(12,18,24),mask*10);
    }
    unsigned col=m==DRIVER||m==SEAT||m==ENGINE_TEX?
        compactTex(m==SEAT&&page==HOME&&tex.light>32?ground:garage+(m==DRIVER?12368:m==SEAT?14448:16528),x,y):
        highRes(garage+(m==PAINT?16:6192),x,y);
    if(page==GARAGE&&section==3&&m!=PAINT)col=blend(col,RGB(141,157,184),10);
    if(page==GARAGE&&section==4&&m==TRIM)col=blend(col,paint(),7);
    if(m==PAINT){
        if(opponent||paint()!=65535)col=blend(0,opponent?RGB(245,94,34):paint(),(col>>11)+1);
        if(tune[LIVERY]&&!opponent)col=applyInk(col,highRes(part[LIVERY],x,y));
    }
    if(m==NA_REAR&&(car.keys&(BRAKE|HAND))&&(col>>11)>10)return RGB(255,30,17);
    return blend(m==PAINT?RGB(15,24,39):0,col,tex.light&63);
}
static inline void span(int y,V a,V b,uint16_t col){
    if(a.x>b.x){V t=a;a=b;b=t;}
    int lo=ceilInt(a.x),hi=ceilInt(b.x);
    if(lo<0)lo=0;
    if(hi>W)hi=W;
    if(lo>=hi||b.x-a.x<.0001f)return;
    float dz=(b.z-a.z)/(b.x-a.x),iz=a.z+dz*(lo-a.x);
    if(col==1){
        float u=tex.u+tex.ux*(lo-tex.x)+tex.uy*(y-tex.y);
        float v=tex.v+tex.vx*(lo-tex.x)+tex.vy*(y-tex.y);
        for(int i=lo;i<hi;i++,iz+=dz,u+=tex.ux,v+=tex.vx)if(iz>depth[y-topRow][i]){
            float w=1/iz;
            int pixel=material((int)(u*w),(int)(v*w),frame[y][i]);
            if(tex.mat==PAINT&&layerCount&&!opponent)pixel=sticker(pixel,i,y,w);
            frame[y][i]=pixel;
            depth[y-topRow][i]=(uint16_t)iz;
        }
        return;
    }
    if(col>=2&&col<=6&&page==GARAGE){
        float py=(H*.5f-y)/focus,d=up+py*tilt;
        for(int i=lo;i<hi;i++,iz+=dz)if(iz>depth[y-topRow][i]){
            float r=32000/iz,px=(i-W*.5f)/focus;
            float x=camX+r*(s*d+c*px),z=camZ+r*(c*d-s*px);
            float h=camY+r*(py*up-tilt);
            int u=col==2?74-z*10:col==3?75+z*10:col==4?199-x*10:col==5?199+x*10:96+x*17;
            int v=col==6?181+z*9:(col==2||col==4?51:104)-h*10;
            frame[y][i]=highRes(ground+11000,u&255,v&255);depth[y-topRow][i]=iz;
        }
        return;
    }
    if(!col&&page!=RACE)col=page==HOME?RGB(156,161,162):RGB(12,13,16);
    if(col){
        for(int i=lo;i<hi;i++,iz+=dz)if(iz>depth[y-topRow][i]){
            depth[y-topRow][i]=(uint16_t)iz;frame[y][i]=col;
        }
        return;
    }
    // Reconstruct road texture coordinates from the depth of the triangle
    // at both ends of a short span, then interpolate within the span.
    float d=up+(H*.5f-y)*(tilt/focus);
    while(lo<hi){
        int n=hi-lo>8?8:hi-lo;
        float k=(lo-W*.5f)/focus,r=32000/maxf(iz,1);
        float u=(d*s+k*c)*r,w=(d*c-k*s)*r;
        k+=(n-1)/focus;r=32000/maxf(iz+dz*(n-1),1);
        float inv=n>1?1.f/(n-1):0;
        float du=((d*s+k*c)*r-u)*inv*raceData.sx,dw=((d*c-k*s)*r-w)*inv*raceData.sz;
        u=768+raceData.sx*(u+camX);w=384+raceData.sz*(w+camZ);
        int lastX=-100000,lastZ=0;
        unsigned a0=0,a1=0,b0=0,b1=0;
        for(int j=0;j<n;j++,lo++,iz+=dz,u+=du,w+=dw)if(iz>depth[y-topRow][lo]){
            unsigned px;
            if(iz>(SCALE==1?2800:950)){
                // Multiple screen pixels typically cover one road texel.
                // Reuse the four taps until we cross its boundary.
                int fx=(int)(u*32)-16,fz=(int)(w*32)-16,x=fx>>5,z=fz>>5;
                if(x!=lastX||z!=lastZ){
                    lastX=x;lastZ=z;
                    int k=surfaceOffset(x,z);
                    if(k>=0&&!(x&1)&&z%6!=5){
                        const uint16_t *p=raceData.palette;
                        unsigned t=ground[k],b=ground[k+4];
                        a0=p[t&15];a1=p[t>>4];b0=p[b&15];b1=p[b>>4];
                    }else{
                        a0=roadColor(x,z);a1=roadColor(x+1,z);
                        b0=roadColor(x,z+1);b1=roadColor(x+1,z+1);
                    }
                }
                px=a0;
                if((a0^a1)|(a0^b0)|(a0^b1))
                    px=blend(blend(a0,a1,fx&31),blend(b0,b1,fx&31),fz&31);
                unsigned t=(unsigned)(fx>>3)+8191u*(unsigned)(fz>>3);
                if(((t^(t>>6))*2654435761u>>29)==0&&(px&31)&&(px&2016)&&px>2048)px-=0x0841;
            }else px=roadColor((int)u,(int)w);
            depth[y-topRow][lo]=(uint16_t)iz;frame[y][lo]=px;
        }
    }
}
static void raster(V a,V b,V d,uint16_t color){
    if(a.y>b.y){V t=a;a=b;b=t;}
    if(b.y>d.y){V t=b;b=d;d=t;}
    if(a.y>b.y){V t=a;a=b;b=t;}
    int first=ceilInt(a.y),last=ceilInt(d.y);
    if(first<topRow)first=topRow;
    if(last>topRow+ROWS)last=topRow+ROWS;
    if(last>H)last=H;
    if(first>=last||d.y-a.y<.0001f)return;
    float inv=1/(d.y-a.y),dx=(d.x-a.x)*inv,dz=(d.z-a.z)*inv;
    for(int half=0;half<2;half++){
        V p=half?b:a,q=half?d:b;
        int end=half?last:ceilInt(b.y);if(end>last)end=last;
        if(first>=end||q.y<=p.y)continue;
        float k=1/(q.y-p.y),u=(q.x-p.x)*k,v=(q.z-p.z)*k;
        V l={a.x+(first-a.y)*dx,0,a.z+(first-a.y)*dz};
        V r={p.x+(first-p.y)*u,0,p.z+(first-p.y)*v};
        for(;first<end;first++){span(first,l,r,color);l.x+=dx;l.z+=dz;r.x+=u;r.z+=v;}
    }
}
static void clip(V a,V b,V d,uint16_t col){
    V poly[4],in[3]={a,b,d};int n=0;
    for(int i=0;i<3;i++){
        V p=in[i],q=in[(i+1)%3];
        if(p.z>=nearZ)poly[n++]=project(p);
        if((p.z>=nearZ)!=(q.z>=nearZ)){
            float t=(nearZ-p.z)/(q.z-p.z);
            poly[n++]=project((V){p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),nearZ});
        }
    }
    for(int i=2;i<n;i++)raster(poly[0],poly[i-1],poly[i],col);
}
static void mesh(const Mesh *m){
    bool local=m==&s13;
    float sa=sn(car.yaw),ca=cs(car.yaw);
    for(int i=0;i<m->nv;i++){
        const int16_t *v=m->v+3*i;
        float x=v[0]*m->scale,y=v[1]*m->scale,z=v[2]*m->scale;
        if(m==&mountains&&terrain==&detail){x+=camX;y+=carY;z+=camZ;}
        if(local){
            z*=(-anchor(5)+.07f)/2.07f;
            y+=carY+.025f+car.roll*x+car.pitch*z-.02f*tune[LOWER];
            float u=x*ca+z*sa;z=car.z+z*ca-x*sa;x=car.x+u;
        }
        V p=world(x,y,z);
        masks[i]=(p.z<nearZ)|((p.x<-.78f*p.z)<<1)|((p.x>.78f*p.z)<<2)|
             ((absf(p.y)>.44f*p.z&&p.y>0)<<3)|((p.y<-.44f*p.z)<<4);
        vertices[i]=p.z>=nearZ?project(p):p;
    }
    for(int i=0;i<m->nt;i++){
        uint32_t f=m->t[i];
        int j=f&511,k=(f>>9)&511,l=(f>>18)&511;
        if(masks[j]&masks[k]&masks[l])continue;
        int color=m->pal[f>>27];
        if((masks[j]|masks[k]|masks[l])&1)clip(unproject(j),unproject(k),unproject(l),color);
        else raster(vertices[j],vertices[k],vertices[l],color);
    }
}
static V wheelPoint(float a,float b,float h,int side,bool front,float sw,float cw,float st,float ct,float sa,float ca){
    float dy=b*cw-a*sw,dz=a*cw+b*sw;
    float dx=side*(h-dy*.01745f*tune[front?CAMBER:REAR_CAMBER]);
    float x=side*(anchor(front?0:2)+.018f*(fitted[RIM].bonus+tune[front?OFFSET:REAR_OFFSET]))+dx*ct+dz*st;
    float z=anchor(front?1:3)+dz*ct-dx*st;
    return world(car.x+ca*x+sa*z,carY+.326f+dy+banking*x+grade*z,car.z+ca*z-sa*x);
}
static void accessory(int id,int side,bool front){
    int start=kitOffsets[id*2],end=kitOffsets[id*2+2];
    float spin=front?car.wheel:car.rear,sw=sn(spin),cw=cs(spin);
    float turn=front?car.lock:0,st=sn(turn),ct=cs(turn);
    float sa=sn(car.yaw),ca=cs(car.yaw);
    for(int i=start;i<end;i++){
        const int8_t *v=kitV+3*i;
        V p=wheelPoint(v[0]/360.f,v[1]/360.f,v[2]/360.f,side,front,sw,cw,st,ct,sa,ca);
        masks[i-start]=p.z<nearZ;
        vertices[i-start]=p.z>=nearZ?project(p):p;
    }
    int base=id<2?RGB(42,44,52):RGB(103,106,110);
    for(int i=kitOffsets[2*id+1];i<kitOffsets[2*id+3];i++){
        const uint8_t *f=kitT+4*i;
        int a=f[0]+((f[3]&32)<<3),b=f[1]+((f[3]&64)<<2),d=f[2]+((f[3]&128)<<1);
        int col=blend(RGB(9,11,15),base,(f[3]&31)+1);
        if(masks[a]|masks[b]|masks[d])clip(unproject(a),unproject(b),unproject(d),col);
        else raster(vertices[a],vertices[b],vertices[d],col);
    }
}
#include "vehicle.h"
static void triangles(const uint8_t *v,const uint8_t *f,int nt,int mat,int color){
        tex.mat=mat;
        for(int j=0;j<nt;j++,f+=4){
            if(masks[f[0]]|masks[f[1]]|masks[f[2]])continue;
            V p=vertices[f[0]],q=vertices[f[1]],r=vertices[f[2]];
            if(mat>=14){
                raster(p,q,r,blend(RGB(8,9,12),color,f[3]));
                continue;
            }
            float bx=q.x-p.x,by=q.y-p.y,cx=r.x-p.x,cy=r.y-p.y;
            float det=bx*cy-cx*by;
            if(absf(det)<.01f)continue;
            if(ceilInt(p.y)==ceilInt(q.y)&&ceilInt(q.y)==ceilInt(r.y))continue;
            float inv=1/det;
            const uint8_t *a=v+6*f[0],*e=v+6*f[1],*d=v+6*f[2];
            tex.x=p.x;tex.y=p.y;tex.u=a[4]*p.z;tex.v=a[5]*p.z;
            float bu=e[4]*q.z-tex.u,bv=e[5]*q.z-tex.v,cu=d[4]*r.z-tex.u,cv=d[5]*r.z-tex.v;
            tex.ux=(bu*cy-cu*by)*inv;tex.uy=(cu*bx-bu*cx)*inv;
            tex.vx=(bv*cy-cv*by)*inv;tex.vy=(cv*bx-bv*cx)*inv;
            tex.light=f[3]+(mat==SEAT&&color==1?64:0);
            if(mat==PAINT){
                // Recover a camera-space face normal from the inverse-depth plane.
                float nx=((q.z-p.z)*cy-(r.z-p.z)*by)*inv;
                float ny=((r.z-p.z)*bx-(q.z-p.z)*cx)*inv;
                float nz=(p.z+nx*(W*.5f-p.x)+ny*(H*.5f-p.y))/focus;
                float day=(nx*(c*.55f+s*.4f)-ny*.85f+nz*(s*.55f-c*.4f))/(absf(nx)+absf(ny)+absf(nz)+.001f);
                tex.light=(int)limit(tex.light+7*day,16,32);
            }
            raster(p,q,r,1);
        }
}
static float height(float x,float z){
    const Mesh *m=terrain;
    x/=m->scale;z/=m->scale;
    for(int i=0;i<m->nt;i++){
        uint32_t f=m->t[i];
        const int16_t *a=m->v+3*(f&511),*b=m->v+3*((f>>9)&511),*d=m->v+3*((f>>18)&511);
        if((x<a[0]&&x<b[0]&&x<d[0])||(x>a[0]&&x>b[0]&&x>d[0]))continue;
        float u=x-a[0],v=z-a[2],bx=b[0]-a[0],bz=b[2]-a[2],dx=d[0]-a[0],dz=d[2]-a[2];
        float det=bx*dz-bz*dx;
        if(absf(det)<1)continue;
        float p=(u*dz-v*dx)/det,q=(v*bx-u*bz)/det;
        if(p>=-.00001f&&q>=-.00001f&&p+q<=1.00001f)return (a[1]+p*(b[1]-a[1])+q*(d[1]-a[1]))*m->scale;
    }
    return 0;
}
static void quad(V a,V b,V d,V e,int col){clip(a,b,d,col);clip(d,e,a,col);}
static void workshop(void){
    const float x=5.445f,z=7.425f,h=4.96f;
    V a=world(x,0,z),b=world(x,0,-z),d=world(-x,0,-z),e=world(-x,0,z);
    V f=world(x,h,z),g=world(x,h,-z),j=world(-x,h,-z),k=world(-x,h,z);
    quad(a,b,g,f,2);quad(d,e,k,j,3);quad(b,d,j,g,4);quad(e,a,f,k,5);
    quad(a,b,d,e,6);quad(f,g,j,k,RGB(76,80,85));
    if(section==4)return;
    const uint8_t *p=ground;
    while(p<ground+ROOM_BYTES){
        const uint16_t *data=(const uint16_t*)p;
        int nv=data[0],nt=data[1];
        const uint32_t *faces=(const uint32_t*)(p+68+((6*nv+3)&~3));
        mesh(&(Mesh){(const int16_t*)(p+68),faces,data+2,nv,nt,1.65f/128});
        p=(const uint8_t*)(faces+nt);
    }
}
static void skidSmoke(void){
    for(int i=0;i<cursor&&i<44;i++){
        Trail *t=trail+i;
        if(t->age>4)continue;
        if(!t->y)t->y=height(t->x,t->z)+.016f;
        float u=cs(t->yaw),v=sn(t->yaw);
        for(int side=-1;side<=1;side+=2){
            float x=t->x+side*.74f*u,z=t->z-side*.74f*v;
            V a=world(x,t->y,z);
            if(a.z<.6f||absf(a.x)>.8f*a.z+1)continue;
            if((cursor>=44&&i!=cursor%44)||(cursor<44&&i>0)){
                Trail *last=&trail[(i+43)%44];
                if(last->age-t->age>0&&last->age-t->age<.1f){
                    float lx=last->x+side*.74f*cs(last->yaw),lz=last->z-side*.74f*sn(last->yaw);
                    quad(a,world(x+.16f*u,t->y,z-.16f*v),world(lx+.16f*u,last->y,lz-.16f*v),
                         world(lx,last->y,lz),RGB(94,103,109));
                }
            }
            if(t->age>.78f)continue;
            V q=project(world(x+side*t->age*.4f,t->y+.24f+t->age*.81f,z));
            int r=(int)limit((.16f+.84f*t->age)*focus/a.z,1,29*SCALE);
            for(int j=-r;j<=r;j++){
                int py=(int)q.y+j;
                if((unsigned)(py-topRow)>=ROWS||py>=H)continue;
                for(int k=-r;k<=r;k++){
                    int px=(int)q.x+k,d=r*r-j*j-k*k;
                    if(d>0&&(unsigned)px<W&&depth[py-topRow][px]<q.z){
                        int alpha=(int)(14-17*t->age)*d/(r*r);
                        frame[py][px]=blend(frame[py][px],RGB(224,228,232),alpha);
                    }
                }
            }
        }
    }
}
static void forest(void){
    for(int i=0;i<(terrain==&detail?128:80);i++){
        float x=-125+(i%26)*10.f,z=i<26?72:-76;
        if(i>=52){x=i<66?-121:129;z=(i%14)*10-65;}
        float scale=.82f+(i*17%11)*.034f;
        z+=i*29%5-2;
        float floor=-.35f;
        if(terrain==&detail){
            const int16_t *p=raceData.trees[i];
            x=p[0]/64.f;floor=p[1]/64.f;z=p[2]/64.f;
        }
        V base=world(x,floor,z);
        if(base.z< -4||absf(base.x)>base.z*.8f+8)continue;
        bool far=SCALE==1&&base.z>75;
        enum {tip=sizeof treeV/3-1};
        for(unsigned j=0;j<=tip;j++){
            if(far&&j==tip-24)j+=6;
            if(far&&j==tip-12)j=tip;
            float dx=treeV[3*j]*(scale/11),dz=treeV[3*j+2]*(scale/11);
            V a=world(x+dx,treeV[3*j+1]*(scale/7)+floor,z+dz);
            vertices[j]=a.z<nearZ?a:project(a);masks[j]=a.z<nearZ;
        }
        const uint8_t *faces=far?farTree:treeT;
        for(unsigned j=0;j<(far?sizeof farTree:sizeof treeT);j+=5){
            const uint8_t *f=faces+j;
            int a=f[0],b=f[1],d=f[2],col=f[3]+256*f[4];
            if(base.z>90)col=blend(col,RGB(167,196,209),7);
            if(masks[a]|masks[b]|masks[d])clip(unproject(a),unproject(b),unproject(d),col);
            else raster(vertices[a],vertices[b],vertices[d],col);
        }
    }
}
static void surroundings(void){
    mesh(&mountains);
    forest();
    for(int i=0;i<raceData.nb*4;i+=4){
        float x=raceData.blocks[i]/64.f,z=raceData.blocks[i+1]/64.f;
        float dx=raceData.blocks[i+2]/64.f,dz=raceData.blocks[i+3]/64.f;
        float h=blockY[i/2]/128.f+.85f,k=blockY[i/2+1]/128.f+.85f;
        V a=world(x,h,z),b=world(x+dx,k,z+dz);
        quad(a,b,world(x+dx,k-1,z+dz),world(x,h-1,z),(i&4)?RGB(233,74,45):RGB(245,239,222));
        quad(a,b,world(x+dx-.06f*dz,k,z+dz+.06f*dx),world(x-.06f*dz,h,z+.06f*dx),RGB(251,241,222));
    }
    if(terrain==&road)for(int wall=0;wall<4;wall++){
        int n=(wall&1)?19:38;
        for(int i=0;i<n;i++){
            float x=wall&1?(wall==1?113.4f:-113.4f):-113.4f+i*5.97f;
            float z=wall&1?-55.8f+i*5.88f:(wall?55.8f:-55.8f);
            float dx=wall&1?0:5.97f,dz=wall&1?5.88f:0;
            V a=world(x,0,z);
            if(a.z<-6||absf(a.x)>.8f*a.z+10)continue;
            int steel=RGB(101,114,115);
            quad(a,world(x+dx*.022f,0,z+dz*.022f),world(x+dx*.022f,3,z+dz*.022f),world(x,3,z),steel);
            for(int j=0;j<2;j++){
                float y=j?2.89f:.27f;
                quad(world(x,y,z),world(x+dx,y,z+dz),world(x+dx,y+.07f,z+dz),world(x,y+.07f,z),steel);
            }
        }
    }
    for(int i=0;i<2*raceData.nc;i+=2){
        float x=raceData.markers[i]/32.f,z=raceData.markers[i+1]/32.f;
        float h=markerY[i/2]/128.f;
        V base=world(x,h,z);
        if(base.z<0||base.z>95||absf(base.x)>base.z*.8f+1)continue;
        clip(world(x-.31f,h+.01f,z),world(x+.24f,h+.01f,z-.33f),world(x+.71f,h+.01f,z+.26f),RGB(93,100,107));
        V top=world(x,h+.93f,z),last=world(x+.32f,h,z);
        for(int j=1;j<=6;j++){
            float a=j*(PI/3);
            V next=world(x+.32f*cs(a),h,z+.32f*sn(a));
            clip(last,next,top,j&1?RGB(255,111,20):RGB(218,65,21));last=next;
        }
    }
}
static void rect(int x,int y,int w,int h,uint16_t val){
    x*=SCALE;y*=SCALE;w*=SCALE;h*=SCALE;
    for(int j=y;j<y+h&&j<H;j++)if(j>=0)
        for(int i=x;i<x+w&&i<W;i++)if(i>=0)frame[j][i]=val;
}
static void label(int x,int y,const char *t,int color,int size){
    for(;*t;t++,x+=size*6){
        const char *q=strchr(alphabet,*t);if(!q)continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
            if(letters[q-alphabet][i]&(1<<j))rect(x+i*size,y+j*size,size,size,color);
    }
}
static void number(int x,int y,int n,int len,int color,int size){
    char text[10];text[len]=0;
    while(len){text[--len]='0'+n%10;n/=10;}
    label(x,y,text,color,size);
}
enum {INK=RGB(20,29,44),WHITE=65535,ORANGE=RGB(255,114,50),CYAN=RGB(104,236,230)};
static inline void hudPixel(int x,int y,unsigned rgb,int t){
    for(int j=0;j<SCALE;j++)for(int i=0;i<SCALE;i++){
        uint16_t *p=&frame[y*SCALE+j][x*SCALE+i];
        *p=blend(*p,rgb,t);
    }
}
static void overlay(int x,int y,unsigned px,unsigned alpha){
    if((unsigned)x>=240||(unsigned)y>=135||!(px&15))return;
    unsigned rgb=RGB((px>>12)*17,((px>>8)&15)*17,((px>>4)&15)*17);
    hudPixel(x,y,rgb,((px&15)*alpha+7)/15);
}
static void icon(Icon sprite,int width){
    for(int y=0;y<sprite.h;y++)for(int x=0;x<width;x++)
        overlay(sprite.x+x,sprite.y+y,sprite.px[y*sprite.w+x],sprite.alpha);
}
static void pointer(int x,int y,float angle,const uint16_t *src,int w,int h,int pivot){
    float u=cs(angle),v=sn(angle);
    for(int j=-w;j<=w;j++)for(int i=-w;i<=w;i++){
        float a=u*i+v*j+pivot+.5f,b=u*j-v*i+.5f*h;
        if(a>=0&&b>=0&&a<w&&b<h)overlay(x+i,y+j,src[(int)b*w+(int)a],32);
    }
}
static void digit(int x,int y,int n,bool big){
    int w=big?7:5,h=big?11:8;
    const uint8_t *px=big?largeDigit:smallDigit;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int k=(n*h+j)*w+i,alpha=(px[k>>1]>>((k&1)*4))&15;
        hudPixel(x+i,y+j,RGB(228,3,3),alpha*2);
    }
}
static void hud(void){
    if(mode==LINK)label(4,4,peerTTL>0?"P2":"USB ?",peerTTL>0?CYAN:WHITE,1);
    if(!meters&&!car.paused)return;
    icon(tread,(int)(tread.w*(1-car.wear)+.5f));icon(tire,tire.w);
    icon(dial,dial.w);
    float angle=2.14f+car.rpm*.454f;
    pointer(dial.x+17,dial.y+20,angle,shadowNeedle,16,6,3);
    pointer(dial.x+17,dial.y+19,angle,needle,16,6,3);
    if(hasTurbo()){
        icon(turbo,turbo.w);
        pointer(turbo.x+8,turbo.y+8,PI+car.boost*PI*.5f,boostNeedle,9,4,2);
    }
    int speed=(int)(absf(car.speed)*3.6f+.5f);
    int x=KPH_X;
    do{digit(x,KPH_Y-1,speed%10,false);x-=5;speed/=10;}while(speed);
    digit(GEAR_X-3,GEAR_Y,car.gear,true);
    if(car.paused){
        rect(37,34,166,65,INK);rect(37,34,166,2,ORANGE);
        label(49,43,"LAP",WHITE,1);number(77,43,car.laps+1,2,WHITE,1);
        label(122,43,"DP",ORANGE,1);number(141,43,(int)car.score,7,WHITE,1);
        label(49,57,triggers?"G0 GAS   ENTER TAB BRAKE":"W S DRIVE   A D STEER",CYAN,1);
        label(49,69,"SPACE DRIFT  Q E ORBIT",WHITE,1);
        label(49,81,"V CAM  R RESET  ESC MENU",WHITE,1);
    }
}
static void incline(void){
    grade=banking=0;
    if(page==RACE&&terrain==&detail){
        float a=sn(car.yaw),b=cs(car.yaw);
        grade=limit(slope(a,b),-.35f,.35f);
        banking=limit(slope(b,-a),-.28f,.28f);
        car.roll+=banking;car.pitch+=grade;
    }
}
static void sceneBand(void){
    uiPage=0;
    float angle=car.yaw-car.slide*.78f+car.look;
    s=sn(angle);c=cs(angle);
    float back=car.view==1?10:car.view==2?4.7f:car.view==3?3.15f:5.9f;
    float rise=car.view==1?5.6f:car.view==2?1.65f:car.view==3?1.32f:2.3f;
    float pitch=car.view==1?.395f:car.view==2?.145f:car.view==3?.145f:.214f;
    if(car.view==4){rise=2.27f;back=4.25f;pitch=.083f;}
    if(car.view==5){rise=.86f;back=-1.85f;pitch=.05f;s=sn(car.yaw+car.look);c=cs(car.yaw+car.look);}
    if(page==HOME||page==GARAGE){rise=1.17f;back=5.1f;pitch=page==HOME?.054f:.15f;}
    if(page==HOME){back=4.88f;rise=1.02f;pitch=-.065f;}
    if(page==GARAGE){back=aimRange;pitch=aimPitch;rise=minf(4.78f,aimY+back*sn(pitch)/cs(pitch));}
    carY=page==GARAGE?0:height(car.x,car.z);
    camX=car.x-back*s;camZ=car.z-back*c;camY=rise+carY;
    if(page==RACE&&terrain==&detail){
        float delta=height(camX,camZ)-carY;
        camY+=delta;pitch+=limit(delta/back,-.29f,.29f);
    }
    tilt=sn(pitch);up=cs(pitch);
    if(page==HOME){camX-=.97f*c;camZ+=.97f*s;}
    if(page==GARAGE){
        camX+=cs(car.yaw)*aimX+sn(car.yaw)*aimZ;
        camZ+=cs(car.yaw)*aimZ-sn(car.yaw)*aimX;
    }
    memset(depth,0,sizeof depth);
    for(int y=topRow;y<topRow+ROWS&&y<H;y++){
        int k=(int)limit(y/SCALE+155*tilt-22,0,50);
        int bg=y<68*SCALE?RGB(65+3*k,152+k*3/2,219+k/2):RGB(130,163,85);
        for(int x=0;x<W;x++)frame[y][x]=bg;
    }
    if(page==GARAGE){
        workshop();
    }else if(page==RACE&&track>=4){
        mesh(terrain);
        surroundings();
    }else{
        mesh(&road);mesh(&fields);surroundings();mesh(&barrier);mesh(&detail);
        if(page==RACE)mesh(&lights);
    }
    if(page==RACE&&(mode==BATTLE||(mode==LINK&&peerTTL>0))){
        Car saved=car;float groundY=carY;
        if(mode==LINK){
            car.x=peerX;car.z=peerZ;car.yaw=peerYaw;
        }else leader(&car.x,&car.z,&car.yaw);
        V p=world(car.x,carY,car.z);
        if(p.z>3.1f&&absf(p.x)<.8f*p.z+2){
            opponent=1;car.roll=car.pitch=car.lock=0;car.keys=0;
            float g=grade,b=banking;
            carY=height(car.x,car.z);incline();vehicle();opponent=0;
            grade=g;banking=b;
        }
        car=saved;carY=groundY;
    }
    if(page==RACE)drawDebris();
    if(car.view==5&&page==RACE)return;
    float a=sn(car.yaw),b=cs(car.yaw);
    V corners[4];
    for(int i=0;i<4;i++){
        float x=(i==0||i==3)?-1:1,z=i<2?-2.13f:2.13f;
        corners[i]=world(car.x+b*x+a*z+.13f,carY+.025f+banking*x+grade*z,car.z-a*x+b*z+.09f);
    }
    quad(corners[0],corners[1],corners[2],corners[3],RGB(43,49,60));
    vehicle();
    if(page==HOME){
        for(int i=0;i<2;i++){
            float x=i?1.78f:1.21f,z=i?.04f:.88f;
            float wx=car.x+b*x+a*z,wz=car.z+b*z-a*x;
            V center=world(wx,height(wx,wz)+.022f,wz);
            for(int j=0;j<10;j++){
                float t=j*.628319f,u=t+.628319f;
                V left=center,right=center;
                left.x+=.45f*cs(t);right.x+=.45f*cs(u);
                left.z+=.35f*sn(t);right.z+=.35f*sn(u);
                left.y+=.35f*sn(t)*tilt;right.y+=.35f*sn(u)*tilt;
                clip(center,left,right,RGB(68,73,83));
            }
        }
        drawPart(SLOTS,0,0,0);
    }
    if(page==RACE)skidSmoke();
}
static void scene(void){
    float roll=car.roll,pitch=car.pitch;
    incline();
#if defined(FRL_WIFI) || defined(BANDS)
    for(topRow=0;topRow<H;topRow+=ROWS)sceneBand();
#else
    sceneBand();
#endif
    car.roll=roll;car.pitch=pitch;
}
#include "menu.h"
#ifdef WEB
#include "peer.h"
#elif defined(HOST)
#include "test.h"
#else
#include "card.h"
#endif
