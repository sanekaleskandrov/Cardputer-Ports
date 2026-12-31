#include "game.h"
#include "rules.h"
#include "clips.h"
#include "effects.h"
#include "counter.h"
#include "interface.h"
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <cstddef>
#include <cmath>
#ifdef __XTENSA__
namespace FX {bool canMix();}
extern "C" void sound_pump();
bool storeProfile(unsigned slot,const void* record);
#endif

alignas(4) uint16_t screen[135][240];
bool exitRequested=false;
#ifdef __XTENSA__
#define DATA_DIR "/games/B3/"
#else
#define DATA_DIR "BinDeck/Games/B3/"
#endif
namespace {
using namespace br;
using u16=uint16_t;
#include "font.inc"
struct Vec {
    float x,y,z;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float s)const{return {x*s,y*s,z*s};}
    float dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
};
struct Camera {Vec eye;float pitch,yaw,focal;};
struct Assets {
    char magic[4];
    Load campaign[15];
    Camera sockets[10];
    Vec grid[16];
    u16 colors[32][256];
    u8 bits[64];
    alignas(4) u8 bank[168400];
};
static_assert(offsetof(Assets,bank)==16944);
Assets art;
bool loaded=false, paused=false, muted=false, highContrast=false, fast=false,music=true;
const char* error=nullptr;
constexpr u16 paper=0xff34, amber=0xfd26, red=0xf9e6, blue=0x65bf, mint=0x8751, dark=0x1061;
u16 flip(u16 c){ return (c>>8)|(c<<8); }
void rect(int x,int y,int w,int h,u16 c){
    for(int j=max(0,y);j<min(135,y+h);j++)
        for(int i=max(0,x);i<min(240,x+w);i++) screen[j][i]=flip(c);
}
void text(int x,int y,const char* s,u16 c=paper,int scale=1){
    for(;*s;s++,x+=6*scale){
        const char* p=strchr(alphabet,*s);
        if(!p) continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
            if(letters[p-alphabet][i]&(1<<j)) rect(x+i*scale,y+j*scale,scale,scale,c);
    }
}
void center(int y,const char* s,u16 c=paper,int z=1){
    text(120-int(strlen(s))*3*z,y,s,c,z);
}
void num(int x,int y,int n,u16 c=paper){
    char d[12]={};
    int i=11;
    do {d[--i]=char('0'+n%10); n/=10;}while(n);
    text(x,y,d+i,c);
}
enum State { Title, Sign, Deal, Human, Think, Bag, Steal, ShowItem, Raise, Result,
             RoundWon, Lose, Case, DoubleOffer, Payout, Pass, LocalWin, Settings, Help, Records, Continue,
             Bath, Walk, Lobby, Door, Loading, OpenLid, Drive, Supply, Withdraw, Defib, Release, OfferPress,
             CheckPills, CRT, Revival, BloodForm, Signed, Unhook, Heaven, Flight, Aim, Counter,
             Intro, Video, Language, Controller, Bindings, Credits, Multiplayer, ExitGame };
