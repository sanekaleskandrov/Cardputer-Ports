#include "game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cmath>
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
#include "lcd.inc"
#include "locale.inc"
#include "media.inc"
#include "stage.inc"
#include "story.inc"
using namespace Word;
using namespace Script;
constexpr u16 rose=0xfab4,bright=0xff9e,night=0x1003,wine=0x58ab,red=0xe008;
enum State {Title,Confirm,Difficulty,Challenge,Settings,General,Sound,Language,Credits,
    Paused,Status,Library,Journal,Help,Awards,Finals,Past,Souls,Drinks,Rules,Opening,Chapter,Ending,Explore,Travel,
    Soul,Exit,Deal,Pick,Cards,Reveal,Finish,Rule,Coin,Discard,TrickMovie};
State state=Opening,paused,origin,settingsBack,returnPage,confirmBack;
int menu,scroll,selection,oldMenu,confirmKey,notice;
float age,timeNow,messageTime;
bool fault,saveError;
bool inCredits;
int remark;
float remarkAt;
u32 seed=1234567;
int randomN(int n){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed%unsigned(max(n,1));}
void enter(State s,int i=0){state=s;age=0;menu=i;scroll=0;}
struct Options {u8 lang,mute,master,music,fx,voice,speed,quality,sensitivity,invert;};
constexpr Options defaults={0,0,5,3,4,5,3,2,2,0};
struct Profile {
    u32 serial,magic,coins,xp,wins,losses,found[2],awards[2],endings,memos;
    Options opt;
    u8 active,hard,level,zone,round,keys,lives,room,drink,paintings,spent,nightSeen;
    u8 atmosphere,rank[10],freeChanges,handBonus,maxBonus,nextMax,nextCards,nextReq;
    u16 openDrinks,boost;
    u8 spirits[3],places[3],rabbit,overkill,bonus,coinMult,retry,advanced;
    u32 runEndings;
    u8 nextFree,trip,morning,nightCount,fragment,everKeys;
} p;
static_assert(sizeof(Profile)<492);
Options before;
bool challenge(){return p.zone==4;}
bool has(const u32* bits,int i){return bits[i/32]&(1u<<(i%32));}
void mark(u32* bits,int i){bits[i/32]|=1u<<(i%32);}
void trophy(int n){if(n>0&&n<=35)mark(p.awards,n-1);}
u32 checksum(const u8* b){u32 s=17;for(int i=0;i<492;i++)s=s*31+b[i];return s;}
void restore(const u8* b){
    for(int i=0;i<2;i++,b+=512){
        Profile q;u32 sum;memcpy(&q,b,sizeof q);memcpy(&sum,b+492,4);
        if(q.magic==0x32534750&&q.serial>p.serial&&checksum(b)==sum&&q.zone<5&&q.level<20&&q.round<100&&
           q.room<=3&&q.hard<=1&&q.opt.quality<=2&&q.opt.speed<=3&&q.opt.lang<=1)p=q;
    }
}
#ifndef __XTENSA__
u8 fakeSave[1024];
#endif
void persist(){
    p.serial++;p.magic=0x32534750;p.opt.lang=english;p.opt.mute=quiet;
    alignas(4) u8 b[496]={};memcpy(b,&p,sizeof p);u32 sum=checksum(b);memcpy(b+492,&sum,4);
#ifdef __XTENSA__
    saveError=!storeSector(p.serial&1,b);
#else
    memcpy(fakeSave+512*(p.serial&1),b,496);
#endif
}
struct Asset {u32 start;u16 w,h,frames,fps;} art[Img::Count],stage[Stage::Count];
FILE *words,*scripts,*baseArt;
// Keep all original offsets, including reads crossing an 8 MiB boundary.
constexpr unsigned partBytes=8*1024*1024;
template<unsigned N> struct Bank {
    FILE* part[N];
    bool open(char prefix){
        char path[]=BASE "G00.BIN";
        for(unsigned j=0;j<N;j++){
            char* name=path+sizeof(BASE)-1;
            name[0]=prefix;name[1]='0'+j/10;name[2]='0'+j%10;
            if(!(part[j]=fopen(path,"rb")))return false;
        }
        return true;
    }
};
Bank<32> gallery;
Bank<7> mixBank;
template<unsigned N> bool readAt(const Bank<N>& b,unsigned offset,void* out,unsigned n){
    auto p=static_cast<u8*>(out);
    while(n){
        unsigned i=offset/partBytes,local=offset%partBytes,take=min(n,partBytes-local);
        if(i>=N||!readAt(b.part[i],local,p,take))return false;
        p+=take;offset+=take;n-=take;
    }
    return true;
}
Clip bank[Snd::Count],voice;
int music=-1;
alignas(4) int8_t speech[512];
alignas(4) u16 backdrop[H*W],layer[H][W],buttons[2][1820],boardPixels[60*72];
struct Vec {float x,y,z,u,v;};
// Mesh projection finishes before any overlay sprite is read from the SD.
static union {u16 scratch[4100];Vec vertices[256];};
int cached=-1,frameID=-1;
int speechPeak;
void effect(int i){if(!quiet&&unsigned(i)<Snd::Count)sound=bank[i];}
void speak(int i){voice=i&&!quiet?bank[i-1]:Clip{};}
void react(int script,int which=-1){
    auto group=voiceGroup[script];if(!group[1])return;
    remark=quip[group[0]+(which<0?randomN(group[1]):which%group[1])];
    remarkAt=timeNow;speak(voiceLines[remark]);
}
void bgm(int id){if(id&&music!=id){music=id;loop=bank[id-1];}}
void mix(){
    if(quiet||music<1)return;
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    if(!loop.size)loop=bank[music-1];
    int n=min(512,int(loop.size)),fx=min(n,int(sound.size)),talk=min(n,int(voice.size));
    if(!readAt(mixBank,loop.offset,bed,n)||(fx&&!readAt(mixBank,sound.offset,pcm,fx))||
       (talk&&!readAt(mixBank,voice.offset,speech,talk))){fault=true;return;}
    speechPeak=0;
    for(int i=0;i<n;i++){
        if(i<talk)speechPeak=max(speechPeak,abs(int(speech[i])));
        int v=bed[i]*(talk?6:11)*p.opt.music+(i<fx?pcm[i]*16*p.opt.fx:0)+(i<talk?speech[i]*27*p.opt.voice:0);
        for(int j=0;j<4;j++)stereo[4*i+j]=clamp(v*p.opt.master/5,-32767,32767);
    }
    if(effectSamples(stereo,n*2)){
        loop.offset+=n;loop.size-=n;sound.offset+=fx;sound.size-=fx;voice.offset+=talk;voice.size-=talk;
    }
}
const char* word(int k){
    static int ids[16],cursor;
    static char lines[16][384];
    if(k<=0||k>=Word::Count)return "";
    int id=k+english*Word::Count;
    for(int j=0;j<16;j++)if(ids[j]==id)return lines[j];
    cursor=(cursor+1)%16;ids[cursor]=id;
    if(!readAt(words,384*id,lines[cursor],384))fault=true;
    lines[cursor][383]=0;return lines[cursor];
}
void blit(const u16* pixels,int cx,int cy,int w,int h){
    int x=cx-w/2,y=cy-h/2;
    for(int j=max(0,-y);j<min(h,H-y);j++)for(int i=max(0,-x);i<min(w,W-x);i++){
        auto c=pixels[j*w+i];if(c)screen[y+j][x+i]=c;
    }
}
void sprite(int id,int cx,int cy,int frame=0){
    if(unsigned(id)>=Img::Count){fault=true;return;}
    auto a=art[id];frame%=a.frames;
    int size=a.w*a.h;
    u16* pixels=size<=4100?scratch:layer[0];
    if(id<2)pixels=buttons[id];
    else if(pixels==scratch||cached!=id||frameID!=frame){
        if(!readAt(gallery,a.start+frame*size*2,pixels,size*2)){fault=true;return;}
        if(pixels!=scratch){cached=id;frameID=frame;}
    }
    blit(pixels,cx,cy,a.w,a.h);
}
void film(int id,float t,bool repeat=true,int x=120,int y=67){
    auto a=art[id];int i=int(t*a.fps)%a.frames;
    if(!repeat&&t*a.fps>=a.frames)i=a.frames-1;
    int skip=3-p.opt.quality;sprite(id,x,y,i-i%skip);
}
// Stream horizontal strips, leaving both the video cache and depth buffer intact.
void prop(int id,int cx,int cy,int frame=0,bool mirror=false){
    auto a=stage[id];int offset=a.start+2*(frame%a.frames)*a.w*a.h;
    for(int j=0;j<a.h;){
        int n=min(a.h-j,4100/a.w);
        if(!readAt(baseArt,offset+2*a.w*j,scratch,2*a.w*n)){fault=true;return;}
        if(mirror)for(int k=0;k<n;k++)std::reverse(scratch+k*a.w,scratch+(k+1)*a.w);
        blit(scratch,cx,cy-a.h/2+j+n/2,a.w,n);
        j+=n;
    }
}
int backgroundID=-1;
void loadBackdrop(int id){
    if(backgroundID==id)return;
    if(!readAt(baseArt,stage[id].start,backdrop,sizeof backdrop))fault=true;
    backgroundID=id;
}
void playerHand(int id,float t){
    if(id==Stage::cheer)prop(id,200,83,min(6,int(t*8)));
    else prop(id,128,111,min(11,int(t*9.6f)));
}
void bar(int pose=-1,float t=-1,int down=0,int zoom=0,int pan=0){
    if(t<0)t=age;
    loadBackdrop(Stage::Bar);
    if(!down)memcpy(screen,backdrop,sizeof screen);
    else{
        memcpy(screen,backdrop+W*down,(H-down)*W*2);
        for(int y=H-down;y<H;y++)memcpy(screen[y],backdrop+(134-(y+down-H)%3)*W,W*2);
    }
    prop(Stage::Flame,222,110-down,int(timeNow*24));
    if(pose>=0){
        bool loop=pose<Img::movie_t_fam_drink_a_typea_01||pose>Img::movie_t_fam_drink_b_typea_02;
        film(pose,t,loop,120,67-down);
        for(int i=max(0,110-down);i<H-down;i++)memcpy(screen[i]+54,backdrop+(i+down)*W+54,132*2);
        if(voice.size&&speechPeak>9)for(auto m:Stage::mouths)if(pose==m[0]){
            int variant=m[2]==1?0:(int(t*24)%48)/16;
            prop(Stage::Mouth,120,54-down,m[1]+(speechPeak>42?m[2]:0)+variant);
        }
    }
    if(zoom>0){
        cached=-1;memcpy(layer,screen,sizeof screen);
        int xs[W];
        for(int x=0;x<W;x++)xs[x]=clamp(120+pan+(x-120)*100/(100+zoom),0,239);
        for(int y=0;y<H;y++){
            auto row=layer[48+(y-48)*100/(100+zoom)];
            for(int x=0;x<W;x++)screen[y][x]=row[xs[x]];
        }
    }
}
void box(int x,int y,int w,int h){
    fill(x,y,w,h,night);border(x,y,w,h,wine);
    fill(x+1,y+1,14,1,rose);fill(x+w-15,y+h-2,14,1,rose);
}
void label(const char* s,int y,int x=120,int width=37,u16 col=bright){
    char b[41];int n=strlen(s);
    if(n<=width){center(y,s,col,x);return;}
    int start=clamp(int(age*9)%(n-width+18)-8,0,n-width);
    memcpy(b,s+start,width);b[width]=0;center(y,b,col,x);
}
void button(int x,int y,int w,const char* s,bool on){
    int h=state==Title?11:13;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        u16 c=buttons[on][j*14/h*130+i*130/w];
        int px=x-w/2+i,py=y+3-h/2+j;
        if(c&&unsigned(px)<W&&unsigned(py)<H)screen[py][px]=on?c:flip((flip(c)&0xc718)>>3);
    }
    label(s,y,x,(w-5)/6,on?0xffff:rose);
}
void heading(const char* s){
    sprite(Img::heading,120,11);label(s,8,120,30,rose);
}
int wrap(const char* s,int y,int count,int begin=0,int width=36,int budget=999,int x=120){
    int row=0;
    while(*s){
        int n=min(width,int(strlen(s))),k=n;
        if(s[n]){while(k>0&&s[k]!=' ')k--;if(k)n=k;}
        if(row>=begin&&row<begin+count){
            char b[40];int l=clamp(budget,0,n);memcpy(b,s,l);b[l]=0;
            text(x-3*n,y+10*(row-begin),b,bright);
        }
        budget-=n;row++;s+=n;while(*s==' ')s++;
    }
    return row;
}
void say(int id){
    const char* s=word(id);int n=wrap(s,0,0),y=H-10*min(n,7)-4;
    shade(0,y-4,W,H);shade(0,y-4,W,H);fill(6,y-4,228,1,rose);
    wrap(s,y,7,scroll,36,p.opt.speed==3?999:int(age*(20<<p.opt.speed)));
    if(int(timeNow*3)%2)text(233,125,">",rose);
}
void rolling(int id,int y,int count,int width=36,int x=120){
    auto s=word(id);int rows=wrap(s,0,0,0,width);
    int start=rows<=count?0:int(age/2)%(rows-count+1);
    wrap(s,y,count,start,width,999,x);
}
void flash(int key){notice=key;messageTime=1.5f;}
bool loadWorld();
bool init(){
    p.opt=defaults;p.opt.lang=systemLocale()==1;
#ifdef __XTENSA__
    auto f=fopen(BASE "state.sav","rb"); // board index aliases /Games/PGS/STATE.SAV
#else
    auto f=fopen("BinDeck/Games/PGS/state.sav","rb");
#endif
    u8 b[1024];
    if(readAt(f,0,b,1024))restore(b);else saveError=true;
    if(f)fclose(f);
    english=p.opt.lang;quiet=p.opt.mute;
    if(!gallery.open('G')||!mixBank.open('M'))return false;
    words=fopen(BASE "words.bin","rb");scripts=fopen(BASE "events.bin","rb");
    baseArt=fopen(BASE "art.bin","rb");
    if(!words||!scripts||!readAt(gallery,0,art,sizeof art)||!readAt(mixBank,0,bank,sizeof bank))return false;
    for(auto a:art)if(!a.w||!a.h||a.w>240||a.h>135||!a.frames)return false;
    if(!readAt(baseArt,504,b,8)||memcmp(b,"PGS03ART",8)||!readAt(baseArt,0,stage,sizeof stage))return false;
    for(auto a:stage)if(!a.w||a.w>240||!a.h||a.h>196||!a.frames)return false;
    if(!readAt(baseArt,stage[Stage::Board].start,boardPixels,sizeof boardPixels))return false;
    for(int j=0;j<2;j++){
        if(!readAt(gallery,art[j].start,buttons[j],3640))return false;
    }
    return loadWorld();
}
void shot(int x,int y,bool on,float elapsed){
    int f=max(0,int(elapsed*24));
    if(on&&f<9)prop(Stage::select,x,y-4,f);
    else prop(Stage::loop,x,y-(on?4:0),f);
    if(on){fill(x-6,y+12,12,1,rose);fill(x-3,y+13,6,1,bright);}
}
void duel();
void explore(int room,bool spawn);
void run(int id,State after);
void finishStory(int id);
void nextBattle();
void book(State s,State from);
void newRun(int difficulty,bool hell);
void result();
void savePoint();
#include "battle.inc"
#include "events.inc"
#include "world.inc"
#include "menus.inc"
}
bool typeKey(int){return false;}
void loading(int){fill(0,0,W,H,night);center(65,"DRUNKEN GODDESS REFLUX",rose);}
void bootError(const char* s){fill(0,0,W,H,night);center(65,s,rose);}
const char* gameStatus(){return "PGS FRAME MS";}
void tick(unsigned keys,float dt){
    static bool loaded;static unsigned old;
    // Ignore the key still held down from launching PUKEY in the shelf.
    if(!loaded){loaded=true;old=keys;fault=!init();}
    if(fault){bootError("CHECK GAMES/PUKEY");return;}
    age+=dt;timeNow+=min(dt,.2f);messageTime-=dt;
    if(timeNow>=3600)timeNow-=3600;
    if(age>=3600)age-=3600;
    input(keys&~old,keys,min(dt,.12f));old=keys;
    soundtrack();mix();paint();mix();
    if((keys&Use)&&state>=Deal&&remark)say(remark);
    if(saveError){fill(0,0,68,10,night);text(1,1,"SAVE ERROR",rose);}
    if(messageTime>0&&state>=Deal){box(6,115,228,18);label(word(notice),120);}
}
#ifndef __XTENSA__
#include "host.inc"
#endif
