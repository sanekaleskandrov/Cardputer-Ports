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
extern "C" void software_reset();
#endif
using std::min;
using std::max;
using std::clamp;
using u8=uint8_t;
using u16=uint16_t;
using u32=uint32_t;
alignas(4) u16 screen[135][240];
namespace {
bool russian=true;
#include "lcd.inc"
#include "save.inc"
#include "render.inc"

enum Item {Spin,Copy,Boost,Test,Spider,Clamp,Hammer,Serum,Lobotomy,Pliers,Rx,Shock,Mint,Swap,Vaccine};
enum Mod {Coin,SpiderMod,ClampMod,Shuffle,Reroll,Quest,ExtraHp,LoboMod,ShockMod,SerumMod,
          BoostMod,RxMod,SpinMod,ExtraShield,Mods};
constexpr int requirements[]={1,1,1,2,2,2,2,3,3,3,4,4,4,4};
constexpr int unlock[]={SpinMod,-1,BoostMod,-1,SpiderMod,ClampMod,-1,SerumMod,LoboMod,-1,RxMod,ShockMod,-1,-1,-1};
constexpr int odds[]={100,100,100,100,100,50,100,30,50,100,70,75,100,50,100};
enum Mode {Title,Info,Settings,Records,Options,Quit,Accept,Toss,Offer,Retract,Dispense,Drop,Choose,Bag,Target,Trade,Thinking,Effect,Swallow,Result,Over,Paused,Bench,Measurements,Fault};
Mode mode=Title,resume,back;
struct Formula {u8 count,bad,good;int8_t change;};
struct Rules {Formula defs[6];u8 order[3][6][3];} rules;
struct Pill {int type,mult;bool bad,good;int known,place;unsigned inferredSafe;};
struct Gear {int id,lives;};
struct Patient {
    int hp,hpMax,res,resMax,progress,count;
    bool invert,cure,usedSpider;
    Gear items[5];
    int find(int id)const{for(int i=0;i<count;i++)if(items[i].id==id)return i;return -1;}
    void add(Gear gear){if(count<5){items[count++]=gear;if(gear.id==Spider)usedSpider=true;}}
    void remove(int i){for(int j=i+1;j<count;j++)items[j-1]=items[j];count--;}
} patient[2];
Pill pills[24];
struct Trial {int doses,lost,quests,effects,uses;} run;
struct Benchmark {float seconds,slow;int frames,peak,bytes;} bench;
int bucket,roundNo,turn,total,goal[3],dealt,offers[4],picks,options,slot,focus,chosen,target,used,recipient;
int result,delta,rolled,deathAnim,menu,mod,help;
bool completed,perf,speed,debugView,swallowed,healing,lookUp;
int option,layout,dropType,vision,beats,offerPlaces[4];
float rerollAt=-10,visionAt=-10;
struct Decision {int step,place,extra;} ai;
float pausedAge;
float age,clockSec,warning;
u32 seed=1319441;
int randomN(int n){
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    return int(seed%unsigned(n));
}
void enter(Mode next){mode=next;age=0;}
bool enabled(int id){return id<0||(stats.wins>=unsigned(requirements[id])&&!(stats.settings&(4u<<id)));}
int formula(int i,int r){return rules.order[bucket][min(r,5)][i];}
void resetQuest(){
    int n=min(3,roundNo+2);
    for(auto& g:goal)g=formula(randomN(n),roundNo+1);
    for(auto& p:patient)p.progress=0;
}
void offer(int who,int* tray){
    int pool[15],size=0;
    for(int id=0;id<15;id++){
        if(!enabled(unlock[id])||(id==Spider&&patient[who].usedSpider)||(id==Rx&&!enabled(Quest)))continue;
        if(randomN(100)<odds[id])pool[size++]=id;
    }
    for(int i=0;i<4;i++){
        int j=randomN(size);tray[i]=pool[j];
        if(tray[i]==Spider||tray[i]==Clamp||tray[i]==Copy||tray[i]==Serum||tray[i]==Swap)pool[j]=pool[--size];
    }
}
Gear gear(int id){return {id,id==Swap?2:1};}
void setup(){
    total=dealt=focus=0;layout=randomN(256);enter(Dispense);play(34);
}
void newRound(){
    roundNo++;total=0;focus=picks=0;options=4;
    for(int i=0;i<4;i++)offerPlaces[i]=i;
    auto& bot=patient[1];
    if(bot.count<5){
        int tray[4];offer(1,tray);
        for(int j=0;j<2&&bot.count<5;j++){
            int k=randomN(4-j);
            bot.add(gear(tray[k]));tray[k]=tray[3-j];
        }
    }
    if(patient[0].count==5){setup();return;}
    offer(0,offers);enter(Offer);play(3);
}
void start(){
#ifdef __XTENSA__
    u32 now;asm volatile("rsr.ccount %0":"=a"(now));seed^=now;if(!seed)seed=1;
#endif
    for(int i=0;i<2;i++){
        auto& p=patient[i];p={};
        p.hp=p.hpMax=4+(i&&enabled(ExtraHp));
        p.res=p.resMax=5+(i&&enabled(ExtraShield));
    }
    memset(mutation,0,sizeof mutation);
    memset(changes,0,sizeof changes);visionAt=rerollAt=-10;
    run={};roundNo=0;bucket=enabled(Shuffle)?randomN(3):0;
    resetQuest();roundNo=-1;turn=0;total=0;used=-1;rolled=-1;warning=0;lookUp=false;
    deathAnim=randomN(3);
    if(enabled(Coin))enter(Toss);else newRound();
}
void nextChoice(bool newTurn=true){
    if(newTurn)ai={0,-1,-1};
    chosen=slot=0;used=-1;lookUp=false;
    enter(turn?Thinking:Choose);
}
void dispense(bool animate=false){
    int id=formula(dealt++,roundNo);auto f=rules.defs[id];
    for(int i=0;i<f.count;i++){
        pills[total]={id,1,i<f.bad,i>=f.bad&&i<f.bad+f.good,0};
        int j=randomN(total+1);std::swap(pills[j],pills[total]);total++;
    }
    for(int i=0;i<total;i++)pills[i].place=i;
    play(5);dropType=id;
    if(animate)enter(Drop);
    else if(dealt==min(roundNo+1,3))nextChoice();
}
void benchmark(){
    // Same geometry, animation clock and inventory at every progression level.
    start();turn=0;bucket=0;roundNo=5;setup();resetQuest();
    dispense();dispense();dispense();
    for(int id:{Test,Hammer,Spin,Clamp,Vaccine})patient[0].add(gear(id));
    for(int id:{Swap,Serum,Mint,Pliers,Shock})patient[1].add(gear(id));
    clockSec=0;bench={};enter(Bench);
}
void vanish(int k){
    total--;for(int j=k;j<total;j++)pills[j]=pills[j+1];
    chosen=min(chosen,max(0,total-1));
}
void health(int who,int amount){
    auto& p=patient[who];
    if(amount<0&&p.cure)amount=1;
    if(amount<0)p.res=p.resMax;
    p.cure=p.invert=false;
    p.hp=clamp(p.hp+amount,0,p.hpMax);
}
void resistance(int who,int amount){
    auto& p=patient[who];
    if(!who&&amount<0)run.lost-=amount;
    p.res=clamp(p.res+amount,0,p.resMax);
    if(!p.res)health(who,-1);
}
bool canTrade(int id,int k){
    int other=patient[1-turn].items[k].id;
    return other!=Spider&&other!=id;
}
bool canUse(int id){
    auto& p=patient[turn];
    if(id==Swap||id==Copy){
        for(int i=0;i<patient[1-turn].count;i++)if(canTrade(id,i))return true;
        return false;
    }
    if(id==Lobotomy)return p.find(Hammer)>=0;
    if(id==Rx)return total<24&&enabled(Quest);
    return true;
}
bool targetsPill(int id){return id==Boost||id==Spin||id==Hammer||id==Test||id==Clamp;}
void beginAction(int index,int pick,int other=0){
    slot=index;chosen=pick;target=other;swallowed=false;beats=0;
    used=slot<0?-1:patient[turn].items[slot].id;
    recipient=(used==Clamp||used==Spider||used==Pliers)?1-turn:turn;
    completed=healing=false;result=delta=0;
    if(used<0){play(6);enter(Swallow);}
    else{play(18+used);enter(Effect);}
}
void sideEffects(int who,int type){
    auto& p=changes[who];int sum=0;
    for(int i=0;i<44;i++){
        if(randomN(100)<(i<32?11:18)){
            int amount=min(100-p.weight[i],i<32?randomN(36):10+randomN(21));
            if(amount){mutate(who,i,amount);p.weight[i]+=amount;}
        }
        sum+=p.weight[i];
    }
    if(type%3!=0)mutate(who,1+randomN(4),40);
    if(randomN(100)<18)p.pupil=1+randomN(6);
    constexpr int chance[]={16,18,20,18,18,16,18,18};
    for(int i=0;i<21;i++){
        if(randomN(100)<(i<13?10+10*p.increases[i]:chance[i-13])){
            p.increases[i]++;
            int inc=i<13?randomN(6):i==13||i==15||i==16||i==17?10+randomN(11):randomN(21);
            p.material[i]=min(100,inc+p.material[i]);
        }
        sum+=p.material[i];
    }
    if(!who){run.effects=(sum+50)/100;vision=type;visionAt=clockSec;}
}
void takePill(){
    auto& p=patient[recipient];auto d=pills[chosen];
    int hp=p.hp,r=p.res;
    if(!recipient)run.doses++;
    healing=d.bad?p.cure:d.good;
    sideEffects(recipient,d.type);
    if(d.bad){
        bool last=true;
        for(int j=0;j<total;j++)if(j!=chosen&&pills[j].bad)last=false;
        if(last)for(int j=0;j<total;j++)if(pills[j].type==d.type)pills[j].inferredSafe=3;
    }
    if(d.bad||d.good)health(recipient,d.bad?-1:1);
    else{
        int n=rules.defs[d.type].change*d.mult*(p.invert?-1:1);
        p.invert=p.cure=false;resistance(recipient,n);
    }
    if(enabled(Quest)&&goal[p.progress]==d.type&&++p.progress==3){
        completed=true;if(!recipient)run.quests++;
        health(recipient,1);resetQuest();
    }
    delta=p.hp-hp;result=p.res-r;
    vanish(chosen);
    play(completed?17:delta<0?8+recipient:delta>0?10+recipient:result<0?13:12);
    enter(Result);
}
void apply(){
    auto& p=patient[turn];auto& rival=patient[1-turn];auto& d=pills[chosen];
    Gear own=p.items[slot];
    p.remove(slot);if(!turn)run.uses++;
    int hp=patient[recipient].hp,res=patient[recipient].res;
    switch(used){
    case Spin:
        d.bad=!d.bad;if(d.inferredSafe&(1u<<turn))d.known|=1<<turn;
        d.inferredSafe=0;ai.place=-1;break;
    case Copy:{
        int list[5],n=0;
        for(int i=0;i<rival.count;i++)if(canTrade(Copy,i))list[n++]=i;
        if(n){auto other=rival.items[list[randomN(n)]];p.add(other);p.add(other);}
        break;
    }
    case Boost:d.mult=min(32768,d.mult*2);break;
    case Test:
        d.known|=1<<turn;
        if(d.bad){
            for(int j=0;j<total;j++)if(j!=chosen&&pills[j].type==d.type)pills[j].inferredSafe|=1u<<turn;
            ai.place=-1;
        }
        break;
    case Spider:
        changes[turn].eye=2+randomN(2);health(turn,-1);
        if(p.hp){rival.resMax=max(1,rival.resMax-1);rival.res=min(rival.res,rival.resMax);}
        break;
    case Clamp:enter(Swallow);play(6);return;
    case Hammer:vanish(chosen);break;
    case Serum:p.cure=true;break;
    case Lobotomy:p.resMax++;break;
    case Pliers:{
        auto& teeth=changes[1-turn].missing;
        if(teeth!=0xfffffff){
            int k=randomN(28);while(teeth&(1u<<k))k=(k+1)%28;
            teeth|=1u<<k;
        }
        resistance(1-turn,-1);break;}
    case Rx:{
        unsigned occupied=0;
        for(int i=0;i<total;i++)occupied|=1u<<pills[i].place;
        int pos=0;while(occupied&(1u<<pos))pos++;
        if(pos>=13)layout|=256;
        pills[total++]={goal[p.progress],1,false,false,1<<turn,pos};ai.place=pos;break;}
    case Shock:p.res=p.resMax;break;
    case Mint:break;
    case Swap:
        p.add(rival.items[target]);
        if(--own.lives)rival.items[target]=own;else rival.remove(target);
        break;
    case Vaccine:p.invert=true;break;
    }
    delta=patient[recipient].hp-hp;result=patient[recipient].res-res;
    enter(Result);
}
void advance(){
    if(!patient[0].hp||!patient[1].hp){
        if(patient[0].hp)stats.wins++;else stats.losses++;
        stats.doses+=run.doses;stats.items+=run.uses;stats.best=max(stats.best,u32(roundNo+1));
        persist();enter(Over);play(patient[0].hp?15:14);return;
    }
    bool change=used<0||used==Mint||!total;
    if(change)turn=1-turn;
    if(!total)newRound();else nextChoice(change);
}
#include "decision.inc"
#include "locale.inc"
#include "interface.inc"
}
bool typeKey(int){return false;}
void loading(int percent){
    fill(0,0,W,H,ink);center(52,"SIDE EFFECTS",paper,120,2);
    fill(45,82,150,3,dim);fill(45,82,percent*3/2,3,scarlet);
}
void bootError(const char* reason){fill(0,0,W,H,ink);center(54,"SIDE EFFECTS",scarlet);center(75,reason);}
const char* gameStatus(){return "SFX FRAME MS";}
bool init(){
    restore();
    auto read=[](const char* path,void* out,int n,int offset=0){
        auto f=fopen(path,"rb");if(!f)return false;
        bool ok=readAt(f,offset,out,n);fclose(f);return ok;
    };
    if(!read(BASE "trial.bin",&rules,sizeof rules)||!read(BASE "clinic.bin",&art,sizeof art,sizeof logo)||
       !read(BASE "skin.bin",&skin,sizeof skin))return false;
    for(auto& f:rules.defs)if(f.count>6||!f.count||f.bad+f.good>f.count)return false;
    for(auto& b:rules.order)for(int r=0;r<6;r++)for(int i=0;i<min(3,r+1);i++)if(b[r][i]>=6)return false;
    audio=fopen(BASE "audio.bin","rb");
    if(!audio)audio=fopen(BASE "effects.dat","rb");
    if(!readAt(audio,0,clips,sizeof clips)||!loadMeshes()||!loadRooms())return false;
    play(34);return true;
}
void tick(unsigned keys,float dt){
    static bool loaded;
    static unsigned old;
    if(!loaded){loaded=true;if(!init())enter(Fault);}
    if(mode==Fault||ioError){bootError("CHECK GAMES/SIDEFX");return;}
    static float elapsed;
    static int frames,fps,ms;
    elapsed+=dt;frames++;
    if(elapsed>=.6f){fps=int(frames/elapsed+.5f);ms=int(1000*elapsed/frames+.5f);elapsed=0;frames=0;}
    unsigned tap=keys&~old;old=keys;
    if(tap&Use)perf=!perf;
    if(mode==Bench){
        bench.seconds+=dt;bench.slow=max(bench.slow,dt);bench.frames++;
        bench.peak=max(bench.peak,numTris);bench.bytes+=streamBytes;
        if(bench.seconds>=10.f)enter(Measurements);
    }
    dt=min(.12f,dt);clockSec+=dt;age+=dt;warning-=dt;
    if(clockSec>1325){clockSec-=1325;visionAt-=1325;rerollAt-=1325;}
    numTris=shaded=streamBytes=0;
    backgroundAudio(mode==Over?(patient[0].hp?37:38):mode<=Accept&&!(mode==Info&&back==Paused)?35:36);
    pump();input(tap);
    float aim=mode==Choose&&lookUp?float(bool(keys&Right)-bool(keys&Left))*.94f:0;
    lean+=clamp(aim-lean,-dt*2,dt*2);
    if(mode==Thinking||mode==Swallow||mode==Result||mode==Effect||(mode==Choose&&lookUp))
        cameraLift=min(1.f,cameraLift+dt*2.35f);
    else if(mode==Choose||mode==Target||mode==Drop)cameraLift=max(0.f,cameraLift-dt*2.35f);
    else if(mode!=Paused&&mode!=Info)cameraLift=0;
    paint();
    if(!debugView&&(mode==Result||mode==Thinking||mode==Choose))symptoms();
    pump();
    if((perf||mode==Bench)&&mode!=Measurements){
        fill(69,0,102,10,ink);num(72,1,fps,mint);text(92,1,"FPS");num(120,1,ms,mint);text(145,1,"MS");
    }
}
#ifndef __XTENSA__
#include "host.inc"
#endif