State state=Title, resumeState=Title,prior=Title;
Match game;
char name[9]={};
// Four columns; Backspace spans two cells and Enter is L-shaped.
constexpr char keypad[]="AB<<" "CDE>" "FG>>" "HIJK" "LMNO" "PQRS" "TUVW" "XYZ ";
int machineKey=0;
float keyTime=-1;
int punched=0;
float printTime(){return .42f+.17f*strlen(name);}
int cursor=0,modeIndex=0,localPlayers=2,actor=0,target=1,slot=0,other=1;
int caseBits=0, soundAt=0,soundEnd=0;
int cueAt=0,cueEnd=0;
unsigned newItems=0;
int supplySlot=0;
int stolenSlot=-1;
bool needDefib=false,returning=false;
enum CounterEvent { StartRound, Damage, Healing };
CounterEvent counterEvent=StartRound;
int oldCharge=0;
bool liveShot=false,cutShot=false;
Item shown=Empty;
unsigned previous=0;
float clockTime=0,timer=0,frameDt=.03f;
float age=0, latchAge[2]={},pauseAge=0;
bool isDealer(){return actor!=0 && game.mode!=Local;}
float curve(const motion::Curve& c,float time,bool loop=false){
    float index=max(0.f,time/c.length);
    if(loop)index-=int(index);
    return c.sample[int(min(1.f,index)*16+.5f)]/255.f;
}
u16 glow(float amount){return u16(0x71a1+int(amount*15)*0x0841);}
motion::Clip shotClip(bool returning){
    using namespace motion;
    if(isDealer()){
        if(target==actor)return returning?dealerSelfReturn:dealerSelf;
        return returning?dealerOtherReturn:dealerOther;
    }
    if(target==actor)return returning?playerSelfReturn:playerSelf;
    return returning?playerOtherReturn:playerOther;
}
motion::Clip itemClip(){
    if(shown<1||shown>Invert)return {0,0,1.65f};
    return (isDealer()?motion::aiItems:motion::useItems)[shown-1];
}
bool inspect=false,inspectHealth=false,cutBarrel=false,zoomItem=false;
constexpr u8 defaults[]={16,31,30,32,41,15,18,17,19};
constexpr unsigned actions[]={Gas,Brake,Left,Right,Start,PrevWeapon,Reset,Action,TimeKey};
constexpr char keymap[]=".............." ".QWERTYUIOP..." "..ASDFGHJKL..." "..ZXCVBNM.....";
struct Preferences {
    u8 lang=13,volume=10,grey=0,hud=0,window=0;
    u8 keys[sizeof defaults]={16,31,30,32,41,15,18,17,19};
};
Preferences prefs;
bool rebinding=false;
int focus=0;
bool front(){return state==Title || state==Settings || state>=Intro || state==Records ||
                    (state==Help && resumeState==Title) || state==Continue;}
struct Profile {
    char magic[12];
    u8 slot,options,checkpoint,pad;
    unsigned serial,achievements;
    int best;
    Stats story;
    char signature[8];
    int scores[5];
    unsigned checksum;
    u8 reserved[424];
};
static_assert(sizeof(Profile)==512);
Profile profile{};
bool profileReady=false;
unsigned turnItems=0;
int usedItems=0;
const char* badge[]={"STORY WIN","TRUE DEATH","DOUBLE MODE","TEN SETS","CASH OUT","DOUBLE WIN",
    "MILLION","COIN FLIP","MIXED VICES","LOST MILLION","GOD","NINE ITEMS","WHY","SIGNED","STYLE","TOP SCORE"};
