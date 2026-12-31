// The last 16 bytes of every FAT sector belong to the write guard.
// Store distance as absolute 1/64 m ticks, never as a float at 5000 km.
struct Legacy{u32 tag,serial;State data;u32 sum;};
struct __attribute__((packed)) Pose{
    float x;
    int z;
    u16 id,y;
    int8_t yaw,roll,vx,vy,vz,spin;
};
struct Save{
    u32 tag,serial;
    Core data;
    struct Visit{int16_t id;u16 flags;} visits[28];
    u16 held,cargo[12];
    float turn;
    Pose poses[12];
    u16 remainder[3];
    int16_t slip;
    u32 sum;
};
static_assert(sizeof(Legacy)==388&&sizeof(Pose)==18&&sizeof(Save)<=496);
int8_t quant(float v){return int8_t(clamp(int(roundf(v)),-127,127));}
int8_t angleByte(float a){return quant((a-roundf(a/(2*PI))*(2*PI))*(127/PI));}
void packCore(const State& state,Save& a){
    a.data=state;a.held=state.held;a.turn=state.turn;
    memcpy(a.cargo,state.cargo,sizeof a.cargo);
    for(int i=0;i<28;i++){
        auto& v=state.visited[i];
        a.visits[i]={int16_t(v.id),u16(v.taken|(v.dead<<15))};
    }
}
void packState(Save& a){
    packCore(s,a);
    memcpy(a.remainder,partial,sizeof partial);
    a.slip=int16_t(clamp(int(lateral*512),-32767,32767));
    for(int i=0;i<12;i++){
        auto& b=bodies[i];if(!b.id)continue;
        a.poses[i]={b.x,b.origin*64+int(roundf(b.z*64)),u16(b.id),u16(clamp(int(b.y*128+.5f),0,65535)),
            angleByte(b.yaw),angleByte(b.roll),quant(b.vx*2),quant(b.vy*2),quant(b.vz*2),quant(b.spin*4)};
    }
}
void upgrade(const Legacy& old,Save& a){
    a={};a.tag=old.tag^0x70000000u;a.serial=old.serial;
    auto& d=old.data;packCore(d,a);
    if(d.dropped&&d.dropped<=cargoCount){
        auto& p=a.poses[0];p.id=d.dropped;p.x=d.dropX;p.z=d.base*64+int(roundf(d.dropZ*64));
        p.y=hull(p.id).height*128/100;p.yaw=angleByte(d.turn);
    }
}
void unpackState(const Save& a){
    s={};static_cast<Core&>(s)=a.data;s.held=a.held;s.turn=a.turn;
    memcpy(s.cargo,a.cargo,sizeof s.cargo);
    memcpy(partial,a.remainder,sizeof partial);
    lateral=a.slip/512.f;
    for(int i=0;i<28;i++){
        auto v=a.visits[i];s.visited[i]={v.id,u16(v.flags&32767),u8(v.flags>>15),0};
    }
    for(int i=0;i<12;i++){
        auto& p=a.poses[i];int origin=p.z/64;
        bodies[i]={p.id,origin,p.x,p.y/128.f,(p.z%64)/64.f,p.vx*.5f,p.vy*.5f,p.vz*.5f,
                   p.yaw*(PI/127),p.roll*(PI/127),p.spin*.25f};
    }
    charge=-1;
}
