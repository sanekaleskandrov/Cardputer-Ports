// All contacts use the same suspended frame transform as the sprite renderer.
struct FramePose {
    float c,s,h;
    FramePose():c(cosf(chassisAngle())),s(sinf(chassisAngle())),h(frameLift()){}
    float x(float u,float v) const {return run.x+(u-rearU())*c-(v+h)*s;}
    float y(float u,float v) const {return run.y+(u-rearU())*s+(v+h)*c;}
};
struct Contact {
    float gap,x,y;
    int part;
};
static Contact tailGap(){
    FramePose t;
    Contact nearest{100,0,0,0};
    auto consider=[&](Tip p,int part,float radius){
        float u=p.x*.001f,v=p.y*.001f;
        float x=t.x(u,v),road=height(x);
        float gap=t.y(u,v)-radius-road;
        if(gap<nearest.gap)nearest={gap,x,road,part};
    };
    consider(spec().rear,1,.03f);
    if(spec().hasTail&&!(tune().hide&4))for(auto p:spec().tail)consider(p,2,.01f);
    if(!(tune().hide&2))for(auto p:spec().rack)consider(p,3,.01f);
    return nearest;
}
static float backClearance(){
    // The local negative-X contour of DriverTrick*/Body. Its angle follows the
    // moving spine (including lean and tricks), independently of the chassis.
    const auto& driver=bodies[0];
    auto& p=driver.joint[5];
    float roll=rig.poses[driver.pose][5].rot*.001f+rotation(driver,5)+chassisAngle();
    float thick=1+.035f*(int(profile.people[0].weight)-2);
    float c=cosf(roll)*thick,s=sinf(roll)*thick;
    FramePose frame;
    float x=frame.x(p.x,p.y),y=frame.y(p.x,p.y);
    float clearance=100,px=0,py=0;
    constexpr int outline[]={2,3,0,1};
    for(int k=0;k<4;k++){
        auto point=torsoBack[outline[k]];
        float u=x+(point.x*c-point.y*s)*.001f,v=y+(point.x*s+point.y*c)*.001f;
        float gap=v-height(u);
        if(gap<clearance)clearance=gap;
        // Both profiles are piecewise linear. Test the road's interpolation
        // knots as well as the vertices so a narrow ridge cannot pass through.
        if(k&&fabsf(u-px)>.0001f){
            float left=u<px?u:px,right=u<px?px:u;
            for(float q=(floorf(left*2)+1)*.5f;q<right;q+=.5f){
                gap=mix(py,v,(q-px)/(u-px))-height(q);
                if(gap<clearance)clearance=gap;
            }
        }
        px=u;py=v;
    }
    return clearance;
}
static void advanceSparks(){
    for(auto& p:run.sparks)if(p.life>0){
        p.life-=step;p.vy-=gravity*step;
        p.x+=p.vx*step;p.y+=p.vy*step;
        if(p.y<height(p.x))p.life=0;
    }
}
static void sparkBurst(float impact){
    auto& r=run;
    auto random=[&](){
        r.seed=r.seed*1664525u+1013904223u;
        return (r.seed>>16)/65536.f;
    };
    if(r.v<.65f&&impact<.7f)return;
    int count=impact>.7f?7:1+int(random()*r.v*.08f);
    float slope=limit((height(r.scrapeX+.2f)-height(r.scrapeX-.2f))*2.5f,-1.f,1.f);
    while(count--){
        auto& p=r.sparks[r.nextSpark++%20];
        p.x=r.scrapeX;p.y=r.scrapeY+.035f;
        p.vx=r.v*(.15f+.45f*random())-1.6f-6.f*random();
        p.vy=p.vx*slope+1.f+random()*(5.f+impact*.3f);
        p.life=.08f+.16f*random();
    }
}
static void supportTail(bool aid){
    auto& r=run;
    bool was=r.contact;
    auto hit=tailGap();
    r.contact=0;r.scrapeLoad=0;
    if(hit.gap>(was?.018f:.005f))return;
    float slope=limit((height(hit.x+.2f)-height(hit.x-.2f))*2.5f,-1.f,1.f);
    float arm=r.x-hit.x-slope*(r.y-hit.y);
    float impact=limit(slope*r.v-r.vy+arm*r.omega,0.f,12.f);
    float support=mass()*gravity*limit(arm,.1f,3.f);
    float load=r.supportMoment/support;
    if(aid)load=limit(load,0.f,.38f);
    if(r.rear&&arm>.15f&&hit.gap<0&&hit.gap>-.4f){
        // While supported on both wheel and fender the normal reaction cancels
        // further rotation. Continued rearward torque can unload the tire and
        // transfer the pivot onto the fender instead.
        if(load<=1&&r.omega<2.8f){
            for(int i=0;i<2&&hit.gap<0;i++){
                r.pitch-=limit(-hit.gap/arm,0.f,.09f);
                hit=tailGap();
            }
            if(r.omega>0)r.omega=0;
        }else if(!was)r.omega*=.22f;
    }
    if(hit.gap<0){
        r.y-=hit.gap;
        float normal=limit(slope*r.v+arm*r.omega,-11.f,11.f);
        if(r.vy<normal)r.vy=normal;
        if(r.y-height(r.x)-radius(0)>.004f)r.rear=false;
    }
    if(hit.gap>.025f)return;
    r.contact=hit.part;r.scrapeX=hit.x;r.scrapeY=hit.y;
    r.scrapeLoad=r.rear?limit(load+.1f*impact,0.f,.95f):1.f;
    // Tail/Coll, Carrier/Coll and CollRear use PMAlmostIce in this build.
    r.v=limit(r.v-.1f*(gravity*r.scrapeLoad*step+impact*(was?.04f:.25f)),0.f,r.v);
    sparkBurst(was?0:impact);
}