unsigned crc(const Profile& r){
    auto b=reinterpret_cast<const u8*>(&r);
    unsigned h=2166136261u;
    for(unsigned i=0;i<offsetof(Profile,checksum);i++) h=(h^b[i])*16777619u;
    if(r.pad==2)for(unsigned i=0;i<sizeof prefs;i++)h=(h^r.reserved[i])*16777619u;
    return h;
}
bool valid(const Profile& r,int slotIndex){
    return !memcmp(r.magic,"BR-ADV-SAVE1",12) && r.slot==slotIndex && r.checkpoint<=3 &&
        r.serial && !r.signature[7] && r.checksum==crc(r);
}
void loadProfile(){
#ifdef __XTENSA__
    FILE* f=fopen("/games/B3/BR.SAV","rb");
    if(!f) return;
    Profile r;
    for(int i=0;i<2;i++){
        if(fread(&r,1,sizeof r,f)!=sizeof r) break;
        if(!memcmp(r.magic,"BR-ADV-SAVE1",12) && r.slot==i) profileReady=true;
        if(valid(r,i) && r.serial>profile.serial) profile=r;
    }
    fclose(f);
#endif
    muted=profile.options&1; fast=profile.options&2;
    highContrast=profile.options&4; music=!(profile.options&8);
    if(profile.pad==2){
        memcpy(&prefs,profile.reserved,sizeof prefs);
        if(prefs.lang>=ui::languages || prefs.volume>10)prefs=Preferences{};
        for(u8 k:prefs.keys)if(k>=56){prefs=Preferences{};break;}
    }
}
void save(){
    if(!profileReady) return;
    Profile next=profile;
    memcpy(next.magic,"BR-ADV-SAVE1",12);
    next.serial++;
    next.slot=next.serial&1;
    next.options=muted+2*fast+4*highContrast+8*!music;
    next.pad=2;memcpy(next.reserved,&prefs,sizeof prefs);
    next.checksum=crc(next);
#ifdef __XTENSA__
    if(!storeProfile(next.slot,&next)){profileReady=false;return;}
#endif
    profile=next;
}
void unlock(int id){profile.achievements|=1u<<(id-1);}
void checkpoint(int round){
    if(game.mode==Classic){
        profile.checkpoint=round;
        profile.story=game.stats;
        memcpy(profile.signature,name,8);
    }
    save();
}
const char* playerName(int i){
    static const char* seats[]={"P1","P2","P3","P4"};
    return game.mode==Local?seats[i]:i?"DEALER":*name?name:"YOU";
}
void audioStart(int id){
    soundAt=offsets[id]; soundEnd=offsets[id+1];
}
void cue(int id){
    cueAt=offsets[id];cueEnd=offsets[id+1];
}
void machineType(char c){
    age=max(age,motion::waiver.duration);
    if(keypad[machineKey]!=c)machineKey=strchr(keypad,c)-keypad;
    keyTime=clockTime;
    cue(64);
    int count=strlen(name);
    if(c=='<'){
        if(count)name[count-1]=0;
    }else if(count<6){
        name[count]=c;name[count+1]=0;
    }
}
int soundtrack(){
    if(!music) return -1;
    if(front())return 7;
    if(state==Heaven || state==Flight)return 8;
    if(state==Case || state==Payout || state==DoubleOffer || state==OpenLid || state==Drive || state==OfferPress) return 4;
    if(state==Bath || state==CheckPills || state==CRT || state==Revival)return 9;
    if((state>=Walk && state<=Door) || state==BloodForm || state==Signed)return 0;
    if(state==Lose) return 5;
    if(state==Help && resumeState==Human) return game.stage+1;
    if(state==Sign)return 0;
    return game.mode==Local?6:1+game.stage;
}
// sound_queue copies to its own DMA buffer before scene() clears depth.
struct AudioMix { int16_t block[2048]; int8_t pcm[1024],effect[1024],cue[1024]; };
namespace world {
static union {
    u16 depth[135][240];
    AudioMix mix;
};
}
void audio(){
    auto& block=world::mix.block;
    auto& pcm=world::mix.pcm;
    auto& effect=world::mix.effect;
    static FILE* fx;
    static FILE* track;
    static int current=-1;
    if(muted){soundAt=soundEnd;cueAt=cueEnd;return;}
#ifdef __XTENSA__
    if(!FX::canMix()) return;
#endif
    int id=soundtrack();
    if(id!=current){
        if(track) fclose(track);
        current=id;
        char path[]=DATA_DIR "M0.PCM";
        path[sizeof(path)-6]=char('0'+id);
        track=id<0?nullptr:fopen(path,"rb");
    }
    if(track && fread(pcm,1,sizeof pcm,track)!=sizeof pcm){
        if(fseek(track,0,SEEK_SET) || fread(pcm,1,sizeof pcm,track)!=sizeof pcm){
            fclose(track);track=nullptr;
        }
    }
    auto readSound=[](int& at,int end,int8_t* dst){
        int n=min(1024,end-at);
        if(!n)return 0;
        if(!fx)fx=fopen(DATA_DIR "FX.PCM","rb");
        if(!fx || fseek(fx,at,SEEK_SET) || fread(dst,1,n,fx)!=unsigned(n)){
            at=end;return 0;
        }
        return n;
    };
    int n=readSound(soundAt,soundEnd,effect);
    int extra=readSound(cueAt,cueEnd,world::mix.cue);
    if(!track && !n && !extra)return;
    for(int i=0;i<1024;i++){
        int value=track?pcm[i]*(paused?10:43):0;
        if(i<n) value+=effect[i]*120;
        if(i<extra)value+=world::mix.cue[i]*105;
        block[2*i]=block[2*i+1]=std::clamp(value*int(prefs.volume)/10,-32768,32767);
    }
    if(effectSamples(block,1024)){soundAt+=n;cueAt+=extra;}
}
void enter(State next,float duration=0){
    prior=state;state=next;timer=duration;age=0;
    switch(next){
    case Title:focus=0;rebinding=false;break;
    case Heaven:case Flight:focus=0;break;
    case CRT:focus=0;break;
    case Sign:machineKey=punched=0;keyTime=-1;audioStart(63);break;
    case Bag:zoomItem=false;cue(67);break;
    case Aim:cue(70);break;
    case Case:audioStart(73);break;
    case DoubleOffer:audioStart(74);break;
    case OfferPress:audioStart(75);break;
    case CheckPills:focus=0;audioStart(51);break;
    case Lose:audioStart(55);break;
    case Drive:audioStart(56);break;
    case Walk:audioStart(3);break;
    case Door:audioStart(4);break;
    case Deal:audioStart(7);break;
    case Loading:audioStart(8);break;
    case Supply:audioStart(9);break;
    case Withdraw:audioStart(10);break;
    case OpenLid:audioStart(13);break;
    case Release:audioStart(isDealer()?15:14);break;
    case Defib:audioStart(61);break;
    case Revival:audioStart(17);break;
    case ShowItem:if(shown<=Invert)audioStart(18+int(shown)+(isDealer()?9:0));break;
    default:break;
    }
}
void openTray(){
    if(needDefib){needDefib=false;enter(Defib,motion::defib.duration+3);}
    else enter(Deal);
}
void supplyOrDeal(){
    if(newItems && game.mode!=Local){supplySlot=__builtin_ctz(newItems);enter(Supply);}
    else openTray();
}
void deal(bool fresh){
    newItems=0;
    for(int i=0;i<8;i++)if(fresh || !game.p[0].bag[i])newItems|=1u<<i;
    game.reload(art.campaign,fresh);
    for(int i=0;i<8;i++)if(!game.p[0].bag[i])newItems&=~(1u<<i);
    needDefib=fresh && game.mode==Classic && game.stage==2;
    actor=game.turn;
    if(game.mode==Local)other=target=game.next(actor);
    if(fresh && game.mode!=Local) checkpoint(game.stage+1);
    if(fresh && game.mode!=Local){
        counterEvent=StartRound;
        enter(Counter,game.mode==Classic?5.55f:2.1f);
    }else supplyOrDeal();
}
void ready(){
    inspect=inspectHealth=false;
    turnItems=0;usedItems=0;
    actor=game.turn;
    other=target=game.next(actor);
    if(game.mode==Local) enter(Pass);
    else if(actor==1) enter(Think,.85f);
    else enter(Human);
}
void begin(){
    stolenSlot=-1;
    returning=inspect=inspectHealth=false;
    unsigned seed=game.seed;
    game=Match{};
    game.seed=seed;
    game.mode=Mode(modeIndex);
    game.players=game.mode==Local?localPlayers:2;
    game.stats.doors=1;
    if(game.mode==Local) deal(true);
    else if(game.mode==Classic && profile.checkpoint){cursor=0;enter(Continue);}
    else {memset(name,0,sizeof name);enter(Bath);}
}
void afterAction(bool item){
    if(game.survivors()==1){
        if(game.mode==Local){ enter(LocalWin);return; }
        if(!game.p[0].hp){
            if(game.money>1000000) unlock(10);
            if(game.p[0].cut) unlock(2);
            game.money=0;
            checkpoint(game.p[0].cut?0:game.stage+1);
            enter(game.mode==Classic && game.p[0].cut?Heaven:Lose);return;
        }
        if(game.stage<2){ enter(RoundWon); return; }
        game.score(); caseBits=0;
        if(game.mode==Double){if(game.stats.wins>=10) unlock(4);cursor=0;enter(DoubleOffer);}
        else enter(Case);
    }else if(!game.count) deal(false);
    else if(item && game.p[actor].hp) enter(game.mode!=Local && actor==1?Think:Human,.55f);
    else {
        if(!game.p[game.turn].hp) game.pass();
        ready();
    }
}
void finishShot(){
    if(cutShot && target==0)enter(Unhook,motion::removePads.duration);
    else if(game.skipped && game.mode!=Local)enter(Release,isDealer()?1.5f:1.1f);
    else afterAction(false);
}
void useItem(int owner,int idx){
    Item item=game.p[owner].bag[idx];
    oldCharge=game.p[actor].hp;
    if(!game.use(owner,idx,other)) return;
    if(!actor && game.mode!=Local){
        turnItems|=1u<<item;
        if(++usedItems>=9) unlock(12);
        constexpr unsigned mix=(1u<<Beer)|(1u<<Pills)|(1u<<Smoke);
        if((turnItems&mix)==mix) unlock(9);
    }
    audioStart(2);
    shown=item;
    enter(ShowItem,itemClip().duration+.55f);
}
void shoot(int who){
    bool held=state==Aim;
    cutBarrel=game.saw;
    target=who;
    enter(Raise,shotClip(false).duration);
    if(held){age=.6f;timer-=age;}
}
void dealer(){
    auto action=game.decide();
    if(action.slot<0) shoot(action.target);
    else {
        if(!action.owner){
            stolenSlot=action.slot;
            useItem(1,game.p[1].find(Adrenaline));
        }else useItem(action.owner,action.slot);
    }
}
void payout(){
    unlock(game.mode==Classic?1:game.stats.wins>1?6:5);
    if(game.money>1000000) unlock(7);
    if(game.money>profile.best){profile.best=game.money;unlock(16);}
    int value=game.money;
    for(int& rank:profile.scores) if(value>rank) std::swap(value,rank);
    checkpoint(0);
    enter(Drive,5);
}
void frontUpdate(unsigned tap,float dt);
void update(unsigned tap,float dt){
    int dir=(tap&(Right|Brake)?1:0)-(tap&(Left|Gas)?1:0);
    bool ok=tap&(Hand|Start);
    bool back=tap&(Pause|PrevWeapon);
    if(tap&Reset){paused=false;save();enter(Title);return;}
    if(front() && state!=Continue && state!=Records && state!=Help){
        age+=dt;clockTime+=dt;frontUpdate(tap,dt);return;
    }
    if(paused){
        pauseAge+=dt;
        if(ok||back) paused=false;
        if(dir) muted=!muted;
        return;
    }
    if(back && state==Aim){enter(Human);return;}
    if(back && (state==CheckPills || state==CRT)){if(state==CRT)audioStart(50);enter(Bath);return;}
    if(back && state!=Title && state!=Settings && state!=Help && state!=Bag && state!=Sign &&
       state!=Records && state!=Continue){
        paused=true;pauseAge=0; return;
    }
    clockTime+=dt;
    if((state>=Deal && state<=Result)||state==Aim)game.elapsed+=dt;
    float step=dt*((fast && state!=Steal)?2.5f:1.f);
    timer-=step;age+=step;
    if(tap && state!=Sign && soundAt>=soundEnd)audioStart(2);
    switch(state){
    case Bath:
        if((tap&Action) && !returning)enter(CheckPills);
        else if(tap&TimeKey){enter(CRT);audioStart(47);}
        else if(ok)enter(Walk,motion::exitBath.duration);
        break;
    case CheckPills:
        if(dir){focus^=1;audioStart(46);}
        if(ok && !focus)game.mode=game.mode==Double?Classic:Double;
        if(ok){audioStart(52);enter(Bath);}
        break;
    case Heaven:
        if(ok && age<10.8f)age=10.8f;
        else if(ok)enter(Flight);
        break;
    case Flight:
        if(age<15.6f){if(ok)age=18.7f;break;}
        if(dir)focus^=1;
        if(ok){
            audioStart(45);
            if(focus)enter(Title);
            else {modeIndex=Classic;begin();}
        }
        break;
    case CRT:
        if(age>=2.6f && age-step<2.6f)audioStart(48);
        if(dir){focus^=1;age=max(age,5.f);audioStart(49);}
        if(ok && age<5)age=5;
        else if(ok || (tap&TimeKey)){audioStart(50);enter(Bath);}
        break;
    case Revival:if(ok || timer<=0){returning=true;enter(Bath);}break;
    case BloodForm:if(ok || timer<=0)enter(Sign);break;
    case Walk: if(ok||timer<=0)enter(Lobby);break;
    case Lobby: if(ok)enter(Door,motion::enterClub.duration);break;
    case Door:
        if(age>=4.2f && age-step<4.2f)cue(80);
        if(ok||timer<=0){
            if(returning){returning=false;deal(true);}
            else enter(Sign);
        }
        break;
    case Sign:{
        if(back){enter(Title);break;}
        if(tap&(Left|Right|Gas|Brake)){
            int dx=(tap&Left)?-1:(tap&Right)?1:0;
            int dy=dx?0:(tap&Gas)?-1:1;
            int k=machineKey;
            do k=((k+dy*4+32)&28)|((k+dx+4)&3);
            while(keypad[k]==' ' || keypad[k]==keypad[machineKey]);
            machineKey=k;keyTime=-1;
            age=max(age,motion::waiver.duration);
        }
        if(tap&Hand && keypad[machineKey]!='>'){
            machineType(keypad[machineKey]);break;
        }
        if(ok){
            machineKey=7;keyTime=clockTime;cue(64);
            if(!strcmp(name,"GOD") || !strcmp(name,"DEALER")){
                audioStart(!strcmp(name,"GOD")?76:77);
                if(!strcmp(name,"GOD"))unlock(11);
                memset(name,0,sizeof name);enter(BloodForm,1.65f);
            }else if(*name){
                unlock(14);if(game.mode==Double)unlock(3);
                enter(Signed,printTime()+motion::putAway.duration);
            }else age=max(age,motion::waiver.duration);
        }
        break;
    }
    case Signed:
        while(age>=.25f+punched*.17f && name[punched]){++punched;audioStart(65);}
        if(age>=printTime() && age-step<printTime())audioStart(66);
        if(ok || timer<=0)deal(true);
        break;
    case Counter:{
        auto crossed=[&](float at){return age>=at && age-step<at;};
        if(counterEvent==StartRound){
            float boot=game.mode==Classic?3.9f:.55f;
            if(game.mode==Classic && crossed(.8f))audioStart(57);
            if(game.mode==Classic && crossed(1.6f))cue(79);
            if(game.mode==Classic && crossed(3.6f))audioStart(58);
            if(crossed(boot))audioStart(53);
            if(crossed(boot+.85f))cue(78);
            if(ok || timer<=0)supplyOrDeal();
        }else{
            if(crossed(.8f))audioStart(counterEvent==Damage && cutShot?60:game.p[counterEvent==Damage?target:actor].hp>oldCharge?2:59);
            if(ok || timer<=0){
                if(counterEvent==Damage)finishShot();
                else afterAction(true);
            }
        }
        break;
    }
    case Unhook:if(ok || timer<=0)afterAction(false);break;
    case Continue:
        if(back) enter(Title);
        else if(dir) cursor^=1;
        else if(ok){
            memset(name,0,sizeof name);
            if(cursor) enter(Bath);
            else {
                game.stage=profile.checkpoint-1;
                game.stats=profile.story;
                memcpy(name,profile.signature,8);
                deal(true);
            }
        }
        break;
    case Records:
        if(back || ok) enter(Title);
        else if(dir) cursor=(cursor+17+dir)%17;
        break;
    case Help: if(ok||back) enter(resumeState); break;
    case Supply:
        if(ok){
            newItems&=~(1u<<supplySlot);
            if(newItems){supplySlot=__builtin_ctz(newItems);audioStart(2);}
            else enter(Withdraw,motion::closeBoxes.duration);
        }
        break;
    case Withdraw:if(ok || timer<=0)openTray();break;
    case Defib:
        if(age>=3 && age-step<3)audioStart(54);
        if(age>=4.22f && age<4.8f && int((age-4.1f)*9)!=int((age-step-4.1f)*9))audioStart(62);
        if(age>=6 && age-step<6)audioStart(16);
        if(age>=7.7f && age-step<7.7f)cue(72);
        if(ok || timer<=0)enter(Deal);
        break;
    case Deal: if(ok)enter(Loading,.4f+motion::loads[game.count-1].duration); break;
    case Loading:{
        float insert=age-.85f;
        if(insert>=0 && insert<.21f*game.count && (insert<step || int(insert/.21f)!=int((insert-step)/.21f)))audioStart(6);
        if(timer<=1.19f && timer+step>1.19f)audioStart(5);
        if(ok || timer<=0)ready();
        break;
    }
    case Pass: if(ok) enter(Human); break;
    case Aim:case Human:
        if(state==Human && (tap&Gas)){inspect=!inspect;inspectHealth=false;}
        if(state==Human && (tap&Brake)){inspectHealth=!inspectHealth;inspect=false;}
        if(tap&(Left|Right) || (state==Aim && (tap&(Gas|Brake)))){
            dir=(tap&(Right|Brake))?1:-1;
            if(state!=Aim)age=0;
            inspect=inspectHealth=false;
            do target=(target+game.players+dir)%game.players; while(!game.p[target].hp);
            if(target!=actor) other=target;
        }
        if(state==Aim){if(ok)shoot(target);break;}
        if(tap&(Action|Use|Map)){
            slot=max(0,game.p[actor].find(Saw));
            enter(Bag);
        }else if(tap&TimeKey){resumeState=Human;enter(Help);}
        else if(ok){inspect=inspectHealth=false;enter(Aim);}
        break;
    case Think: if(timer<=0) dealer(); break;
    case Bag: case Steal:
        if(state==Steal && timer<=0){enter(Human);break;}
        if(state==Bag && (back || (tap&(Action|Map)))){ enter(Human); break; }
        if(state==Bag && (tap&TimeKey)){zoomItem=!zoomItem;cue(zoomItem?68:69);}
        if(dir){slot=(slot+8+dir)%8;cue(67);}
        if(ok) useItem(state==Steal?other:actor,slot);
        break;
    case ShowItem:
        if(timer<=0 || ok){
            if(shown==Adrenaline && isDealer() && stolenSlot>=0){
                int idx=stolenSlot;stolenSlot=-1;useItem(0,idx);
            }else if(shown==Adrenaline){slot=0;enter(Steal,7);}
            else if((shown==Smoke || shown==Pills) && game.effect && game.mode!=Local){
                counterEvent=Healing;enter(Counter,1.58f);
            }else afterAction(true);
        }
        break;
    case Raise:
        if(timer<=0){
            bool before=game.p[target].cut;
            if(!actor && !target && game.mode!=Local){
                if(game.shells&1){
                    if(turnItems&(1u<<Glass)) unlock(13);
                    if(game.saw) unlock(15);
                }else if(game.live*2==game.count && !(turnItems&((1u<<Glass)|(1u<<Phone)))) unlock(8);
            }
            oldCharge=game.p[target].hp;
            liveShot=game.shoot(target);
            cutShot=!before && game.p[target].cut;
            audioStart(liveShot?0:1);
            enter(Result,shotClip(true).duration+.15f);
        }
        break;
    case Result:{
        float rack=target==actor && !isDealer()?1.5f:1.f;
        if(age>=rack && age-step<rack)audioStart(5);
        if(age>=rack+.44f && age-step<rack+.44f)cue(81+game.count%3);
        if(cutShot && age>=rack+.82f && age-step<rack+.82f)cue(71);
        if(timer<=0){
            if(liveShot && game.mode!=Local){counterEvent=Damage;enter(Counter,cutShot?2.05f:1.58f);}
            else finishShot();
        }
        break;
    }
    case Release:if(ok || timer<=0)afterAction(false);break;
    case RoundWon: if(ok){ ++game.stage;deal(true); } break;
    case Lose:
        if(ok){
            if(game.mode==Classic && !game.p[0].cut){game.stats.doors++;enter(Revival,10.55f);}
            else enter(Title);
        }
        break;
    case DoubleOffer:
        if(dir) cursor^=1;
        if(ok)enter(OfferPress,1.35f);
        break;
    case OfferPress:
        if(ok || timer<=0){
            if(cursor){game.stage=0;deal(true);}
            else {caseBits=0;enter(Case);}
        }
        break;
    case Case:
        if((tap&Left) && !(caseBits&1)){caseBits|=1;latchAge[0]=age;audioStart(11);}
        if((tap&Right) && !(caseBits&2)){caseBits|=2;latchAge[1]=age;audioStart(12);}
        if(ok && caseBits==3) enter(OpenLid,1.65f);
        break;
    case OpenLid: if(timer<=0 || ok)payout();break;
    case Drive: if(timer<=0 || ok)enter(Payout);break;
    case Payout: case LocalWin: if(ok) enter(Title); break;
    default:break;
    }
}
#include "world.inc"
#include "front.inc"
void bars(){
    for(int i=0;i<game.players;i++){
        int x=(i%2)?182:2,y=i>=2?23:2;
        rect(x,y,56,17,0x0821);
        text(x+3,y+2,playerName(i),i==actor?amber:paper);
        auto& pl=game.p[i];
        for(int k=0;k<game.limit;k++) rect(x+3+8*k,y+11,6,4,k<pl.hp?(pl.cut?red:mint):0x3903);
        if(pl.skip) text(x+47,y+8,"X",red);
        if(pl.cut) text(x+15,y+9,"CUT",red);
    }
    if(game.saw) text(6,54,"X2",amber);
    if(game.mode!=Local){
        text(5,21,"ROUND",paper);num(42,21,game.stage+1,amber);
        text(185,21,"LEFT");num(220,21,game.count,amber);
    }
}
#include "overlay.inc"
void render(){
    world::scene();
    if(error)return;
    if(front() && state!=Help && state!=Records){frontDraw();return;}
    skyLight();
    overlay();
}
void init(){
    loaded=true;
#ifdef __XTENSA__
    world::anim=fopen("/games/B3/MOTION.BIN","rb");
    world::actors=fopen("/games/B3/ACTORS.BIN","rb");
    unsigned cycles;
    asm volatile("rsr.ccount %0":"=a"(cycles));
    game.seed=cycles|1;
#else
    world::anim=fopen("BinDeck/Games/B3/MOTION.BIN","rb");
    world::actors=fopen("BinDeck/Games/B3/ACTORS.BIN","rb");
#endif
    if(!world::bank(2))return;
    if(!world::actors || fseek(world::actors,0,SEEK_END) || ftell(world::actors)!=452*1536)error="BAD ACTORS.BIN";
    unsigned info[2];
    if(!world::anim || fread(info,1,8,world::anim)!=8 || memcmp(info,"BRC1",4) ||
       info[1]!=(motion::skyFly.first+motion::skyFly.count)*512 ||
       fseek(world::anim,0,SEEK_END) || ftell(world::anim)!=long(info[1]))error="BAD MOTION.BIN";
    loadProfile();
    enter(Intro);
    for(int i=0;i<15;i++){
        auto a=art.campaign[i];
        if(!a.live || !a.blank || a.live+a.blank>8 || a.items>8 || a.hp>6 || (i%5==0&&!a.hp)) error="INVALID ROUNDS";
    }
}
}
unsigned boundKeys(uint64_t keys){
    if(state==Sign && !paused)return keys&(1ULL<<41)?Start:0;
    unsigned mask=0;
    for(unsigned i=0;i<sizeof defaults;i++)if(keys&(1ULL<<prefs.keys[i]))mask|=actions[i];
    return mask;
}
bool typeKey(int idx){
    if(rebinding){
        if(idx==0 || idx==13){rebinding=false;return true;}
        if(idx<0 || idx>=56 || (idx!=41 && keymap[idx]=='.'))return true;
        for(auto& k:prefs.keys)if(k==idx)k=prefs.keys[focus];
        prefs.keys[focus]=idx;rebinding=false;audioStart(38);return true;
    }
    if(state!=Sign || paused) return false;
    if(idx==13){machineType('<');return true;}
    if(idx<0 || idx>=56 || keymap[idx]=='.') return false;
    machineType(keymap[idx]);
    return true;
}
void bootError(const char* why){rect(0,0,240,135,dark);center(51,why,red);center(73,"CHECK GAMES/B3");}
void loading(int){rect(0,0,240,135,dark);center(55,"BUCKSHOT ROULETTE",amber,2);center(83,"LOADING");}
const char* gameStatus(){return error?error:"BR FRAME";}
void tick(unsigned keys,float dt){
    if(!loaded) init();
    if(error){bootError(error);return;}
    frameDt=std::clamp(dt,.001f,.14f);
    update(keys&~previous,frameDt);
    previous=keys;audio();render();postProcess();
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
