// Cardputer ADV: X right, Y toward screen, Z out of keyboard.
static int gyro;
static float neutral,bank,steering;
static void fuse(const int16_t *d,float dt){
    // +/-4 g, +/-500 degrees/s. Project angular velocity onto the
    // steering axis for both flat and upright grips, then correct drift.
    float x=-d[0]/8192.f,y=d[1]/8192.f,z=d[2]/8192.f;
    float rate=(d[4]*z-d[5]*y)*(PI/(180.f*65.536f));
    dt=minf(dt,.13f);
    bank+=rate*dt;
    float norm=x*x+y*y+z*z;
    if(norm>.63f&&norm<1.46f)bank+=(x-bank)*minf(.6f,dt*4.5f);
    bank=limit(bank,-1,1);
    float a=bank-neutral;
    steering=limit((a-limit(a,-.045f,.045f))*(gyro==2?3.5f:2.25f),-1,1);
}
#ifndef HOST
#include "bmi_config.h"
static uint8_t imuAddr;
static bool imuWrite(uint8_t reg,uint8_t value){
    startI2C();
    bool ok=sendI2C(imuAddr)&&sendI2C(reg)&&sendI2C(value);
    stopI2C();ets_delay_us(460);return ok;
}
static bool imuRead(uint8_t reg,void *dst,int n){
    uint8_t *out=dst;
    startI2C();
    if(!sendI2C(imuAddr)||!sendI2C(reg))goto fail;
    startI2C();
    if(!sendI2C(imuAddr+1))goto fail;
    while(n--){
        high(SDA);unsigned byte=0;
        for(int i=0;i<8;i++){
            ets_delay_us(2);scl();byte=byte*2+level(SDA);low(SCL);ets_delay_us(2);
        }
        *out++=byte;
        if(n)low(SDA);
        ets_delay_us(2);scl();low(SCL);ets_delay_us(2);
    }
    stopI2C();return true;
fail:
    stopI2C();return false;
}
static bool startIMU(void){
    uint8_t id;
    for(imuAddr=0xd0;imuAddr<=0xd2;imuAddr+=2)
        if(imuRead(0,&id,1)&&id==0x24)break;
    if(imuAddr>0xd2||!imuWrite(0x7e,0xb6))return false;
    ets_delay_us(3500);
    if(!imuWrite(0x7c,0)||!imuWrite(0x59,0)||!imuWrite(0x5b,0)||!imuWrite(0x5c,0))return false;
    startI2C();
    bool ok=sendI2C(imuAddr)&&sendI2C(0x5e);
    for(unsigned i=0;ok&&i<sizeof bmiConfig;i++)ok=sendI2C(bmiConfig[i]);
    stopI2C();
    if(!ok||!imuWrite(0x59,1))return false;
    ets_delay_us(30000);
    if(!imuRead(0x21,&id,1)||(id&15)!=1)return false;
    if(!imuWrite(0x40,0xa8)||!imuWrite(0x41,1)||!imuWrite(0x42,0xe8)||
       !imuWrite(0x43,2)||!imuWrite(0x7d,6))return false;
    ets_delay_us(85000);
    return true;
}
#endif
static void gyroMode(int mode){
#ifndef HOST
    if(mode>0&&gyro<=0&&!startIMU())mode=-1;
    if(!mode&&gyro>0)imuWrite(0x7d,0);
#endif
    gyro=mode;neutral=bank=steering=0;
}
