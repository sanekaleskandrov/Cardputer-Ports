// Dimensions from undamaged exterior meshes, including bikes. SAT checks both
// pairs of local axes; a car crossing the road has a different footprint.
constexpr u8 hulls[][2]={
#include "hulls.inc"
};
struct Body{
    float x,y,z,s,c,w,l;
    Body(float x,float y,float z,float a,int id):x(x),y(y),z(z),s(sinf(a)),c(cosf(a)){
        auto d=hulls[clamp(id-400,0,211)];
        w=d[0]*.05f;l=d[1]*.05f;
    }
    Body(const People& p):Body(p.x,p.y,p.z,p.angle,p.model){}
    // Project the other hull onto our axes and use the centre of the
    // overlap interval. A glancing impact can miss the centre of a door.
    unsigned contact(const Body& b)const{
        float u=b.x-x,v=b.y-y,side=u*c-v*s,along=u*s+v*c;
        float a=fabsf(s*b.s+c*b.c),d=fabsf(s*b.c-c*b.s);
        float sw=b.w*a+b.l*d,sl=b.l*a+b.w*d;
        float f=.5f*(max(-l,along-sl)+min(l,along+sl));
        if(w+sw-fabsf(side)<l+sl-fabsf(along))
            return (side<0?4u:8u)<<(f<-.25f?2:0);
        return along<0?2:1;
    }
    bool touches(const Body& b)const{
        float u=b.x-x,v=b.y-y;
        if(fabsf(b.z-z)>1.85f||fabsf(u)>l+w+b.l+b.w||fabsf(v)>l+w+b.l+b.w)return false;
        float a=fabsf(s*b.s+c*b.c),d=fabsf(s*b.c-c*b.s);
        return fabsf(u*c-v*s)<w+b.w*a+b.l*d&&fabsf(u*s+v*c)<l+b.l*a+b.w*d&&
               fabsf(u*b.c-v*b.s)<b.w+w*a+l*d&&fabsf(u*b.s+v*b.c)<b.l+l*a+w*d;
    }
};
constexpr int trafficCount=5;
struct Driver {float nodeX,nodeY,velocity,wait;int lane;bool twoLanes;float resumeX,resumeY,remaining;} drivers[trafficCount];
void hitCar(People& p){
    Body player(px,py,pz,yaw,active.id),other(p);
    float v=fabsf(speed);
    if(v>=6&&!active.kind){
        p.dents=bend(p.dents,other.contact(player),v);
        p.hp=max(1,p.hp-int(v*v*.21f));
    }
    if(v>3)impact(v,player.contact(other));
    speed*=-.12f;
    if(v>10)damage(int(v*.5f));
}
unsigned parkedHit(const Body& car){
    for(int i=0;i<objectCount;i++){
        auto& o=nearby[i];
        if(o.kind<400||got(o.id)||fabsf(car.x-o.x*.125f)>12||fabsf(car.y-o.y*.125f)>12)continue;
        Body parked(o.x*.125f,o.y*.125f,o.z*.125f,-deg*o.amount,o.kind);
        if(car.touches(parked))return car.contact(parked);
    }
    return false;
}
bool trafficHit(float x,float y){
    Body player(x,y,pz+jump,yaw,active.id);
    for(auto& p:crowd)if(p.hp&&p.vehicle&&range(p.x,p.y)<sq(player.l+player.w+6)){
        if(!player.touches(Body(p)))continue;
        if((x-px)*(p.x-px)+(y-py)*(p.y-py)<0&&Body(px,py,pz,yaw,active.id).touches(Body(p)))continue;
        hitCar(p);return true;
    }
    auto part=parkedHit(player);
    if(part&&!parkedHit(Body(px,py,pz+jump,heading,active.id))){
        if(fabsf(speed)>3)impact(fabsf(speed),part);
        speed*=-.12f;return true;
    }
    return false;
}
bool occupied(const Body& car,const People* self){
    if(active.id&&active.kind<3&&car.touches(Body(carX,carY,carZ+jump*driving,heading,active.id)))return true;
    if(!driving&&fabsf(car.z-pz)<1.9f&&range(car.x,car.y)<sq(car.l+.55f))return true;
    for(int k=0;k<trafficCount;k++){
        auto& p=crowd[k];
        if(&p!=self&&p.vehicle&&p.hp&&car.touches(Body(p)))return true;
    }
    return parkedHit(car);
}
// Keep the centreline endpoint separately: lane offsets must not disconnect
// neighbouring edges. One-way lanes straddle the axis; two-way traffic keeps right.
bool lane(People& p,Driver& d,const Cell& c,const u8* r,int start,bool spawn){
    int lanes=r[7]?r[7]:5;
    int count=(lanes>>(start?2:0))&3,opposite=(lanes>>(start?0:2))&3;
    if(!count)return false;
    d.twoLanes=count==2;
    float x=X+int(c.id%N)*S+24+(r[start]-128)*.5f,y=Y+int(c.id/N)*S+24+(r[start+1]-128)*.5f;
    float dx=(r[3-start]-r[start])*.5f,dy=(r[4-start]-r[1+start])*.5f;
    float len=sqrtf(dx*dx+dy*dy);
    if(len<1)return false;
    float offset=((d.lane%count)+.5f-(opposite?0:count*.5f))*3.35f;
    float u=dy/len*offset,v=-dx/len*offset;
    if(spawn){
        p.x=x+u;p.y=y+v;
        p.z=surface(p.x,p.y,c.base+c.step*r[2+start]);
        if(fabsf(p.z-(c.base+c.step*r[2+start]))>1.65f)return false;
    }
    d.nodeX=x+dx;d.nodeY=y+dy;
    dx=d.nodeX+u-p.x;dy=d.nodeY+v-p.y;
    p.limit=sqrtf(dx*dx+dy*dy);
    if(p.limit<.5f)return false;
    p.dx=dx/p.limit;p.dy=dy/p.limit;
    if(spawn)p.angle=atan2f(dx,dy);
    return true;
}
bool junction(People& p,Driver& d){
    float best=-.8f;const u8* pick=nullptr;const Cell* block=nullptr;int start=0;
    for(auto& c:cells)for(unsigned j=0;j<c.lines;j++){
        auto r=c.roads[j];if(!r[6])continue;
        for(int k:{0,3}){
            if(r[7]&&!((r[7]>>(k?2:0))&3))continue;
            float x=X+int(c.id%N)*S+24+(r[k]-128)*.5f,y=Y+int(c.id/N)*S+24+(r[k+1]-128)*.5f;
            if(sq(d.nodeX-x)+sq(d.nodeY-y)>.6f||fabsf(p.z-c.base-c.step*r[k+2])>2)continue;
            float dx=r[3-k]-r[k],dy=r[4-k]-r[k+1];
            float score=(dx*p.dx+dy*p.dy)/max(1.f,sqrtf(dx*dx+dy*dy));
            if(score>best){best=score;pick=r;block=&c;start=k;}
        }
    }
    return pick&&lane(p,d,*block,pick,start,false);
}
// A lane change is allowed only if both the flank and the lane ahead
// are clear on the same road level. Never overtake into oncoming traffic.
bool shiftLane(People& p,Driver& d){
    if(!d.twoLanes||p.limit<11)return false;
    float side=d.lane?-3.35f:3.35f;
    for(int i=-1;i<=3;i++){
        float u=p.x+p.dy*side+p.dx*i*3,v=p.y-p.dx*side+p.dy*i*3;
        if(fabsf(surface(u,v,p.z)-p.z)>1.1f||occupied(Body(u,v,p.z,p.angle,p.model),&p))return false;
    }
    d.resumeX=p.dx;d.resumeY=p.dy;d.remaining=p.limit-8;
    float dx=p.dx*8+p.dy*side,dy=p.dy*8-p.dx*side;
    p.limit=sqrtf(dx*dx+dy*dy);p.dx=dx/p.limit;p.dy=dy/p.limit;d.lane^=1;
    d.twoLanes=false;return true;
}
void driveTraffic(People& p,int k,float dt){
    auto& d=drivers[k];
    if(driving&&active.kind<3&&fabsf(speed)>3&&range(p.x,p.y)<64&&
       Body(px,py,pz+jump,yaw,active.id).touches(Body(p)))hitCar(p);
    if(p.hp<=1)return;
    if(p.limit<.03f){
        if(d.remaining>0){p.dx=d.resumeX;p.dy=d.resumeY;p.limit=d.remaining;d.remaining=0;}
        else if(!junction(p,d)){p.hp=0;return;}
    }
    float desired=7.5f+k*.7f;
    // Brake in advance of a slower car, including at a junction.
    Body probe(p);
    float gap=1.2f+.55f*d.velocity+(d.twoLanes&&d.velocity>4?7.f:0.f);
    probe.x+=p.dx*gap*.5f;probe.y+=p.dy*gap*.5f;probe.l+=gap*.5f;
    if(occupied(probe,&p)){
        desired=0;
        if(d.velocity>4&&shiftLane(p,d))desired=5;
    }
    d.velocity+=clamp(desired-d.velocity,-10*dt,3*dt);
    float left=min(d.velocity*dt,p.limit);
    bool moved=false;
    while(left>.0001f){
        float step=min(left,.28f),x=p.x+p.dx*step,y=p.y+p.dy*step;
        float h=surface(x,y,p.z),angle=p.angle+clamp(p.dx*cosf(p.angle)-p.dy*sinf(p.angle),-step*.5f,step*.5f);
        if(fabsf(h-p.z)>1.2f||occupied(Body(x,y,h,angle,p.model),&p)){d.velocity=0;break;}
        p.x=x;p.y=y;p.z=h;p.angle=angle;p.limit-=step;left-=step;moved=true;
    }
    d.wait=moved?0:d.wait+dt;
    // Back out of a blocked junction when the player is nose-to-nose.
    if(d.wait>.65f&&d.wait<2.6f&&range(p.x,p.y)<81&&
       (px-p.x)*p.dx+(py-p.y)*p.dy>0&&fabsf(p.z-pz)<2){
        float step=min(dt*2.7f,.28f),x=p.x-step*p.dx,y=p.y-step*p.dy;
        float h=surface(x,y,p.z);
        if(fabsf(h-p.z)<1.1f&&!occupied(Body(x,y,h,p.angle,p.model),&p)){
            p.x=x;p.y=y;p.z=h;p.limit+=step;
        }
    }
    if(d.wait>5&&range(p.x,p.y)>sq(20))p.hp=0;
}
