// Height is in 0.03-unit steps, with a default of -2. Frequency is indexed
// in half-Hz steps from 3.5; slot 12 is the 12 Hz bicycle factory spring.
static int suspensionIndex(bool freq,int i){
    auto& d=spec();
    int code=suspensionCode(tune());
    if(code>=0){
        if(freq)return limit(code/(i?13:1)%13,int(d.minHz2)-7,d.hz==12?12:11);
        return limit(code/(13*13*(i?19:1))%19-12,int(d.height[i]),int(d.height[i+2]));
    }
    int saved=freq?tune().softness:tune().rideHeight;
    if(!freq)return saved==2?-2:rnd(mix(-2.f,d.height[i+(saved>2?2:0)],abs(saved-2)*.5f));
    if(saved==2)return d.hz==12?12:d.hz*2-7;
    return saved<2?(saved?8:11):(saved==3?3:d.minHz2-7);
}
static void tuneSuspension(bool freq,int i,int d){
    int low=freq?spec().minHz2-7:spec().height[i];
    int high=freq?(spec().hz==12?12:11):spec().height[i+2];
    int f[]={suspensionIndex(true,0),suspensionIndex(true,1)};
    int h[]={suspensionIndex(false,0),suspensionIndex(false,1)};
    int& k=freq?f[i]:h[i];
    k=low+wrap(k-low+d,high-low+1);
    int code=suspensionOffset+f[0]+13*(f[1]+13*(h[0]+12+19*(h[1]+12)));
    tune().softness=code>>8;tune().rideHeight=code&255;
}
static float springHz(int i){
    int k=suspensionIndex(true,i);
    return k==12?12.f:(k+7)*.5f;
}
static float springLift(int i){return .03f*suspensionIndex(false,i);}
static float frameInertia(){return chassisKg*spec().inertia*.0001f;}
static float wheelBase(){return run.base;}
static float chassisAngle(){return run.pitch-run.axleTilt;}
static float frameLift(){return -run.shock[0].hub.y;}
static float rearU(){return run.shock[0].hub.x;}
static Hub pivot(){return {spec().pivot.x*.001f,spec().pivot.y*.001f};}
static float armLength2(){
    auto p=pivot();
    return sq(p.x-axle(0))+sq(p.y-axle(1));
}
static float armAngle(Hub hub){
    auto p=pivot();
    return atan2f(p.y-hub.y,p.x-hub.x)-atan2f(p.y-axle(1),p.x-axle(0));
}
static void configure(Shock& s,int i){
    s.baseHz=springHz(i);
    float angle=shocks[profile.model][i][2]*(pi/180);
    s.axisX=i?cosf(angle):0.f;s.axisY=i?sinf(angle):1.f;
    // CarSuspension moves the joint anchor along the line to its end point.
    float dx=i?spec().forkEnd.x*.001f-axle(3):0;
    float dy=i?spec().forkEnd.y*.001f-axle(4):.8f;
    float scale=springLift(i)/sqrtf(dx*dx+dy*dy);
    s.restX=axle(i*3)-dx*scale;s.restY=axle(i*3+1)-dy*scale;
}
static Hub locate(const Shock& s,int i){
    float y=s.restY+s.axisY*s.travel;
    if(i)return {s.restX+s.axisX*s.travel,y};
    // Two HingeJoint2D connections on ShockRear: one at the frame pivot,
    // the other at the hub. Constrain the hub to the swingarm's arc.
    auto p=pivot();
    float l2=armLength2();
    float bound=.98f*sqrtf(l2);
    y=limit(y,p.y-bound,p.y+bound);
    return {p.x-sqrtf(l2-sq(y-p.y)),y};
}
static Hub menuHub(int i){
    Shock s{};
    configure(s,i);
    return locate(s,i);
}
static void resolveHubs(){
    for(int i=0;i<2;++i)run.shock[i].hub=locate(run.shock[i],i);
    auto a=run.shock[0].hub,b=run.shock[1].hub;
    run.axleTilt=atan2f(b.y-a.y,b.x-a.x);
    run.base=sqrtf(sq(b.x-a.x)+sq(b.y-a.y));
}
static float frequency(const Shock& s,int i,bool grounded){
    if(!grounded||!spec().progressive)return s.baseHz;
    float dx=(i?spec().forkEnd.x*.001f:axle(0))-s.hub.x;
    float dy=(i?spec().forkEnd.y*.001f:axle(1)+.8f)-s.hub.y;
    return s.baseHz*limit(1+2*(.8f-sqrtf(dx*dx+dy*dy)),.5f,10.f);
}
static float springMass(int i){
    auto& s=run.shock[i];
    float arm=(s.restX-spec().center*.01f)*s.axisY-(s.restY+1)*s.axisX;
    return 1/(1/hubKg+1/chassisKg+sq(arm)/frameInertia());
}
static void compress(int i,float impact,float load,float along){
    auto& s=run.shock[i];
    bool grounded=i?run.front:run.rear;
    s.frequency=frequency(s,i,grounded);
    float w=2*pi*s.frequency,mu=springMass(i);
    float k=mu*w*w,damping=2*mu*w*shocks[profile.model][i][1]*.01f;
    // The tire carries a share of the sprung body when grounded. In flight
    // it rebounds against only the reduced mass of the wheel joint.
    float sprung=mass()-2*hubKg;
    float moving=grounded?sprung*limit(load,.28f,1.f):mu;
    float force=grounded?sprung*gravity*load*along:0.f;
    float v=s.velocity+limit(impact,-6.f,18.f)*along;
    s.velocity=(moving*v+step*(force-k*s.travel))/(moving+step*(damping+step*k));
    float travel=s.travel+step*s.velocity;
    float stop=i?(spec().forkEnd.y*.001f-s.restY)/s.axisY:axle(1)+.8f-s.restY;
    s.travel=limit(travel,-.14f,limit(stop-.05f,.05f,.43f));
    if(travel!=s.travel)s.velocity=0;
    s.normal=grounded?limit((s.travel*k+damping*s.velocity)/(mass()*gravity),0.f,3.f):0.f;
}
static void initSuspension(){
    for(int i=0;i<2;i++)configure(run.shock[i],i);
    resolveHubs();
    // Solve static sag before the first frame; the parked bike must not bounce.
    for(int k=0;k<8;k++){
        for(int i=0;i<2;i++){
            auto& s=run.shock[i];
            s.frequency=frequency(s,i,true);
            s.normal=.5f;
            float target=.5f*(mass()-2*hubKg)*gravity*s.axisY/(springMass(i)*sq(2*pi*s.frequency));
            s.travel=mix(s.travel,limit(target,0.f,.32f),.6f);
        }
        resolveHubs();
    }
    // Leave room for rebound on models with a low mudguard. This only changes
    // the balance helper's target; the actual contact is always tested below.
    run.assistLimit=1.22f;
    auto check=[&](Tip tip,float rad){
        float u=tip.x*.001f-rearU(),v=tip.y*.001f+frameLift()-.10f;
        if(u>=0)return;
        float angle=atan2f(v,-u)+asinf(limit((radius(0)-rad-.06f)/sqrtf(u*u+v*v),0.f,1.f));
        if(angle<run.assistLimit)run.assistLimit=limit(angle-.10f,.25f,1.22f);
    };
    check(spec().rear,.03f);
    if(spec().hasTail&&!(tune().hide&4))for(auto p:spec().tail)check(p,.01f);
    if(!(tune().hide&2))for(auto p:spec().rack)check(p,.01f);
}
