// Standalone Cardputer ADV runtime. No flash mapping, flash writes or RTOS.
#include "game.h"
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include "profile.h"
#include "diskio.h"
extern "C" {
#include "board.h"
void gpio_matrix_in(uint32_t,uint32_t,bool);
void ets_update_cpu_frequency(uint32_t);
unsigned game_clock();
void sound_init();
unsigned sound_state();
bool sound_queue(const int16_t*,int);
void sound_pump();
bool sound_ready();
extern uint8_t bss_start[],bss_end[];
extern void (*init_start[])(),(*init_end[])();
int* __errno(){static int err;return &err;}
}
namespace {
constexpr unsigned sdBus=0x60024000,lcdBus=0x60025000;
void spi(unsigned bus,unsigned div){
    unsigned mask=bus==sdBus?BIT(6):BIT(16);
    REG(0x600c0018)|=mask;
    REG(0x600c0020)|=mask;REG(0x600c0020)&=~mask;
    REG(bus+0xe8)=7;
    REG(bus+8)=0;REG(bus+12)=((div-1)<<12)|((div/2-1)<<6)|(div-1);
    REG(bus+16)=BIT(27)|(bus==sdBus?(BIT(28)|1):0);
    REG(bus+20)=REG(bus+24)=0;REG(bus+32)=63;
    REG(bus+0x30)=7u<<29;REG(bus+0x30)=0;
}
INLINE void transfer(unsigned bus,int bits){
    REG(bus+28)=bits-1;REG(bus)=BIT(23);
    while(REG(bus)&BIT(23)){}
    REG(bus)=BIT(24);while(REG(bus)&BIT(24)){}
}
static uint8_t fastByte(uint8_t v){
    REG(sdBus+0x98)=v;transfer(sdBus,8);return REG(sdBus+0x98);
}
static void receiveBlock(uint8_t* out){
    sound_pump();
    for(int k=0;k<8;k++){
        for(int i=0;i<16;i++)REG(sdBus+0x98+4*i)=~0u;
        transfer(sdBus,512);
        for(int i=0;i<16;i++){
            uint32_t v=REG(sdBus+0x98+4*i);memcpy(out,&v,4);out+=4;
        }
    }
}
#include "sd.h"
// CMD18 keeps the card in a read transaction for a contiguous part of a
// cluster. CMD12 must be sent without deasserting CS, including its stuff byte.
static bool readMany(uint32_t first,uint8_t* out,unsigned n){
    feed();
    if(cmd(18,first)){deselect();return false;}
    unsigned k=0;
    for(;k<n;k++){
        int token=255;
        for(unsigned j=0;j<64000&&token==255;j++)token=fastByte(255);
        if(token!=254)break;
        receiveBlock(out+512*k);
        fastByte(255);fastByte(255);
    }
    fastByte(0x4c);
    for(int j=0;j<4;j++)fastByte(0);
    fastByte(1);fastByte(255);
    int r=255;
    for(int j=0;j<16&&(r&128);j++)r=fastByte(255);
    int busy=0;
    while(!fastByte(255)&&busy<64000)busy++;
    deselect();
    return k==n&&r==0&&busy<64000;
}
#include "fat.h"
#include "decklang.h"
int localeId;
#include "display.h"
void present(){
    low(SELECT);low(DC);REG(lcdBus+0x98)=0x2c;transfer(lcdBus,8);high(DC);
    auto p=reinterpret_cast<const uint32_t*>(screen);
    for(int left=sizeof screen/4;left>0;left-=16){
        if((left&255)<16)sound_pump();
        int n=left>16?16:left;
        for(int i=0;i<n;i++)REG(lcdBus+0x98+i*4)=*p++;
        transfer(lcdBus,n*32);
    }
    high(SELECT);high(LIGHT);
}
bool readKey(uint8_t& v){v=key();return true;}
#include "keys.inc"
// Index the short names once. Keep extents for seeks into city, voice and
// animation files. If the table fills, walk the remaining FAT chain on demand.
struct Extent {uint32_t first,n;};
struct Asset {char name[13];uint16_t begin,end;uint32_t size,first;};
struct Stream {Asset* a;uint32_t pos,cluster,index;};
Asset assets[24];
Extent runs[64];
Stream streams[9];
unsigned used,runCount;
bool indexDir(uint32_t c,int depth,bool profile=false){
    if(!depth)localeId=deckLanguage();
    for(unsigned hops=0;clusterOK(c)&&hops<64;hops++,c=next(c)){
        for(unsigned j=0;j<spc;j++){
            if(!sector(lba(c)+j,chunk))return false;
            for(unsigned k=0;k<512;k+=32){
                auto d=chunk+k;
                if(!*d)return depth==2;
                if(*d==229||(d[11]&14))continue;
                uint32_t first=((le16(d+20)&4095)<<16)|le16(d+26);
                if(!clusterOK(first))continue;
                char path[13];shortName(d,path);
                if(depth<2){
                    if((d[11]&16)&&equal(path,depth?(profile?"SFX":"GAME_ID"):"GAMES"))return indexDir(first,depth+1,profile);
                    continue;
                }
                if((d[11]&16)||used>=sizeof assets/sizeof *assets)continue;
                bool state=equal(path,"STATE.SAV"),sound=equal(path,"AUDIO.BIN");
                if(profile?(!state&&!(sound&&le32(d+28)==1906176)):(state||sound))continue;
                auto& a=assets[used++];strcpy(a.name,path);
                a.size=le32(d+28);a.first=first;a.begin=runCount;
                for(unsigned left=a.size?1+(a.size-1)/(512*spc):0;left&&clusterOK(first);--left){
                    if(runCount>a.begin&&runs[runCount-1].first+runs[runCount-1].n==first)runs[runCount-1].n++;
                    else if(runCount<sizeof runs/sizeof *runs)runs[runCount++]={first,1};
                    else break;
                    if(left>1)first=next(first);
                }
                a.end=runCount;
            }
        }
    }
    return depth==2&&c>=0xffffff8;
}
uint32_t cluster(Stream& s,uint32_t idx){
    if(idx==s.index)return s.cluster;
    auto& a=*s.a;
    uint32_t off=idx;
    for(int j=a.begin;j<a.end;j++){
        auto& e=runs[j];
        if(off<e.n){s.index=idx;return s.cluster=e.first+off;}
        off-=e.n;
    }
    if(s.index>idx){s.index=0;s.cluster=a.first;}
    while(s.index<idx&&clusterOK(s.cluster)){s.cluster=next(s.cluster);s.index++;}
    return s.cluster;
}
uint32_t cached;
unsigned sdReads;
static unsigned multiReads,failedRuns,readCycles;
unsigned mhz;
unsigned cycles(){unsigned n;asm volatile("rsr.ccount %0":"=a"(n));return n;}
void status(const char* label,int n){
    char msg[60];strncpy(msg,label,40);msg[40]=0;
    strcat(msg," ");decimal(msg+strlen(msg),n);usb(msg);
}
}
extern "C" FILE* fopen(const char* path,const char* mode){
    constexpr int prefix=sizeof("/games/GAME_ID/")-1;
    if(*mode!='r'||strncmp(path,"/games/GAME_ID/",prefix))return nullptr;
    for(unsigned i=0;i<used;i++)if(equal(assets[i].name,path+prefix)){
        for(auto& s:streams)if(!s.a){
            s={assets+i,0,assets[i].first,0};return reinterpret_cast<FILE*>(&s);
        }
    }
    return nullptr;
}
extern "C" int fclose(FILE* f){reinterpret_cast<Stream*>(f)->a=nullptr;return 0;}
int systemLocale(){return localeId;}
extern "C" long ftell(FILE* f){return reinterpret_cast<Stream*>(f)->pos;}
extern "C" int fseek(FILE* f,long off,int whence){
    auto& s=*reinterpret_cast<Stream*>(f);
    auto pos=off+(whence==SEEK_SET?0:whence==SEEK_END?s.a->size:s.pos);
    if(pos>s.a->size)return -1;
    s.pos=pos;return 0;
}
extern "C" size_t fread(void* dst,size_t unit,size_t n,FILE* f){
    if(!unit)return 0;
    auto& s=*reinterpret_cast<Stream*>(f);
    auto out=static_cast<uint8_t*>(dst);
    auto avail=(s.a->size-s.pos)/unit;
    unsigned amount=(n<avail?n:avail)*unit,done=0;
#ifdef DECK_TEST
    unsigned start=cycles();
#endif
    while(done<amount){
        uint32_t i=s.pos/512,c=cluster(s,i/spc);
        if(!clusterOK(c))break;
        unsigned block=lba(c)+i%spc,offset=s.pos%512,take=512-offset;
        if(take>amount-done)take=amount-done;
        if(take==512){
            unsigned blocks=(amount-done)/512,left=spc-i%spc;
            if(blocks>left)blocks=left;
            if(blocks>32)blocks=32;
            if(blocks>1&&failedRuns<3&&readMany(block,out+done,blocks)){
                multiReads++;sdReads+=blocks;take=512*blocks;
            }else{
                if(blocks>1&&failedRuns<3)failedRuns++;
                sdReads++;
                if(!sector(block,out+done))break;
            }
        }else{
            if(cached!=block){
                sdReads++;
                cached=0;if(!sector(block,chunk))break;cached=block;
            }
            memcpy(out+done,chunk+offset,take);
        }
        done+=take;s.pos+=take;
    }
#ifdef DECK_TEST
    readCycles+=cycles()-start;
#endif
    return done/unit;
}
// Write only one of the two preallocated, tagged sectors in STATE.SAV.
bool storeSector(unsigned slot,const void* src){
    if(slot>1)return false;
    auto fp=fopen("/games/GAME_ID/state.sav","rb");
    if(!fp)return false;
    auto a=reinterpret_cast<Stream*>(fp)->a;
    fclose(fp);
    if(a->size!=1024||!clusterOK(a->first))return false;
    uint32_t last=spc==1?next(a->first):a->first;
    if(!clusterOK(last)||next(last)<0xffffff8u)return false;
    uint32_t block=spc==1&&slot?lba(last):lba(a->first)+slot;
    alignas(4) uint8_t data[512];
    if(!sector(block,data)||memcmp(data+496,"GOLD-SFX-SAVE01",15)||data[511]!=slot)return false;
    memcpy(data,src,496);cached=0;
    if(cmd(24,block)){deselect();return false;}
    xfer(255);xfer(254);
    for(auto byte:data)xfer(byte);
    xfer(255);xfer(255);
    bool ok=(xfer(255)&31)==5;
    unsigned t=cycles();
    while(!xfer(255))if(cycles()-t>mhz*500000){ok=false;break;}
    deselect();
    return ok&&sector(block,chunk)&&!memcmp(data,chunk,512);
}
void flushDisplay(int){}
static bool loadingGraph;
void progress(int pct){loadingGraph=false;loading(pct);present();status("GAME_ID LOAD",pct);}
static bool speaker;
static unsigned sent;
static bool initSound(){
    if(mhz<160)return false;
    pin(41,true,false,false);pin(42,true,false,false);pin(43,true,false,false);
    gpio_matrix_out(41,28,0,0);gpio_matrix_out(43,29,0,0);gpio_matrix_out(42,30,0,0);
    sound_init();
    const uint8_t regs[][2]={{0,0x80},{1,0xb5},{2,0x18},{0x0d,1},{0x12,0},{0x13,0x10},{0x32,0xad},{0x37,8}};
    for(auto& r:regs){
        startI2C();
        bool ok=sendI2C(0x30)&&sendI2C(r[0])&&sendI2C(r[1]);
        stopI2C();
        if(!ok)return false;
    }
    return true;
}
bool playSamples(const int16_t* p,int n){
    if(!speaker)return false;
    unsigned t=cycles();
    while(!sound_queue(p,n)){
        if(cycles()-t>mhz*120000)return false;
        ets_delay_us(100);
    }
    sent+=n;return true;
}
namespace FX {bool canMix(){return !speaker||sound_ready();}}
int effectSamples(const int16_t* p,int n){
    if(!speaker)return n;
    if(!sound_queue(p,n))return 0;
    sent+=n;return n;
}
void voiceEvent(int n){usb(n<0?"VOICE OFF":"VOICE PLAY");}
void traceVC(int n){status("SCM",n);}
#ifdef DECK_TEST
extern "C" int debugVC(int);
static unsigned times[10],mark;
void markTime(int n){
    unsigned t=cycles();
    if(n>=0)times[n]=(t-mark)/mhz;
    mark=t;
}
#endif
extern "C" DSTATUS disk_initialize(BYTE drive){return drive?STA_NOINIT:0;}
extern "C" DSTATUS disk_status(BYTE drive){return disk_initialize(drive);}
extern "C" DRESULT disk_ioctl(BYTE drive,BYTE op,void*){return !drive&&op==CTRL_SYNC?RES_OK:RES_PARERR;}
extern "C" DRESULT disk_read(BYTE drive,BYTE* p,LBA_t addr,UINT n){
    if(drive||!n)return RES_PARERR;
    for(;n;n--,p+=512,addr++)if(!sector(addr,p))return RES_ERROR;
    return RES_OK;
}
extern "C" DRESULT disk_write(BYTE drive,const BYTE* p,LBA_t addr,UINT n){
    if(drive||!n||!addr||addr>=base+clusters*spc||n>base+clusters*spc-addr)return RES_PARERR;
    for(;n;n--,p+=512,addr++){
        feed();
        if(cmd(24,addr)){deselect();return RES_ERROR;}
        xfer(255);xfer(254);
        for(int j=0;j<512;j++)xfer(p[j]);
        xfer(255);xfer(255);
        bool ok=(xfer(255)&31)==5;
        unsigned start=cycles();
        while(!xfer(255))if(cycles()-start>mhz*500000){ok=false;break;}
        deselect();
        if(!ok||!sector(addr,chunk)||memcmp(chunk,p,512))return RES_ERROR;
    }
    return RES_OK;
}
static bool prepareProfile(){
    FATFS fs{};
    bool ok=f_mount(&fs,"",1)==FR_OK&&fs.fs_type==FS_FAT32&&fs.database==base&&
            fs.fatbase==fat0&&fs.csize==spc&&fs.n_fatent==clusters+2&&ensureProfile();
    f_mount(nullptr,"",0);
    cacheSector=cached=0;
    return ok&&indexDir(root,0,true)&&used;
}
extern "C" void vc_boot(){
    memset(bss_start,0,bss_end-bss_start);
    for(auto p=init_start;p<init_end;p++)(*p)();
    feed();
    mhz=game_clock();
    ets_update_cpu_frequency(mhz);
    status("GAME_ID RAM MHz",mhz);
    lcdInit();spi(lcdBus,2);gpio_matrix_out(SCK,66,0,0);gpio_matrix_out(DATA,68,0,0);
    progress(3);
    const char* fault=!initKeys()?"KEYBOARD":!startSD()?"SDHC INIT":nullptr;
    if(!fault){
        spi(sdBus,4);gpio_matrix_out(CLK,101,0,0);gpio_matrix_out(MOSI,103,0,0);gpio_matrix_in(MISO,102,0);
        if(!mount())fault="FAT32 REQUIRED";
        else if(!prepareProfile())fault="SIDEFX / SFX SAVE";
        else if(!indexDir(root,0)||!used)fault="CHECK GAMES GAME_ID";
    }
    if(fault){bootError(fault);present();usb(fault);}
    else {progress(16);status("MHz",mhz);status("Files",used);
        speaker=initSound();status("Codec",speaker);}
    unsigned last=cycles(),start=last,frames=0,boot=last;
    bool started=false;
    for(;;){
        feed();sound_pump();unsigned now=cycles();
        unsigned buttons=input();
#ifdef DECK_TEST
        int cmdByte=rx();
        if(cmdByte=='~'){
            // ROM load-ram may leave forced download enabled. Model a
            // normal flash boot for this USB-only reset test.
            status("USB boot flag",REG(0x6000812c)&1u);
            REG(0x6000812c)&=~1u;
            buttons|=Pause|Reset;
        }
#endif
        if((buttons&(Pause|Reset))==(Pause|Reset))software_reset();
        if(fault){ets_delay_us(50000);continue;}
#ifndef DECK_TEST
        int cmdByte=rx();
#else
        if(cmdByte=='U'){
            status("road test",debugVC('U'));
            buttons=Pause;
        }
        if(cmdByte==' ')buttons|=Hand;
        if(cmdByte=='F')buttons|=Use;
        if(cmdByte=='W')buttons|=Gas;
        if(cmdByte=='P')buttons|=SaveGame;
        if(cmdByte=='E')buttons|=Pause;
        if(cmdByte=='I')buttons|=DoorKey;
        if(cmdByte=='A')buttons|=Action;
        if(cmdByte=='N')buttons|=Start;
        if(cmdByte=='J')buttons|=Brake;
        if(cmdByte=='K')buttons|=NextWeapon;
        static int heldFrames,heldButton;
        if(cmdByte=='['||cmdByte==']'){
            heldFrames=22;heldButton=cmdByte=='['?LookLeft:LookRight;
        }
        if(cmdByte=='V'||cmdByte=='L'||cmdByte=='D')status("Driver",debugVC(cmdByte));
        if(cmdByte=='Z'||cmdByte=='M'||cmdByte=='Y'){
            heldFrames=0;
            status("vehicle",debugVC(cmdByte));
            if(cmdByte=='Z')buttons|=Horn;
            if(cmdByte=='Y'){heldFrames=54;heldButton=Gas|Hand;}
        }
        if(cmdByte=='G'||cmdByte=='S'||cmdByte=='B'){
            heldFrames=cmdByte=='B'?48:96;
            heldButton=cmdByte=='S'?Brake:cmdByte=='B'?Right:Gas;
            start=cycles();frames=0;
        }
        if(heldFrames>0){buttons|=heldButton;heldFrames--;}
        if(cmdByte=='T'){
            for(int i=0;i<10;i++)status("us",times[i]);
            status("sectors",sdReads);
            status("SD us",readCycles/mhz);status("multi",multiReads);status("fail",failedRuns);
            status("runs",runCount);status("pose",debugVC('C'));status("cells",debugVC('H'));
            if(speaker){status("DMA",sound_state());status("samples",sent);}
            status("engine",debugVC('e'));status("siren",debugVC('s'));status("event",debugVC('f'));
            status("save",debugVC('T'));status("x10",debugVC('X'));status("room",debugVC('R'));
        }
#endif
        sdReads=multiReads=readCycles=0;
        tick(buttons,float(now-last)/(mhz*1000000.f));last=now;
        if(!started&&!loadingGraph){
            started=true;status("first frame ms",(cycles()-boot)/(mhz*1000));
            frames=0;start=cycles();
        }
        if(!loadingGraph)present();
        frames++;
#ifdef DECK_TEST
        markTime(9);
#endif
        if(cmdByte=='!' ){
            usb("GAME_ID RGB565");
            auto data=reinterpret_cast<uint8_t*>(screen);
            for(unsigned k=0;k<sizeof screen;k+=60){
                unsigned t=cycles();
                while(!(USB(4)&2)&&cycles()-t<mhz*50000){}
                if(!(USB(4)&2))break;
                for(int j=0;j<60;j++)USB(0)=data[k+j];
                USB(4)=1;
            }
        }else if(cmdByte=='?'||(started&&frames>=32)){
            status(gameStatus(),(cycles()-start)/(mhz*1000)/frames);start=cycles();frames=0;
        }
    }
}
