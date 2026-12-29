// The Android build overrides prefab mass, damping, spring rates and speed at
// run time. Keep its drive curves separate from the panel's ten tuning levels.
#include "drivetrain.h"
constexpr float step=1.f/120,gravity=11.f,timeScale=1.05f;
constexpr float chassisKg=750,hubKg=100,angularDrag=45,linearDrag=.2f;
static const Handling& spec(){return vehicles[profile.model];}
struct Hub {float x,y;};
struct Shock {
    Hub hub;
    float travel,velocity,frequency,normal;
    float axisX,axisY,restX,restY,baseHz;
};
struct Spark {float x,y,vx,vy,life;};
struct Race {
    Shock shock[2];
    float x,y,v,vy,pitch,omega,spin,frontSpin,travel,camY,base,axleTilt,assistLimit;
    float thrust,squat,brakeTime,frontTime,frontRoadSpeed;
    float wheelSpeed[2],scrapeX,scrapeY,scrapeLoad,backGap,supportMoment;
    float fallX,fallY;
    Spark sparks[20];
    unsigned nextSpark,seed;
    float clock,chain,longest,rpm,fall,jumpLock,jumpRequest,air;
    int start,pose,pillion,flips,tricks,contact;
    bool ignition,rear,front,armed,newTime,newDistance,landed,skid,releaseGas,fell,frontPivot;
};
static Race run;
static float axle(int i){return rig.axles[i]*.001f;}
// Keep the first five values compatible with profiles using the shared slider.
static int wheelSize(int i){
    int saved=tune().size[i];
    return saved<5?(saved-2)*3:saved-11;
}
static float radius(int i){return axle(2+3*i)*(1+wheelSize(i)*.012f);}
static float length(){return axle(3)-axle(0);}
static float motorSpeed(){
    int k=int(tune().speed)-6;
    float base=spec().speed;
    float minSpeed=rig.pedals?1200.f:profile.model==51?2500.f:1600.f;
    float maxSpeed=rig.pedals?(profile.model==45?1550.f:profile.model==49?1650.f:1700.f):4000.f;
    if(base>maxSpeed)maxSpeed=base;
    if(k<0)base=mix(base,minSpeed,-k/6.f);
    if(k>0)base=mix(base,maxSpeed,k/3.f);
    return base*1.15f*(1-abs(wheelSize(0))/80.f);
}
static float topSpeed(){return motorSpeed()*spec().ratio*.00001f;}
static float riderKg(int who){return 60.f+12.f*(int(profile.people[who].weight)-2);}
static float mass(){
    return chassisKg+2*hubKg+riderKg(0)+profile.passenger*riderKg(1);
}
#include "suspension.h"
#include "rider.h"
#include "contacts.h"
static float rpm(){
    if(page==Sound)return preview;
    return run.ignition?run.rpm:0;
}
static void resetRace(bool reload){
    if(reload)loadTrack();
    window(0);
    if(bad)return;
    run={};run.ignition=true;run.rear=run.front=true;
    run.x=-1.6f;run.seed=917;run.backGap=10;
    initSuspension();
    for(int i=0;i<=profile.passenger;i++)rigBody(i);
    run.y=height(run.x)+radius(0);
    run.pitch=asinf((radius(1)-radius(0))/wheelBase());
    run.camY=run.y;
    run.start=1;
    run.releaseGas=held&Up;
    page=Run;elapsed=0;
}
static void record(bool win){
    auto& r=run;
    auto& best=profile.bestTime[profile.track];
    auto& distance=profile.record[profile.track];
    unsigned cs=rnd(r.clock*100),cm=rnd(r.longest*100);
    if(cm>distance){distance=cm;r.newDistance=true;dirty=true;}
    if(win&&!profile.freeMode&&!profile.clear&&cs&&(!best||cs<best)){
        best=cs;r.newTime=true;dirty=true;
    }
}
static void endRun(bool fell){
    record(false);
    run.fell=fell;
    if(fell){
        releaseRiders();
        run.fallX=run.x;run.fallY=run.y;
        run.v=limit(.52f*run.v,0.f,12.f);
        run.skid=false;
    }
    page=Failed;elapsed=0;
    run.fall=0;
}
static void trick(int which){
    int cap=rig.driver-1;
    if(which==2&&profile.passenger){
        run.pillion=(run.pillion+1)%rig.passenger;
        rigBody(1);
    }else{
        int next=which==2?(run.pose+1)%(cap+1):which+1;
        run.pose=run.pose==next?0:next;
        rigBody(0);
    }
    if(run.chain>0||!run.rear)run.tricks++;
}
static void raceControls(){
    if(pressed&Back){record(false);page=Garage;row=0;loadMenu();return;}
    if(pressed&Retry){record(false);resetRace(false);return;}
    if(pressed&Pause){page=Paused;return;}
    if(run.start&&!(held&Up)){
        int mode=profile.freeMode;
        if(pressed&Left)mode=0;
        if(pressed&Right)mode=1;
        if(pressed&Mode)mode^=1;
        if(mode!=profile.freeMode){profile.freeMode=mode;dirty=true;}
    }
    if(pressed&Light){profile.lights^=1;dirty=true;}
    if(pressed&Visor){profile.visor^=1;dirty=true;}
    if((pressed&Engine)&&!rig.pedals)run.ignition=!run.ignition;
    if(pressed&One)trick(0);
    if(pressed&Two)trick(1);
    if(pressed&Three)trick(2);
    if(!run.start&&(pressed&(Jump|OK)))run.jumpRequest=.14f;
}
static bool poweredLift(bool lift){
    if(lift)return true;
    float x=run.x+wheelBase()*cosf(run.pitch);
    return run.y+wheelBase()*sinf(run.pitch)-height(x)-radius(1)>.25f;
}
static bool feetOffPedals(){return rig.pedals&&run.pose>=4&&run.pose<=6;}
static float traction(bool gas,bool lift,bool brake,bool clutch,float slope,float fraction){
    auto& r=run;
    float before=r.v,kg=mass();
    float normal=1.f/sqrtf(1+slope*slope);
    float road=surfaces[profile.track]==2?.9f:1.f;
    // Car.DLGOFNMMBJH applies a horizontal launch force above the frame as
    // well as the motor torque. Regular throttle also loads the rear spring.
    float start=gas&&!brake&&r.rear?limit(.65f-fraction,0.f,1.f):0.f;
    r.thrust=start*(rig.pedals?(feetOffPedals()?0.f:7500.f):lift||!r.front?22500.f:11500.f);
    r.squat=!rig.pedals&&!lift&&r.front?start:0.f;
    float extra=gas&&r.rear&&!brake&&poweredLift(lift)?
        1000.f*limit(sinf(.5f*chassisAngle())-.25f,0.f,1.f):0.f;
    float rearLoad=r.front?limit(.5f+(gas?.12f:brake?-.15f:0)-.12f*spec().center*.01f,.25f,.85f):1.f;
    if(r.rear&&r.front){
        float total=r.shock[0].normal+r.shock[1].normal;
        if(total>.01f)rearLoad=mix(rearLoad,r.shock[0].normal/total,.55f);
    }
    r.v+=step*(-linearDrag*chassisKg*r.v/kg-(r.rear||r.front?gravity*slope*normal:0));
    r.v+=step*(r.thrust+extra)/kg;
    r.skid=false;
    for(int i=0;i<2;++i){
        float rad=radius(i),inertia=.5f*hubKg*rad*rad;
        float& speed=r.wheelSpeed[i];
        float torque=0,target=0;
        if(brake){
            if(r.front)torque=1.75f*(i?5000.f:r.rear?1500.f:1000.f);
            else if(r.rear)torque=1.75f*(i?4000.f:7000.f);
        }else if(!i&&gas&&!feetOffPedals()){
            target=motorSpeed()*(pi/180.f);
            float gain=fraction<.5f?limit(.5f+fraction,.5f,1.f):
                limit(1.15f*(.5f+fraction),1.f,1.725f);
            float speed=fraction*topSpeed();
            if(speed<10)gain*=spec().launch*.25f-speed*.1f;
            gain*=limit(1.5f-sinf(chassisAngle()*.5f),.05f,1.f);
            torque=5000*gain*(1+.1f*(int(tune().accel)-5));
        }else if(i&&gas&&!r.front)torque=175;
        else if(!gas&&!clutch)torque=1.75f*(i&&!rig.pedals?250.f:500.f);
        speed+=limit(target-speed,-torque*step/inertia,torque*step/inertia);
        speed/=1+.05f*step;
        if(i?!r.front:!r.rear)continue;
        float mu=i?(road<1&&!tune().tire[i]?.6f:1.f):.8f;
        if(!i&&gas&&before<3.f)mu=mix(lift?.5f:.2f,.8f,before/3.f);
        float load=(i?(r.rear?1-rearLoad:1.f):rearLoad)*(1-r.scrapeLoad);
        float maxImpulse=(kg*gravity+15000.f*r.squat)*load*sqrtf(mu*road)*step;
        float slip=speed*rad-r.v/normal;
        float impulse=limit(slip/(1/kg+rad*rad/inertia),-maxImpulse,maxImpulse);
        r.v+=impulse*normal/kg;
        speed-=impulse*rad/inertia;
        if(brake&&slip< -1.5f&&before>4)r.skid=true;
    }
    r.v=limit(r.v,0.f,100.f);
    if(brake&&r.v<.16f&&r.front&&r.rear)r.v=r.wheelSpeed[0]=r.wheelSpeed[1]=0;
    r.spin=angle(r.spin-r.wheelSpeed[0]*step);
    r.frontSpin=angle(r.frontSpin-r.wheelSpeed[1]*step);
    return (r.v-before)/step;
}
static float pitchForce(float accel,float ground,float relative,float fraction,int lean,bool lift,bool gas,bool brake){
    auto& r=run;
    r.supportMoment=0;
    r.brakeTime=brake?r.brakeTime+step:0;
    r.frontTime=brake&&r.front?r.frontTime+step:0;
    bool shift=r.brakeTime>.45f&&r.frontTime>.5f&&fraction>.25f;
    r.frontPivot=r.front&&(shift||(!r.rear&&relative<0));
    if(!r.rear&&!r.contact&&!r.frontPivot){
        float target=0;
        if(brake&&r.y-height(r.x)>1.f&&sinf(.5f*chassisAngle())<.75f)target=-125.f*pi/180.f;
        else if(gas&&!brake&&(lift||r.y-height(r.x)>1.f))target=125.f*pi/180.f;
        float a=lean*9.f+(target-r.omega)*(target?10.f:2.f);
        if(profile.assist&&!lean&&!brake)a=12*angle((lift?.86f:0.f)-r.pitch)-4*r.omega;
        return a;
    }
    auto& d=spec();
    // Sum moments about the supporting axle. Rider joints move the combined
    // centre of mass during tricks, under acceleration and with a passenger.
    float mx=shift?limit(fraction*5,.25f,5.f):.01f*d.center;
    float my=shift?limit(fraction-1,-1.f,0.f):-1.f;
    float kg=mass(),cx=(mx-rearU())*chassisKg+(r.shock[1].hub.x-rearU())*hubKg;
    float cy=(frameLift()+my)*chassisKg+(r.shock[1].hub.y+frameLift())*hubKg;
    for(int i=0;i<=profile.passenger;i++){
        auto& body=bodies[i].joint[5];
        cx+=(body.x-rearU())*riderKg(i);cy+=(body.y+frameLift())*riderKg(i);
    }
    cx/=kg;cy/=kg;
    if(r.frontPivot){
        cx-=r.shock[1].hub.x-rearU();
        cy-=r.shock[1].hub.y+frameLift();
    }
    float inertia=frameInertia();
    float pivot=inertia+kg*(cx*cx+cy*cy);
    float drag=angularDrag*inertia;
    float a=chassisAngle(),cs=cosf(a),sn=sinf(a);
    float moment=kg*(-gravity*(cx*cs-cy*sn)+accel*(radius(r.frontPivot)+cx*sn+cy*cs));
    if(r.frontPivot){
        // Car.NOKDAMEPBHJ changes the COM and adds an impulse per Unity
        // fixed step. Convert it to torque before integrating at 120 Hz.
        if(shift)moment+=d.brakeImpulse*limit(1.f-fabsf(sinf(.5f*a))/.65f,0.f,1.f)/.02f;
        // With the balance helper on, ease off the nose-down torque as the
        // rear wheel rises. Leaning manually leaves the braking curve intact.
        if(profile.assist&&!lean){
            float aim=shift?-.76f:0;
            float recovery=pivot*((aim-relative)*22.f-7.1f*r.omega)+drag*r.omega;
            if(moment<recovery)moment=recovery;
        }
        return (moment+lean*36000.f-drag*r.omega)/(pivot+drag*step);
    }
    float frameY=frameLift()*cs-rearU()*sn;
    moment-=r.thrust*(1.5f+frameY+radius(0));
    moment+=r.squat*(55000.f*cs+15000.f*rearU());
    float drive=0;
    // A deliberate forward lean overrides the throttle's automatic wheelie
    // torque; otherwise a held throttle can lock the front wheel in midair.
    if(r.rear&&gas&&!brake&&lean>=0&&poweredLift(lift)){
        float lever=limit(d.bias*.001f-sinf(a*.5f),d.low*.01f,d.high*.01f);
        drive=lever*(72500.f+d.gain*1000.f*fraction);
        if(fraction>.9f){
            float f=1+(fraction-.9f)*topSpeed()*.01f;
            float f2=f*f,f4=f2*f2;drive*=f4*f4*f2;
        }
        if(feetOffPedals())drive*=1.5f;
        if(r.omega>=75.f*pi/180)drive=0;
    }
    float control=lean*36000.f-(brake?35000.f:0.f);
    if(r.contact&&!r.rear){
        // The tire is unloaded. Gravity and lean now act about the tail tip.
        float lever=r.x-r.scrapeX;
        moment-=kg*gravity*lever;
        pivot+=kg*lever*lever;
    }
    float net=moment+drive+control;
    if(profile.assist&&lift&&!lean&&!brake){
        float aim=limit((gas?.94f:.61f)+.12f*(d.bias*.001f-.8f),.38f,1.22f-limit(ground,-1.2f,.82f));
        if(aim>r.assistLimit)aim=r.assistLimit;
        float request=(aim-relative)*pivot*22.f;
        request-=(7.1f*pivot-drag)*r.omega;
        net=limit(request,-70000.f,(gas?r.rear?limit(net,8500.f,90000.f):18000.f:12000.f));
    }
    if(r.rear)r.supportMoment=net;
    // Backward Euler for the large drag set by Car.Init.
    return (net-drag*r.omega)/(pivot+drag*step);
}
static void simulate(unsigned keys){
    auto& r=run;
    constexpr float dt=step;
    const float wheelbase=wheelBase(),rr=radius(0),rf=radius(1);
    bool braking=keys&Down,clutch=(keys&Cut)&&!rig.pedals;
    bool gas=(keys&Up)&&r.ignition&&!clutch;
    bool lift=keys&Space;
    int lean=((keys&Left)!=0)-((keys&Right)!=0);
    if(r.start){
        if(!(keys&Up))r.releaseGas=false;
        if(!gas||braking||r.releaseGas){
            r.rpm=mix(r.rpm,r.ignition?(clutch?1.f:.12f):0.f,.08f);
            return;
        }
        r.start=0;
    }
    advanceSparks();
    r.clock+=dt;
    r.jumpLock-=dt;
    if(r.jumpRequest>0&&r.rear&&r.jumpLock<=0){
        float vy=r.vy;
        r.vy=((vy< -1?9.f:vy>1?12.f:13.f)+vy*(vy<0?-.25f:.75f))*(rig.pedals?.9f:1.f);
        r.v*=.85f;
        r.jumpLock=.5f;r.jumpRequest=0;r.rear=r.front=false;r.omega=0;
    }
    r.jumpRequest-=dt;
    float slope=limit(height(r.x+.5f)-height(r.x-.5f),-.85f,.85f);
    float pitchGround=atanf((height(r.x+wheelbase)-height(r.x)+rf-rr)/wheelbase);
    float relative=angle(r.pitch-pitchGround);
    float fraction=limit(sqrtf(r.v*r.v+r.vy*r.vy)/topSpeed(),0.f,1.25f);
    float force=traction(gas,lift,braking,clutch,slope,fraction);
    float v=clutch?.99f:limit(fabsf(r.wheelSpeed[0])/(motorSpeed()*(pi/180.f)),.12f,1.1f);
    r.rpm=mix(r.rpm,r.ignition?v:0.f,.07f);
    float torque=pitchForce(force,pitchGround,relative,fraction,lean,lift,gas,braking);
    r.omega=limit(r.omega+torque*dt,-2*pi,2*pi);
    r.pitch+=r.omega*dt;
    if(r.pitch>pi){r.pitch-=2*pi;++r.flips;}
    if(r.pitch<-pi){r.pitch+=2*pi;++r.flips;}
    float dx=r.v*dt;
    r.x+=dx;r.travel+=dx;
    window(r.x);
    if(bad)return;
    r.vy-=gravity*dt;r.y+=r.vy*dt;
    if(r.frontPivot){
        float fx=r.x+wheelbase*cosf(r.pitch);
        float target=height(fx)+rf-wheelbase*sinf(r.pitch);
        // While tipped onto the front wheel its contact sets the height of
        // the free rear axle. The bars can also strike the ground.
        if(r.pitch<-.6f){
            FramePose frame;
            auto bar=rig.poses[0][4];
            float bx=frame.x(bar.x*.001f,bar.y*.001f);
            float by=frame.y(bar.x*.001f,bar.y*.001f)-r.y+target;
            if(by<height(bx)+.12f&&bx>fx+.2f){
                r.pitch+=limit((height(bx)+.12f-by)/(bx-fx),0.f,.1f);
                r.omega=limit(r.omega,0.f,2*pi);
                fx=r.x+wheelbase*cosf(r.pitch);
                target=height(fx)+rf-wheelbase*sinf(r.pitch);
            }
        }
        r.y=target;
        r.vy=limit((height(fx+.35f)-height(fx-.35f))*r.v/.7f-wheelbase*cosf(r.pitch)*r.omega,-11.f,11.f);
    }
    float h=height(r.x)+rr,deflection=h-r.y;
    bool wasRear=r.rear,wasFront=r.front;
    float incoming=r.vy,hitRear=0,hitFront=0;
    // Let the first sub-millimetre of rear lift build up under braking.
    // Snapping it to the floor each tick pumps energy into the rear spring.
    r.rear=deflection>=(r.frontPivot?0.f:-.003f);
    if(r.rear){
        if(r.frontPivot){
            r.pitch=pitchGround;
            r.omega=0;
        }
        if(!wasRear){
            r.landed=true;
        }
        r.y=h;
        float normal=limit((height(r.x+.35f)-height(r.x-.35f))/.7f,-.86f,.86f);
        r.vy=limit(normal*r.v,-11.f,11.f);
        // Gravity already acts on the spring's supported mass. Only inject
        // changes in road velocity while rolling, or the full landing impulse.
        hitRear=limit(r.vy-incoming-(wasRear&&!r.frontPivot?gravity*dt:0.f),-3.f,17.f);
        if(deflection>.17f&&r.v>6)r.v*=.996f;
        r.air=0;
    }else r.air+=dt;
    float sn=sinf(r.pitch),cs=cosf(r.pitch);
    float fx=r.x+wheelbase*cs;
    float fy=r.y+wheelbase*sn;
    float gap=fy-rf-height(fx);
    r.front=gap<=.008f;
    if(r.front&&cs>.15f){
        float roadSpeed=limit((height(fx+.35f)-height(fx-.35f))*(r.v/.7f),-11.f,11.f);
        hitFront=limit(roadSpeed-incoming-wheelbase*cs*r.omega,-5.f,17.f);
        if(wasFront)hitFront=limit(roadSpeed-r.frontRoadSpeed,-3.f,17.f);
        r.frontRoadSpeed=roadSpeed;
        float change=limit(-gap/(wheelbase*cs),0.f,.33f);
        r.pitch+=change;
        if(!r.rear&&r.vy<0){r.vy*=.8f;r.y+=change*.25f;}
        if(r.omega<0&&!r.frontPivot)r.omega=0;
    }
    float transfer=limit(force*.0125f,-.35f,.35f);
    float rearLoad=(r.front?.5f+transfer:1.f)*(1-r.scrapeLoad);
    float frontLoad=r.rear?.5f-transfer:1.f;
    // Apply the two vertical throttle forces at -1 and 0 in chassis space.
    if(r.squat>0){
        float weight=(mass()-2*hubKg)*gravity;
        float front=r.squat*(-55000.f-15000.f*rearU())/(weight*wheelbase);
        rearLoad+=r.squat*15000.f/weight-front;
        frontLoad=limit(frontLoad+front,.02f,1.f);
    }
    float roadAngle=chassisAngle()-atanf(slope);
    compress(0,hitRear,rearLoad,limit(cosf(roadAngle),.12f,1.f));
    auto& fork=r.shock[1];
    compress(1,hitFront,frontLoad,limit(fork.axisY*cosf(roadAngle)+fork.axisX*sinf(roadAngle),.12f,1.f));
    resolveHubs();
    supportTail(profile.assist&&lean>0&&!lift&&!braking);
    riding(force,limit(hitRear+.5f*hitFront,-3.f,18.f),torque,lean);
    r.backGap=backClearance();
    if(r.backGap<=0){endRun(true);return;}
    if(!r.front&&r.rear&&gap>.16f&&relative>.095f&&r.v>.5f)r.armed=true;
    if(r.armed&&!r.front){
        r.chain+=dx;
        if(r.chain>r.longest)r.longest=r.chain;
    }else if(r.front){r.armed=false;r.chain=0;}
    // In Race keep the front wheel up after the start marker.
    if(!profile.freeMode&&r.x>9&&r.front){endRun(false);return;}
    r.camY=mix(r.camY,r.y,.084f);
    if(r.x>=finish()){record(true);page=Finished;elapsed=0;}
}