// After separation the bike retains momentum and has its own ground contacts.
// The rider's joint coordinates remain relative to the original impact point.
static void wreckStep(){
    auto& r=run;
    float a=chassisAngle(),s=sinf(a),c=cosf(a),cx=length()*.5f;
    float x=r.x+cx*c,y=r.y+cx*s;
    r.vy-=gravity*step;
    x+=r.v*step;y+=r.vy*step;
    r.omega*=.997f;
    r.pitch+=r.omega*step;
    r.rear=r.front=false;
    for(int i=0;i<2;++i)compress(i,0,0,0);
    resolveHubs();
    r.x=x-cx*cosf(chassisAngle());r.y=y-cx*sinf(chassisAngle());
    window(r.x);
    if(bad)return;
    auto hit=tailGap();
    auto test=[&](float u,float v,float rad){
        float road=height(u),gap=v-road-rad;
        if(gap<hit.gap)hit={gap,u,road,0};
    };
    FramePose t;
    test(r.x,r.y,radius(0));
    test(r.x+wheelBase()*cosf(r.pitch),r.y+wheelBase()*sinf(r.pitch),radius(1));
    float barX=rig.poses[0][4].x*.001f,barY=rig.poses[0][4].y*.001f;
    test(t.x(barX,barY),t.y(barX,barY),.12f);
    r.contact=0;
    if(hit.gap<0){
        r.y-=hit.gap;
        float arm=hit.x-x;
        float k=.13f*sq(length());
        float impulse=limit(-(r.vy+r.omega*arm)/(1+arm*arm/k),0.f,15.f);
        r.vy+=impulse;r.omega=limit(r.omega+impulse*arm/k,-5.f,5.f);
        r.v=limit(r.v-.4f*impulse,0.f,r.v);
        if(hit.part){
            r.contact=hit.part;r.scrapeX=hit.x;r.scrapeY=hit.y;
            sparkBurst(impulse);
        }
    }
    r.v*=.984f;
    r.spin=angle(r.spin-r.wheelSpeed[0]*step);
    r.frontSpin=angle(r.frontSpin-r.wheelSpeed[1]*step);
    for(auto& omega:r.wheelSpeed)omega*=.981f;
    r.camY=mix(r.camY,.5f*(r.y+r.fallY),.075f);
}
