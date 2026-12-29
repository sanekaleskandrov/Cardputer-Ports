#include "game.h"
#include "rules.h"
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <cstddef>
#ifdef __XTENSA__
namespace FX {bool canMix();}
bool storeProfile(unsigned slot,const void* record);
#endif

alignas(4) uint16_t screen[135][240];
namespace {
using namespace br;
using u16=uint16_t;
#include "font.inc"
struct Assets {
    char magic[4];
    Load campaign[15];
    u16 room[135][240],face[6][70][72],gun[5][42][148],shell[19][9];
    int8_t pcm[26400];
};
static_assert(sizeof(Assets)==214246);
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
void panel(int x,int y,int w,int h){
    rect(x,y,w,h,0x5983); rect(x+1,y+1,w-2,h-2,dark);
}
template<int H,int W>
void sprite(const u16 (&src)[H][W],int x,int y,int cut=0,bool recolor=false){
    for(int j=max(0,-y);j<min(H,135-y);j++)for(int i=max(cut,-x);i<min(W,240-x);i++){
        u16 c=src[j][i];
        if(!c) continue;
        if(recolor){
            u16 v=flip(c);
            if((v&31)>(v>>11)) c=flip((v<<11)|((v&2016)>>1&2016)|(v>>11));
        }
        screen[y+j][x+i]=c;
    }
}
enum State { Title, Sign, Deal, Human, Think, Bag, Steal, ShowItem, Raise, Result,
             RoundWon, Lose, Case, DoubleOffer, Payout, Pass, LocalWin, Settings, Help, Records, Continue };
State state=Title, resumeState=Title;
Match game;
char name[9]={};
int cursor=0,modeIndex=0,localPlayers=2,actor=0,target=1,slot=0,other=1;
int caseBits=0, soundAt=0,soundEnd=0;
bool liveShot=false, stolen=false, cutShot=false;
Item shown=Empty;
unsigned previous=0;
float clockTime=0,timer=0;
const char* itemName[]={"EMPTY","HANDSAW","MAGNIFIER","BEER","CIGARETTES","HANDCUFFS",
                       "MEDICINE","PHONE","ADRENALINE","INVERTER","REMOTE"};
const char* hint[]={"","NEXT SHOT DOES DOUBLE DAMAGE","CHECK CURRENT SHELL","EJECT CURRENT SHELL",
                    "RESTORE ONE CHARGE","SKIP TARGETS NEXT TURN","GAIN TWO OR LOSE ONE",
                    "LEARN A FUTURE SHELL","STEAL AND USE AN ITEM","FLIP CURRENT SHELL","REVERSE TURN ORDER"};
const char* menu[]={"STORY","DOUBLE OR NOTHING","PASS AND PLAY","OPTIONS","HOW TO PLAY","RECORDS"};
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
    return h;
}
bool valid(const Profile& r,int slotIndex){
    return !memcmp(r.magic,"BR-ADV-SAVE1",12) && r.slot==slotIndex && r.checkpoint<=3 &&
        r.serial && !r.signature[7] && r.checksum==crc(r);
}
void loadProfile(){
#ifdef __XTENSA__
    FILE* f=fopen("/games/BR/BR.SAV","rb");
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
}
void save(){
    if(!profileReady) return;
    Profile next=profile;
    memcpy(next.magic,"BR-ADV-SAVE1",12);
    next.serial++;
    next.slot=next.serial&1;
    next.options=muted+2*fast+4*highContrast+8*!music;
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
    const int offsets[]={0,22000,24400,26400};
    soundAt=offsets[id]; soundEnd=offsets[id+1];
}
int soundtrack(){
    if(!music) return -1;
    if(state==Case || state==Payout || state==DoubleOffer) return 4;
    if(state==Lose) return 5;
    if(state==Help && resumeState==Human) return game.stage+1;
    if(state==Title || state==Settings || state==Sign || state==Help || state==Records || state==Continue) return 0;
    return game.mode==Local?6:1+game.stage;
}
void audio(){
#ifdef __XTENSA__
    static int16_t block[2048];
    static int8_t pcm[1024];
    static FILE* track;
    static int current=-1;
    if(muted){soundAt=soundEnd;return;}
    if(!FX::canMix()) return;
    int id=soundtrack();
    if(id!=current){
        if(track) fclose(track);
        current=id;
        char path[]="/games/BR/M0.PCM";
        path[11]=char('0'+id);
        track=id<0?nullptr:fopen(path,"rb");
    }
    if(track && fread(pcm,1,sizeof pcm,track)!=sizeof pcm){
        if(fseek(track,0,SEEK_SET) || fread(pcm,1,sizeof pcm,track)!=sizeof pcm){
            fclose(track);track=nullptr;
        }
    }
    int n=min(1024,soundEnd-soundAt);
    if(!track && !n) return;
    for(int i=0;i<1024;i++){
        int value=track?pcm[i]*(paused?10:43):0;
        if(i<n) value+=art.pcm[soundAt+i]*120;
        block[2*i]=block[2*i+1]=value;
    }
    if(effectSamples(block,1024)) soundAt+=n;
#endif
}
void enter(State next,float duration=0){
    state=next;timer=duration;
}
void deal(bool fresh){
    game.reload(art.campaign,fresh);
    actor=game.turn;
    if(fresh && game.mode!=Local) checkpoint(game.stage+1);
    audioStart(2);
    enter(Deal);
}
void ready(){
    turnItems=0;usedItems=0;
    actor=game.turn;
    other=target=game.next(actor);
    if(game.mode==Local) enter(Pass);
    else if(actor==1) enter(Think,.85f);
    else enter(Human);
}
void begin(){
    unsigned seed=game.seed;
    game=Match{};
    game.seed=seed;
    game.mode=Mode(modeIndex);
    game.players=game.mode==Local?localPlayers:2;
    game.stats.doors=1;
    if(game.mode==Local) deal(true);
    else if(game.mode==Classic && profile.checkpoint){cursor=0;enter(Continue);}
    else {memset(name,0,sizeof name);enter(Sign);}
}
void afterAction(bool item){
    if(game.survivors()==1){
        if(game.mode==Local){ enter(LocalWin);return; }
        if(!game.p[0].hp){
            if(game.money>1000000) unlock(10);
            if(game.p[0].cut) unlock(2);
            game.money=0;
            checkpoint(game.p[0].cut?0:game.stage+1);
            enter(Lose);return;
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
void useItem(int owner,int idx){
    Item item=game.p[owner].bag[idx];
    if(!game.use(owner,idx,other)) return;
    if(!actor && game.mode!=Local){
        turnItems|=1u<<item;
        if(++usedItems>=9) unlock(12);
        constexpr unsigned mix=(1u<<Beer)|(1u<<Pills)|(1u<<Smoke);
        if((turnItems&mix)==mix) unlock(9);
    }
    audioStart(2);
    if(item==Adrenaline){
        slot=0;
        enter(Steal,7);
        return;
    }
    stolen=owner!=actor;
    shown=item;
    enter(ShowItem,1.65f);
}
void shoot(int who){
    target=who;
    enter(Raise,.58f);
}
void dealer(){
    auto action=game.decide();
    if(action.slot<0) shoot(action.target);
    else {
        if(!action.owner) game.use(1,game.p[1].find(Adrenaline),0);
        useItem(action.owner,action.slot);
    }
}
void payout(){
    unlock(game.mode==Classic?1:game.stats.wins>1?6:5);
    if(game.money>1000000) unlock(7);
    if(game.money>profile.best){profile.best=game.money;unlock(16);}
    int value=game.money;
    for(int& rank:profile.scores) if(value>rank) std::swap(value,rank);
    checkpoint(0);
    enter(Payout);
}
void update(unsigned tap,float dt){
    int dir=(tap&(Right|Brake)?1:0)-(tap&(Left|Gas)?1:0);
    bool ok=tap&(Hand|Start);
    bool back=tap&(Pause|PrevWeapon);
    clockTime+=dt;
    if(tap&Reset){paused=false;save();enter(Title);return;}
    if(paused){
        if(ok||back) paused=false;
        if(dir) muted=!muted;
        return;
    }
    if(back && state!=Title && state!=Settings && state!=Help && state!=Bag && state!=Sign &&
       state!=Records && state!=Continue){
        paused=true; return;
    }
    if(state>=Deal && state<=Result) game.elapsed+=dt;
    timer-=dt*((fast && state!=Steal)?2.5f:1.f);
    if(tap && soundAt>=soundEnd) audioStart(2);
    switch(state){
    case Title:
        game.random(2);
        if(tap&(Gas|Brake)) modeIndex=(modeIndex+6+dir)%6;
        if(tap&(Left|Right)){
            if(modeIndex==2) localPlayers=2+(localPlayers-2+3+dir)%3;
            else modeIndex=(modeIndex+6+dir)%6;
        }
        if(ok){
            if(modeIndex<3) begin();
            else {cursor=0;resumeState=Title;enter(modeIndex==3?Settings:modeIndex==4?Help:Records);}
        }
        break;
    case Sign:
        if(back) enter(Title);
        else if(ok){
            if(!strcmp(name,"GOD")) unlock(11);
            if(!strcmp(name,"GOD") || !strcmp(name,"DEALER")) memset(name,0,sizeof name);
            else if(*name){unlock(14);if(game.mode==Double) unlock(3);deal(true);}
        }
        break;
    case Continue:
        if(back) enter(Title);
        else if(dir) cursor^=1;
        else if(ok){
            memset(name,0,sizeof name);
            if(cursor) enter(Sign);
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
    case Settings:
        if(back){ save();enter(Title); }
        else if(tap&(Gas|Brake)) cursor=(cursor+dir+4)%4;
        else if(ok || dir){
            bool* option[]={&muted,&fast,&highContrast,&music};
            *option[cursor]=!*option[cursor];
        }
        break;
    case Help: if(ok||back) enter(resumeState); break;
    case Deal: if(ok) ready(); break;
    case Pass: if(ok) enter(Human); break;
    case Human:
        if(dir){
            do target=(target+game.players+dir)%game.players; while(!game.p[target].hp);
            if(target!=actor) other=target;
        }
        if(tap&(Action|Use|Map)){
            slot=max(0,game.p[actor].find(Saw));
            enter(Bag);
        }else if(tap&TimeKey){resumeState=Human;enter(Help);}
        else if(ok) shoot(target);
        break;
    case Think: if(timer<=0) dealer(); break;
    case Bag: case Steal:
        if(state==Steal && timer<=0){enter(Human);break;}
        if(state==Bag && (back || (tap&(Action|Map)))){ enter(Human); break; }
        if(dir) slot=(slot+8+dir)%8;
        if(ok) useItem(state==Steal?other:actor,slot);
        break;
    case ShowItem:
        if(timer<=0 || ok) afterAction(true);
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
            liveShot=game.shoot(target);
            cutShot=!before && game.p[target].cut;
            audioStart(liveShot?0:1);
            enter(Result,liveShot?1.38f:1.04f);
        }
        break;
    case Result: if(timer<=0) afterAction(false); break;
    case RoundWon: if(ok){ ++game.stage;deal(true); } break;
    case Lose:
        if(ok){
            if(game.mode==Classic && !game.p[0].cut){game.stats.doors++; deal(true);}
            else enter(Title);
        }
        break;
    case DoubleOffer:
        if(dir) cursor^=1;
        if(ok){
            if(cursor){game.stage=0;deal(true);}
            else {caseBits=0;enter(Case);}
        }
        break;
    case Case:
        if(tap&Left) caseBits|=1;
        if(tap&Right) caseBits|=2;
        if(ok && caseBits==3) payout();
        break;
    case Payout: case LocalWin: if(ok) enter(Title); break;
    }
}
void room(){
    memcpy(screen,art.room,sizeof screen);
    int cycle=int(clockTime*1.35f)%4;
    int pose=cycle==3?1:cycle;
    bool hurt=game.limit>0 && game.p[1].hp*2<=game.limit && state>=Deal && state<=Lose;
    if(state==Result && liveShot && target==1 && timer>1.08f) return;
    sprite(art.face[pose+3*hurt],84,cycle%2-1);
}
void bars(){
    for(int i=0;i<game.players;i++){
        int x=(i%2)?178:3,y=i>=2?28:3;
        panel(x,y,59,23);
        text(x+4,y+3,playerName(i),i==actor?amber:paper);
        auto& pl=game.p[i];
        for(int k=0;k<game.limit;k++) rect(x+4+8*k,y+13,6,6,k<pl.hp?(pl.cut?red:mint):0x3903);
        if(pl.skip) text(x+47,y+12,"X",red);
        if(pl.cut) text(x+15,y+12,"CUT",red);
    }
    if(game.saw) text(6,54,"X2",amber);
    if(game.mode!=Local){
        text(7,31,"ROUND",paper);num(44,31,game.stage+1,amber);
        text(184,31,"LEFT");num(219,31,game.count,amber);
    }
}
void footer(const char* line,const char* keys){
    rect(0,106,240,29,dark); rect(0,106,240,1,0x8984);
    center(111,line,amber);center(123,keys);
}
void inventory(){
    bool steal=state==Steal;
    int owner=steal?other:actor;
    panel(4,41,232,92);
    center(46,steal?"STEAL AND USE":"ITEMS",amber);
    if(steal) num(212,46,max(0,int(timer)+1),red);
    for(int i=0;i<8;i++){
        Item t=game.p[owner].bag[i];
        int x=13+i%2*116,y=59+i/2*11;
        if(i==slot) rect(x-3,y-2,99,10,0x91e4);
        text(x,y,itemName[t],t?paper:0x738e);
    }
    Item t=game.p[owner].bag[slot];
    center(106,hint[t],mint);
    center(120,(!game.legal(t,other)||(steal && t==Adrenaline))?"UNAVAILABLE":"ENTER  USE",paper);
}
void render(){
    room();
    if(state==Title){
        rect(0,66,240,69,dark);
        center(70,"BUCKSHOT ROULETTE",paper,2);
        rect(24,89,192,1,0x9a44);
        center(96,menu[modeIndex],amber);
        if(modeIndex==2){text(178,96,"X");num(186,96,localPlayers,amber);}
        center(110,modeIndex==2?"A/D PLAYERS   ENTER START":"W/S SELECT   ENTER START",mint);
        if(profile.best){text(75,123,"BEST");num(110,123,profile.best);}
        else center(123,"CARDPUTER ADV  /  RAM",0x9bcf);
    }else if(state==Sign){
        panel(9,65,222,68); center(71,"SIGN THE WAIVER",amber);
        center(86,*name?name:"______",paper,2);
        center(107,"TYPE NAME  /  DEL ERASES");
        center(120,"ENTER TO SIGN",mint);
    }else if(state==Continue){
        panel(12,65,216,66);
        text(41,76,profile.signature,mint); text(118,76,"ROUND");num(161,76,profile.checkpoint);
        text(38,96,"CONTINUE",cursor?paper:amber);text(145,96,"NEW GAME",cursor?amber:paper);
        center(115,"A/D  ENTER CONFIRM");
    }else if(state==Records){
        panel(10,6,220,123);
        if(!cursor){
            center(15,"LOCAL SCORES",amber);
            for(int i=0;i<5;i++){num(62,32+i*12,i+1);num(113,32+i*12,profile.scores[i],mint);}
            center(96,profileReady?"SD PROFILE":"RAM PROFILE");
        }else{
            text(59,24,"BADGE");num(104,24,cursor);text(126,24,"/ 16");
            center(46,badge[cursor-1],amber,2);
            center(78,profile.achievements&(1u<<(cursor-1))?"UNLOCKED":"LOCKED",mint);
        }
        center(113,"A/D BROWSE   Q BACK");
    }else if(state==Help){
        panel(4,4,232,127);center(11,"CONTROLS",amber);
        const char* lines[]={"W/S OR A/D  SELECT TARGET","ENTER / SPACE  CONFIRM","E  ITEMS     Q  BACK / PAUSE",
            "T  HELP      R  MAIN MENU","BLANK ON SELF KEEPS YOUR TURN","RED LIVE    BLUE BLANK",
            "SELECT RIVAL BEFORE STEAL OR CUFF","ENTER  RETURN"};
        for(int i=0;i<8;i++) center(28+12*i,lines[i],i==7?mint:paper);
    }else if(state==Settings){
        panel(12,21,216,110);center(28,"OPTIONS",amber);
        const char* labels[]={"MUTE","FAST PLAY","SHELL LETTERS","MUSIC"};
        bool v[]={muted,fast,highContrast,music};
        for(int i=0;i<4;i++){
            if(cursor==i) rect(24,45+i*17,192,13,0x91e4);
            text(31,48+i*17,labels[i]);text(178,48+i*17,v[i]?"ON":"OFF");
        }
        center(116,"W/S  ENTER  Q BACK",mint);
    }else if(state==Payout){
        panel(12,4,216,127); center(10,"FINAL STATEMENT",mint);
        const char* labels[]={"SHOTS","EJECTED","DOORS","CIGARETTES","BEER ML","ITEMS USED","SETS WON"};
        auto s=game.stats;
        int nums[]={s.shots,s.ejected,s.doors,s.smokes,s.beers*330,s.items,s.wins};
        for(int i=0;i<7;i++){text(33,24+11*i,labels[i]);num(158,24+11*i,nums[i]);}
        text(33,105,"CASH",amber);num(123,105,game.money,amber);center(118,"ENTER  MENU");
    }else if(state==Case || state==DoubleOffer){
        panel(21,54,198,78);center(61,state==Case?"BRIEFCASE":"DOUBLE OR NOTHING",amber);
        text(66,77,"CASH");num(104,77,game.money,mint);
        if(state==Case){
            text(40,95,caseBits&1?"OPEN":"A  LEFT",caseBits&1?mint:red);
            text(151,95,caseBits&2?"OPEN":"D  RIGHT",caseBits&2?mint:red);
            center(115,caseBits==3?"ENTER  OPEN CASE":"RELEASE BOTH LATCHES");
        }else{
            text(42,95,"CASH OUT",cursor?paper:amber);text(155,95,"DOUBLE",cursor?amber:paper);
            center(115,"A/D  ENTER CONFIRM");
        }
    }else{
        bars();
        if(state==Deal){
            panel(37,66,166,38);
            for(int i=0;i<game.count;i++){
                int x=120-8*game.count+i*16+3;
                sprite(art.shell,x,71,0,i<game.live);
                if(highContrast) text(x+2,91,i<game.live?"L":"B");
            }
            footer("LIVE           BLANK","ENTER  SHUFFLE AND LOAD");
            num(52,111,game.live,red);num(134,111,game.count-game.live,blue);
        }else if(state==LocalWin){
            center(80,playerName(game.next(0)),mint,2);footer("LAST PLAYER STANDING","ENTER  MENU");
        }else if(state==Pass){
            center(79,playerName(actor),amber,2);footer("PASS THE CARDPUTER","ENTER WHEN READY");
        }else if(state==RoundWon) footer("ROUND WON","ENTER  NEXT ROUND");
        else if(state==Lose){
            footer(game.p[0].cut?"TRUE DEATH":"OUT OF CHARGES",
                   game.mode==Classic&&!game.p[0].cut?"ENTER  RETRY ROUND":"ENTER  MENU");
        }else if(state==Bag || state==Steal) inventory();
        else if(state==ShowItem){
            panel(5,70,230,61);
            text(16,77,playerName(actor),amber);text(82,77,stolen?"STOLE":"USED");
            text(129,77,itemName[shown],mint);
            if(shown==Beer || ((shown==Phone||shown==Glass) && (actor==0||game.mode==Local))){
                if(shown==Phone && game.infoIndex<0) center(97,"NO SIGNAL");
                else {
                    if(shown==Phone){text(49,97,"SHELL");num(86,97,game.infoIndex+1);}
                    text(110,97,game.infoLive?"LIVE":"BLANK",game.infoLive?red:blue);
                }
            }else if(shown==Pills || shown==Smoke)
                center(97,game.effect<0?"-1":game.effect==0?"NO EFFECT":game.effect==1?"+1":"+2");
            else center(97,hint[shown]);
            center(116,"ENTER  CONTINUE",amber);
        }else{
            int frame=0;
            if(state==Raise || state==Result){
                frame=state==Result?3:std::clamp(int((.59f-timer)*7),0,3);
                if(frame==3 && target==actor) frame=4;
            }
            sprite(art.gun[frame],46,frame?61:65,game.saw && !frame?30:0);
            if(state==Result){
                if(liveShot && timer>1.28f) rect(0,0,240,105,target==0?red:paper);
                footer(liveShot?"LIVE":"BLANK",cutShot?"DEFIB WIRE CUT":game.skipped?"TURN SKIPPED":
                    (!liveShot&&target==actor?"EXTRA TURN":""));
            }else if(state==Raise){
                footer("AIMING AT",playerName(target));
            }else if(state==Think) footer("DEALERS TURN","...");
            else{
                footer("","A/D TARGET  ENTER FIRE  E ITEMS");
                text(58,111,"TARGET",amber);text(110,111,target==actor?"SELF":playerName(target));
            }
        }
    }
    if(paused){
        panel(26,35,188,65);center(43,"PAUSED",amber);center(58,muted?"A/D SOUND OFF":"A/D SOUND ON");
        center(72,"ENTER RESUME");center(85,"R MENU");
    }
}
void init(){
    loaded=true;
#ifdef __XTENSA__
    auto f=fopen("/games/BR/TABLE.BIN","rb");
    unsigned cycles;
    asm volatile("rsr.ccount %0":"=a"(cycles));
    game.seed=cycles|1;
#else
    auto f=fopen("BinDeck/Games/BR/TABLE.BIN","rb");
#endif
    if(!f || fread(&art,1,sizeof art,f)!=sizeof art || memcmp(art.magic,"BR01",4)) error="BAD TABLE.BIN";
    if(f) fclose(f);
    loadProfile();
    for(int i=0;i<15;i++){
        auto a=art.campaign[i];
        if(!a.live || !a.blank || a.live+a.blank>8 || a.items>8 || a.hp>6 || (i%5==0&&!a.hp)) error="INVALID ROUNDS";
    }
}
}
bool typeKey(int idx){
    if(state!=Sign || paused) return false;
    if(idx==13){ if(*name) name[strlen(name)-1]=0;return true; }
    const char* map=".............." ".QWERTYUIOP..." "..ASDFGHJKL..." "..ZXCVBNM.....";
    if(idx<0 || idx>=56 || map[idx]=='.') return false;
    if(strlen(name)<6) name[strlen(name)]=map[idx];
    return true;
}
void bootError(const char* why){rect(0,0,240,135,dark);center(51,why,red);center(73,"CHECK GAMES/BR");}
void loading(int){rect(0,0,240,135,dark);center(55,"BUCKSHOT ROULETTE",amber,2);center(83,"LOADING");}
const char* gameStatus(){return error?error:"BR FRAME";}
void tick(unsigned keys,float dt){
    if(!loaded) init();
    if(error){bootError(error);return;}
    update(keys&~previous,std::clamp(dt,.001f,.12f));
    previous=keys; audio();render();
}
#ifndef __XTENSA__
#include "tests.inc"
#endif
