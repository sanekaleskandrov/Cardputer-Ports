struct Icons {
    u8 digit[12][70],star[121],pad;
    u16 blip[9][100],rim[23*23];
} icons;
u16 extraBlips[8][100];
u16 mapColors[256];
struct Gun {u16 range,clip,damage,pic[22*22];} gun;
constexpr int maxVehicleHP=2000,trafficHP=320;
int weapon=346,shownGun=-1,rounds[28],vehicleHP=maxVehicleHP;
unsigned damageMask,paintJob;
struct Fragment{unsigned parts;float start,x,y,z,yaw,side,along;} wreck;
struct Trim {char magic[4];float lamps[2][3];u8 colors[4][2][3],layer[800];};
const Trim& trim(const Vehicle& v){return *reinterpret_cast<const Trim*>(v.mesh+10624);}
void repaint(){
    auto& t=trim(active);
    auto m=reinterpret_cast<u16*>(active.mesh);
    if(memcmp(t.magic,"CAR5",4)||m[1]>800||4+6*m[0]+8*m[1]>10624){fault="UPDATE DAMAGE.BIN";return;}
    auto tri=m+2+3*m[0];
    for(int i=0;i<m[1];i++){
        int tag=t.layer[i],layer=tag>>6;
        if(layer!=1&&layer!=2)continue;
        auto c=t.colors[paintJob][layer-1];
        auto shade=[&](int k){return min(255,c[k]*(tag&63)/48);};
        tri[4*i+3]=rgb(shade(0),shade(1),shade(2));
    }
}
bool readPanels(Vehicle& v,unsigned mask){
    u32 offset=0;
    if(v.id<400||v.id>611||
       (mask&&!readAt(damageFile,((v.id-400)*16+1)*4,&offset,4))){fault="DAMAGE INDEX";return false;}
    if(!readAt(offset?damageFile:cars,offset?offset:(v.id-400)*12288+80,v.mesh,sizeof v.mesh)||
       memcmp(trim(v).magic,"CAR5",4)){
        fault="DAMAGE MESH";return false;
    }
    return true;
}
void panelDamage(unsigned mask){
    if(!mask)wreck={};
    if(mask==damageMask||!active.id)return;
    if(bool(mask)!=bool(damageMask)&&!readPanels(active,mask))return;
    damageMask=mask;
    if(paintJob)repaint();
}
unsigned hitZone(float x,float y,float a){
    float lateral=x*cosf(a)-y*sinf(a),length=x*sinf(a)+y*cosf(a);
    if(fabsf(lateral)>.65f*fabsf(length))
        return (lateral<0?4u:8u)<<(length<-.25f?2:0);
    return length<0?2:1;
}
unsigned bend(unsigned mask,unsigned part,float speed){
    if(part==1&&((mask&1)||speed>19))part|=64;
    if(part&64&&((mask&64)||speed>29))part|=256;
    if(part==2&&((mask&2)||speed>19))part|=128;
    if(part==4&&speed>18)part|=512;
    if(part==8&&speed>18)part|=1024;
    return mask|part|((mask&part)<<16);
}
void strike(unsigned part,float velocity){
    unsigned next=bend(damageMask,part,velocity);
    unsigned off=(next^damageMask)>>16;
    panelDamage(next);
    if(off){
        float side=part&(4|16)?-1:part&(8|32)?1:0;
        wreck={off,timeGame,carX,carY,carZ,heading,side,part==1?1.f:part==2?-1.f:0.f};
    }
}
struct Motor {float wheel,slide,throttle,shift,rev,pitch,roll,pitchRate,rollRate;int gear;
    float grade,hop,spin;} motorState;
struct Bike {
    u16 id;u8 style,lean,up,down;u16 damping;u8 steer;int8_t front,rear,seat,height;
};
constexpr Bike bikes[]={
#include "bikes.inc"
};
const Bike& bikeSpec(){
    for(auto& bike:bikes)if(active.id==bike.id)return bike;
    return bikes[1];
}
bool gunType(int id){return (id>=346&&id<=358&&id!=354)||id==362||id==372;}
void equip(int id){
    if(shownGun==id)return;
    if(!readAt(atlas,4096+(id?id-345:0)*1024,&gun,sizeof gun)){fault="HUD.BIN";return;}
    shownGun=id;
}
void giveGun(int model,int count){
    if(!gunType(model))model=346;
    weapon=model;armed=true;
    ammo=rounds[model-345]=min(9999,rounds[model-345]+count);
}
void cycle(int dir){
    int i=armed?weapon-345:0;
    do{i=(i+dir+28)%28;}while(i&&!rounds[i]);
    armed=i!=0;
    if(armed){weapon=i+345;ammo=rounds[i];}
}
