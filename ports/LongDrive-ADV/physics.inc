// One metre per world unit. Distant sleepers keep their own origin so a
// round trip to the finish cannot round off the position of a dropped part.
float height(const Body& b){
    auto& h=hull(b.id);
    if(h.material||!b.roll)return h.height*.01f;
    return (h.height*fabsf(cosf(b.roll))+h.length*fabsf(sinf(b.roll)))*.01f;
}
float radius(int id){return hull(id).radius*.01f;}
float restitution(int id){
    int m=hull(id).material;
    return m==2?.76f:m?.46f:mass(id)>10?.13f:.26f;
}
int usable(int id){return id>=firstSupply?liquid(id):id?functions[id-1]:Count;}
Body* place(int id,float x,float z,float yaw){
    for(auto& b:bodies)if(!b.id){
        b={id,s.base,x,hull(id).height*.01f,z,0,0,0,yaw,0,0};return &b;
    }
    return nullptr;
}
Body* nearestBody(){
    Body* picked=nullptr;float best=10;
    for(auto& b:bodies)if(b.id&&b.y<2.35f){
        float d=dist2(b.x,b.localZ());
        if(d>=3)continue;
        // Prefer the object under the reticle over a closer one behind us.
        float along=(b.x-X())*sinf(s.look)+(b.localZ()-Z())*cosf(s.look);
        d+=2*(1-along/sqrtf(d+.001f));
        if(d<best){best=d;picked=&b;}
    }
    return picked;
}
bool nearLoose(){return loose()&&dist2(looseX(),siteZ+5)<3;}
bool stash(int id){
    int t=liquid(id);
    if(t<0)return false;
    if(s.bag[t]>=20){say(tr("НЕТ МЕСТА","BAG FULL"));return false;}
    if(id>=512){
        if(!amount(id)||partial[t]){say(tr("ПОЛОЖИ В БАГАЖНИК","USE CARGO SLOT"));return false;}
        partial[t]=amount(id);
    }
    s.bag[t]++;say(itemName(t));sound(14);return true;
}
void grab(bool hand){
    int id=0,bit=0;
    auto b=nearestBody();
    if(b)id=b->id;
    else if(nearLoose()){id=loose();bit=1024;}
    else{
        int i=closest();if(i<0)return;
        id=firstSupply+itemAt(i);bit=1<<i;
    }
    if(!hand&&id>=firstSupply&&id<512){
        if(!stash(id))return;
    }else{
        s.held=id;s.turn=b?b->yaw-s.look:0;sound(7);
    }
    if(b)b->id=0;else site->taken|=bit;
}
float power(){return clamp((charge-.22f)/1.2f,0.f,1.f);}
void release(){
    float dx=sinf(s.look),dz=cosf(s.look);
    float reach=.68f+radius(s.held);
    auto b=place(s.held,s.px+dx*reach+dz*.17f,s.pz+dz*reach-dx*.17f,s.look+s.turn);
    if(!b){say(tr("12 ПРЕДМЕТОВ НА ЗЕМЛЕ","12 OBJECTS ON GROUND"));return;}
    float k=power(),speed=charge<.22f?0:(4+18*k)/sqrtf(1+max(0.f,mass(s.held)-1)*.055f);
    float angle=.16f-tilt*.015f;
    b->y=max(b->y,1.3f-tilt*.014f);
    b->vx=dx*speed*cosf(angle);b->vz=dz*speed*cosf(angle);b->vy=speed*sinf(angle);
    b->spin=-speed*.64f;s.held=0;sound(7);
}
void kick(){
    auto b=nearestBody();
    if(!b){
        bool prop=nearLoose();int i=closest();if(i<0&&!prop)return;
        b=prop?place(loose(),looseX(),siteZ+5,1.2f):place(firstSupply+itemAt(i),lootX(i),lootZ(i),1.1f);
        if(!b)return;
        site->taken|=prop?1024:1<<i;
    }
    float speed=10/sqrtf(.6f+mass(b->id));
    b->vx=speed*sinf(s.look);b->vz=speed*cosf(s.look);
    b->vy=speed*.31f;b->spin=-speed;sound(9);
}
float payload(){
    float kg=mass(s.held);
    for(int id:s.cargo)kg+=mass(id);
    for(int i=0;i<Count;i++)if(s.bag[i])kg+=mass(bagID(i))+(s.bag[i]-1)*mass(firstSupply+i);
    return kg;
}
void impact(float v){
    if(v>3&&!fx.size)sound(9);
}
// Resolve a normal impulse on two finite masses, or one moving solid.
void contact(Body& a,Body* b,float nx,float ny,float nz,float overlap,float surface=0){
    float share=b?mass(b->id)/(mass(a.id)+mass(b->id)):1;
    float v=a.vx*nx+a.vy*ny+a.vz*nz-surface;
    if(b)v-=b->vx*nx+b->vy*ny+b->vz*nz;
    float bounce=b?max(restitution(a.id),restitution(b->id)):restitution(a.id);
    float impulse=v<0?-v*(1+(v<-.65f?bounce:0)):0;
    auto push=[&](Body& p,float fraction){
        p.x+=nx*overlap*fraction;p.y+=ny*overlap*fraction;p.z+=nz*overlap*fraction;
        p.vx+=nx*impulse*fraction;p.vy+=ny*impulse*fraction;p.vz+=nz*impulse*fraction;
        if(!ny&&impulse>1)p.spin=clamp(p.spin+impulse*fraction,-18.f,18.f);
    };
    push(a,share);if(b)push(*b,share-1);
    impact(-v);
}
void pairContact(Body& a,Body& b){
    float x=a.x-b.x,z=a.localZ()-b.localZ(),r=radius(a.id)+radius(b.id);
    float d=x*x+z*z;if(d>=r*r)return;
    float dy=a.y-b.y,h=height(a)+height(b)-fabsf(dy);if(h<=0)return;
    d=sqrtf(d);
    if(h<r-d)contact(a,&b,0,dy>0?1:-1,0,h);
    else contact(a,&b,d?x/d:1,0,d?z/d:0,r-d);
}
void solid(Body& b,float x,float z,float halfWidth,float front,float rear,
           float top,float si,float co,float speed,float dt){
    float dx=b.x-x,dz=b.localZ()-z,r=radius(b.id);
    float u=dx*co-dz*si,w=dx*si+dz*co;
    float sideGap=halfWidth+r-fabsf(u),frontGap=front+r-w,rearGap=rear+r+w;
    float foot=b.y-height(b);
    if(sideGap<=0||frontGap<=0||rearGap<=0||foot>top)return;
    if(foot>=top-.035f+min(0.f,b.vy*dt)){
        contact(b,nullptr,0,1,0,top-foot);
        b.vx=approach(b.vx,si*speed,dt*5);b.vz=approach(b.vz,co*speed,dt*5);
    }else if(sideGap<min(frontGap,rearGap)){
        float sign=u<0?-1:1;
        contact(b,nullptr,sign*co,0,-sign*si,sideGap);
    }else{
        float sign=frontGap<rearGap?1:-1;
        contact(b,nullptr,sign*si,0,sign*co,min(frontGap,rearGap),speed*sign);
        if(speed*sign>1){
            b.vy=max(b.vy,min(6.f,fabsf(speed)*.27f));
            s.v*=1-min(.4f,mass(b.id)/chassis[s.vehicle].kg);
        }
    }
}
void ground(Body& b,float dt){
    float h=height(b);if(b.y>h)return;
    b.y=h;impact(-b.vy);
    b.vy=b.vy<-.74f?-b.vy*restitution(b.id):max(0.f,b.vy);
    bool rolling=hull(b.id).material;
    float drag=(rolling?.67f:5.7f)*(fabsf(b.x-road(b.localZ()))>4.2f?1.8f:1)*dt;
    float speed=sqrtf(b.vx*b.vx+b.vz*b.vz);
    if(speed>0){
        float k=max(0.f,1-drag/speed);b.vx*=k;b.vz*=k;
    }
    if(rolling){
        if(speed>.05f)b.yaw=atan2f(b.vx,b.vz);
        b.spin=-speed/h;
    }else{
        b.spin=approach(b.spin,0,dt*24);
        if(!b.spin)b.roll=approach(b.roll,roundf(b.roll/(PI*.5f))*PI*.5f,dt*5);
    }
}
// Static pickups consume a simulation slot only when something hits them.
void wakeLoot(float x,float z,float r){
    if(fabsf(z-siteZ)>6+r)return;
    for(int i=0;i<=10;i++)if(!(site->taken&(1<<i))){
        float u=i==10?looseX():lootX(i),v=i==10?siteZ+5:lootZ(i);
        int id=i==10?loose():firstSupply+itemAt(i);
        if(sq(x-u)+sq(z-v)<sq(r+radius(id))&&place(id,u,v,1.1f))
            site->taken|=1<<i;
    }
}
void physicsStep(float dt){
    const auto& c=chassis[s.vehicle];
    float si=sinf(s.angle),co=cosf(s.angle);
    if(fabsf(s.v)>.1f&&fabsf(s.z-siteZ)<18){
        float reach=(s.v>0?c.front:-c.rear)*.01f;
        wakeLoot(s.x+si*reach,s.z+co*reach,c.width*.01f);
    }
    for(auto& b:bodies)if(b.id&&fabsf(b.localZ()-Z())<120){
        b.vy-=9.81f*dt;b.x+=b.vx*dt;b.y+=b.vy*dt;b.z+=b.vz*dt;
        b.roll+=b.spin*dt;
        if(fabsf(b.roll)>2*PI)b.roll-=roundf(b.roll/(2*PI))*2*PI;
        float z=b.localZ();
        if(fabsf(z-s.z)<13)
            solid(b,s.x,s.z,c.width*.01f,c.front*.01f,c.rear*.01f,c.height*.01f,si,co,s.v,dt);
        if(fabsf(z-siteZ)<8){
            solid(b,siteX,siteZ,3.8f,4,4,3.4f,0,1,0,dt);
            if(b.y<1.1f&&sq(b.vx)+sq(b.vz)+sq(b.vy)>1)wakeLoot(b.x,z,radius(b.id));
        }
        float pole=roundf((z-12)/40)*40+12;
        if(fabsf(z-pole)<2)solid(b,road(pole)-6,pole,.13f,.13f,.13f,10,0,1,0,dt);
        if(!s.inside&&b.y<1.6f){
            float dx=b.x-s.px,dz=z-s.pz,r=radius(b.id)+.23f;
            float d=dx*dx+dz*dz;
            if(d<r*r&&d>.0001f){
                d=sqrtf(d);
                float push=min(4.f,(r-d)/dt)*6/(6+mass(b.id));
                contact(b,nullptr,dx/d,0,dz/d,r-d,push);
            }
        }
        ground(b,dt);
    }
    for(auto& a:bodies)if(a.id&&fabsf(a.localZ()-Z())<120){
        for(Body* b=bodies;b<&a;b++)if(b->id){
            pairContact(a,*b);b->y=max(b->y,height(*b));
        }
        a.y=max(a.y,height(a));
    }
}
void physics(float dt){
    float fastest=0;
    for(auto& b:bodies)if(b.id&&fabsf(b.localZ()-Z())<120)
        fastest=max(fastest,sq(b.vx)+sq(b.vy)+sq(b.vz));
    // Extra contact steps only during fast flights, even on a slow LCD frame.
    int n=clamp(1+int(sqrtf(fastest)*dt*10),1,8);
    for(int i=0;i<n;i++)physicsStep(dt/n);
}
// Separating axes of the vehicle and an axis-aligned obstacle. A side
// scrape retains tangential speed; only normal impact damages the car.
void obstacle(float x,float z,float w,float l,float si,float co){
    auto& c=chassis[s.vehicle];
    float half=(c.front+c.rear)*.005f,offset=(c.front-c.rear)*.005f,r=c.width*.01f;
    float dx=s.x+offset*si-x,dz=s.z+offset*co-z;
    if(fabsf(dx)>half+r+w||fabsf(dz)>half+r+l)return;
    float gap=100,nx=0,nz=0;
    auto axis=[&](float a,float b,float extent){
        float proj=a*dx+b*dz,d=extent-fabsf(proj);
        if(d<gap){gap=d;nx=proj<0?-a:a;nz=proj<0?-b:b;}
    };
    float u=fabsf(si),v=fabsf(co);
    axis(1,0,w+r*v+half*u);axis(0,1,l+r*u+half*v);
    axis(si,co,half+w*u+l*v);axis(co,-si,r+w*v+l*u);
    if(gap<=0)return;
    s.x+=nx*gap;s.z+=nz*gap;
    float along=si*nx+co*nz,across=co*nx-si*nz;
    float hit=-(s.v*along+lateral*across);
    if(hit<=0)return;
    s.v+=1.23f*hit*along;lateral+=1.23f*hit*across;
    if(hit<1.5f)return;
    s.condition=max(0.f,s.condition-hit*.88f);s.health-=hit*.53f;damage=.5f;sound(9);
    if(hit>29&&(s.installed&1)){
        auto b=place(firstSupply+Spare,s.x-1.6f*co,s.z+1.6f*si,s.angle);
        if(b){
            b->vx=nx*4-co*5;b->vz=nz*4+si*5;b->vy=4;b->spin=12;
            s.installed&=~1;
        }
    }
}
void moveCar(float dt,float length,bool dirt){
    float speed=fabsf(s.v);
    float turn=dt*steer*s.v/(length+speed*.86f+speed*speed*.027f);
    // Keep velocity in world space while the chassis turns, then let
    // the tyres remove sideways speed up to the available grip.
    float cs=cosf(turn),sn=sinf(turn),old=s.v;
    s.v=old*cs+lateral*sn;
    lateral=approach(lateral*cs-old*sn,0,dt*(dirt?3.7f:8.8f)*(s.brake?.42f:1));
    if(fabsf(lateral)>2.8f&&!fx.size)sound(3);
    s.angle+=turn;
    float si=sinf(s.angle),co=cosf(s.angle);
    s.x+=dt*(s.v*si+lateral*co);s.z+=dt*(s.v*co-lateral*si);
    float pole=roundf((s.z-12)/40)*40+12;
    obstacle(road(pole)-6,pole,.13f,.13f,si,co);
    obstacle(siteX,siteZ,3.8f,4,si,co);
}
void walkAroundCar(){
    auto& c=chassis[s.vehicle];
    float dx=s.px-s.x,dz=s.pz-s.z;
    float si=sinf(s.angle),co=cosf(s.angle);
    float u=dx*co-dz*si,w=dx*si+dz*co;
    float side=c.width*.01f+.18f-fabsf(u);
    float front=c.front*.01f+.18f-w,rear=c.rear*.01f+.18f+w;
    if(min(side,min(front,rear))<=0)return;
    if(side<min(front,rear)){
        float d=u<0?-side:side;s.px+=co*d;s.pz-=si*d;
    }else{
        float d=front<rear?front:-rear;s.px+=si*d;s.pz+=co*d;
    }
}
