// Use the BinDeck calling convention and return to the resident menu on Esc.
#include "lcd.h"
extern unsigned ets_get_cpu_frequency(void);
extern void ets_update_cpu_frequency(unsigned);
extern unsigned game_clock(void);
static unsigned cycles(void){
    unsigned n;__asm__ volatile("rsr.ccount %0":"=a"(n));return n;
}
enum {LCD=0x60025000};
static void lcdFast(void){
    lcdInit();
    REG(0x600c0018)|=BIT(16);REG(0x600c0020)|=BIT(16);REG(0x600c0020)&=~BIT(16);
    REG(LCD+0xe8)=7;REG(LCD+8)=0;REG(LCD+12)=4097;
    REG(LCD+16)=BIT(27);REG(LCD+20)=REG(LCD+24)=0;REG(LCD+32)=63;
    REG(LCD+0x30)=7u<<29;REG(LCD+0x30)=0;
    gpio_matrix_out(SCK,66,0,0);gpio_matrix_out(DATA,68,0,0);
}
static void sendBits(int bits){
    REG(LCD+28)=bits-1;REG(LCD)=BIT(23);
    while(REG(LCD)&BIT(23)){}
    REG(LCD)=BIT(24);while(REG(LCD)&BIT(24)){}
}
static void present(void){
    low(SELECT);low(DC);REG(LCD+0x98)=0x2c;sendBits(8);high(DC);
    for(int y=0;y<H;y++)for(int x=0;x<W;x+=32){
        int n=x+32>W?W-x:32;
        for(int i=0;i<n;i+=2)
            REG(LCD+0x98+2*i)=__builtin_bswap16(frame[y][x+i])|
                ((unsigned)__builtin_bswap16(frame[y][x+i+1])<<16);
        sendBits(n*16);
    }
    high(SELECT);high(LIGHT);
}
static int buttons(int *held){
    int taps=0;
    for(int i=0;i<12;i++){
        int event=key(),k=(event&127)-1;
        if(k<0)break;
        if(k/10>=7||k%10>=8)continue;
        int bit=keyBit((k%10%4)*14+(k/10)*2+(k%10>=4));
        if(event&128){*held|=bit;taps|=bit;}else *held&=~bit;
    }
    return controls(*held|taps,!level(0));
}
#ifdef FRL_WIFI
#include <stdlib.h>
extern const char *lan(bool active,int track,const char *out,char *in);
extern void rebootLauncher(void);
void app_main(void){
    lcdFast();
    ground=malloc(GROUND_BYTES);
    if(!ground){
        label(12,60,"INSUFFICIENT RAM",WHITE,1);present();return;
    }
    initGame();
    if(!initKeys())return;
    int held=0,previous=0;
    unsigned last=cycles();
    while(!exitGame){
        int keys=buttons(&held);
        unsigned now=cycles();
        float dt=(now-last)/240000000.f;last=now;
        if(gyro>0&&(page==RACE||page==OPTIONS)){
            int16_t raw[6];
            if(imuRead(0x0c,raw,sizeof raw))fuse(raw,dt);
            else{gyro=-1;steering=0;}
        }
        update(keys,keys&~previous,dt);previous=keys;
        char msg[17]={0};
        const char *status=lan(page==RACE&&mode==LINK,track,position(),msg);
        if(msg[0])for(int i=0;i<17;i++)linkByte(msg[i]);
        render();
        if(status&&peerTTL<=0){
            rect(1,1,152,11,INK);label(4,3,status,WHITE,1);
        }
        present();
    }
    if(gyro>0)gyroMode(0);
    rebootLauncher();
}
#else
static void capture(void){
    usb("FRL RGB565");
    const uint8_t *data=(const uint8_t*)frame;
    for(unsigned i=0;i<sizeof frame;i+=60){
        unsigned begin=cycles();
        while(!(USB(4)&2))if(cycles()-begin>8000000)return;
        for(int j=0;j<60;j++)USB(0)=data[i+j];
        USB(4)=1;
    }
}
static void status(unsigned ms){
    char msg[]="FRL 3D 000 MS";
    for(int i=9;i>=7;i--){msg[i]='0'+ms%10;ms/=10;}
    usb(msg);
}
void start(void){
    unsigned old;
    __asm__ volatile("rsr.cpenable %0":"=a"(old));
    __asm__ volatile("wsr.cpenable %0; rsync"::"a"(old|1):"memory");
    feed();
    unsigned mhz=ets_get_cpu_frequency();
    if(mhz!=240){
        unsigned actual=game_clock();
        if(actual==240){mhz=actual;ets_update_cpu_frequency(actual);}
    }
    memset(&car,0,sizeof car);
    initGame();
    if(initKeys()){
        lcdFast();
        int held=0,previous=0;
        if(mhz<40||mhz>240)mhz=160;
        unsigned last=cycles();
        unsigned base=last,count=0;
#ifdef TEST_KEYS
        int test=0,seq=0;
#endif
        usb("FRL 3D READY");
        if(mhz==240)usb("FRL CPU 240 MHz");
        for(;;){
            feed();
            int keys=buttons(&held);
            int commandByte=rx();
            if(page==RACE&&mode==LINK){
                for(int n=0;n<64&&commandByte&&linkByte(commandByte);n++)commandByte=rx();
            }
            if(page==HOME&&commandByte==27)keys|=QUIT;
#ifdef TEST_KEYS
            if(commandByte=='A')test=GAS;
            if(commandByte=='S')test=GAS|HAND|LEFT;
            if(commandByte=='O')test=LOOKR;
            if(commandByte=='X')test=0;
            if(commandByte=='R'){test=0;keys|=RESET;}
            if(commandByte=='V')keys|=VIEW;
            if(commandByte=='T')keys|=TAB;
            if(commandByte=='P')keys|=PAUSE;
            if(commandByte=='B')keys|=QUIT;
            if(commandByte=='E')keys|=OK;
            if(commandByte=='D')keys|=RIGHT;
            if(commandByte=='L')keys|=LIGHTKEY;
            if(commandByte=='U')keys|=GAS;
            if(commandByte=='H')keys|=HAND|(tuning==1?0:RIGHT);
            if(commandByte=='N')keys|=BRAKE;
            if(commandByte=='G')test=controls(keyBit(52),true);
            keys|=test;
#endif
            unsigned now=cycles();
            float dt=(float)(now-last)/(mhz*1000000.f);
            if(gyro>0&&(page==RACE||page==OPTIONS)){
                int16_t raw[6];
                if(imuRead(0x0c,raw,sizeof raw)){
                    fuse(raw,dt);
#ifdef TEST_KEYS
                    if(commandByte=='I'){
                        char m[]="BMI270 0000 0000 0000 0000 0000 0000";
                        for(int i=0;i<6;i++)for(int j=0;j<4;j++)
                            m[10+5*i-j]="0123456789ABCDEF"[(raw[i]>>(4*j))&15];
                        usb(m);
                    }
#endif
                }else{gyro=-1;steering=0;}
            }
            update(keys,keys&~previous,dt);
            if(exitGame)break;
            previous=keys;last=now;
            render();present();
            if(page==RACE&&mode==LINK)usb(position());
#ifdef TEST_KEYS
            if(commandByte>=65&&commandByte<=90){
                char reply[]="ACK A 0 00 0 0 0 0";
                if(commandByte!='Z')seq=(seq+1)%10;
                reply[4]=commandByte;reply[6]+=page;
                reply[8]+=row/10;reply[9]+=row%10;
                reply[11]+=triggers;reply[13]+=car.view;
                reply[15]+=seq;reply[17]+=tuning;usb(reply);
            }
#endif
            if(commandByte=='!'){capture();last=base=cycles();count=0;continue;}
            count++;
            if(commandByte=='?'){
                status((cycles()-base)/(mhz*1000)/count);base=cycles();count=0;
            }else if(count==60){base=cycles();count=0;}
            unsigned us=(cycles()-last)/mhz;
            if(us<32000)ets_delay_us(32000-us);
        }
    }
    if(gyro>0)gyroMode(0);
    __asm__ volatile("wsr.cpenable %0; rsync"::"a"(old):"memory");
    uintptr_t caller=((uintptr_t)__builtin_return_address(0)&0x3fffffffu)|0x40000000u;
    if(caller>=0x403cc000&&caller<0x403d1800)return;
    software_reset();
    for(;;){}
}
#endif
