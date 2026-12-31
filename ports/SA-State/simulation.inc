void rescue(){
    if(room>=0){warp(returnX,returnY,returnZ);return;}
    if(stage==INTRO){restart();return;}
    if(stage>=BIKES&&stage<=GROVE){launch(11);return;}
    if(stage>=PICADOR&&stage<=BACK){launch(12);return;}
    if(stage>=GREENWOOD&&stage<=RETURN){launch(13);return;}
    if(stage>=CESAR){startLS(stage>=RUNNING?28:stage>=OG_LOC?27:19);return;}
    if(stage>=SEVILLE){startSeville();return;}
    if(stage>=ROLLIN&&stage<=GETAWAY){startBy();return;}
    if(stage>=ORDER&&stage<=EXIT_STORE&&stage!=NINES){startSweet(stage>=EMMET?16:15);return;}
    if(stage>=BDUP&&stage<=HOMEWARD){startHood();return;}
    warp(2495,-1660,12.4f);yaw=-pi*.5f;
    park(492,2491,-1663,12.4f,yaw);
}
Point threshold(const Door& d){
    return room<0?Point{d.x,d.y}:Point{d.u+d.dx*.125f,d.v+d.dy*.125f};
}
void doorsNear(unsigned tap){
    static bool locked;
    float best=25;nearDoor=-1;
    if(driving||jump>0||stage==BOARDING||stage==BET||stage==BOUNCE)return;
    if(room<0)for(int k=0;k<doorCount;k++){
        auto& d=doors[k];float ds=range(d.x,d.y);
        if(ds<best&&fabsf(d.z-pz)<4){nearDoor=k;best=ds;}
    }
    int i=room<0?nearDoor:room;
    if(i<0){locked=false;return;}
    auto& d=doors[i];Point p=threshold(d);
    float dist=range(p.x,p.y);
    if(dist>sq(1.45f))locked=false;
    if(!(tap&DoorKey)&&(locked||dist>sq(.72f)||!(previous&Gas)))return;
    locked=true;
    passage={i,.001f,px,py,dist>.04f?atan2f(p.x-px,p.y-py):pi-deg*(room<0?d.exitHeading:d.a),room<0};
    if(room<0){returnX=px;returnY=py;returnZ=pz;}
    speed=attack=msgTime=0;effect=11;
}
void crossDoor(){
    auto& d=doors[passage.index];
    if(!passage.outside){warp(returnX,returnY,returnZ);yaw=-deg*d.exitHeading;return;}
    warp(d.u,d.v,24,passage.index);
    if(fabsf(ground(px,py)-24)>1.6f){
        for(int r=1;r<6;r++)for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
            float h=ground(d.u+i,d.v+j);
            if(fabsf(h-24)<1.6f){px=d.u+i;py=d.v+j;pz=h;yaw=-deg*d.a;return;}
        }
        warp(returnX,returnY,returnZ);notice("DOOR BLOCKED");return;
    }
    yaw=-d.a*deg;
}
// Finish a black frame before starting synchronous sector reads on the SD.
void doorStep(float dt){
    float t=passage.time;
    if(t<.8f){
        float delta=passage.angle-yaw;
        yaw+=atan2f(sinf(delta),cosf(delta))*min(1.f,dt*9);
        auto p=threshold(doors[passage.index]);
        float distance=sqrtf(sq(p.x-passage.x)+sq(p.y-passage.y));
        float advance=min(2.f,distance)*t/.8f;
        float x=passage.x+sinf(passage.angle)*advance,y=passage.y+cosf(passage.angle)*advance;
        float h=ground(x,y);
        if(fabsf(h-pz)<.75f){px=x;py=y;pz=h;}
    }else if(t==.8f){
        crossDoor();effect=12;
    }
    passage.time=t<.8f?min(.8f,t+dt):t+dt;
    if(passage.time>=1.2f)passage.time=0;
}
float roadFloor(float x,float y){
    float h=surface(x,y,pz);
    if(room>=0||fabsf(h-pz)<=1.05f)return h;
    for(auto& c:cells){
        float u=x-X-int(c.id%N)*S-24,v=y-Y-int(c.id/N)*S-24;
        if(fabsf(u)>69||fabsf(v)>69)continue;
        for(unsigned j=0;j<c.lines;j++){
            auto r=c.roads[j];if(!r[6]&&driving)continue;
            float a=u-(r[0]-128)*.5f,b=v-(r[1]-128)*.5f;
            float dx=(r[3]-r[0])*.5f,dy=(r[4]-r[1])*.5f;
            float t=clamp((a*dx+b*dy)/max(.01f,dx*dx+dy*dy),0.f,1.f);
            if(sq(a-dx*t)+sq(b-dy*t)>sq(r[6]?4.5f:1.15f))continue;
            float deck=c.base+(r[2]+t*(r[5]-r[2]))*c.step;
            if(fabsf(deck-pz)<1.05f)return deck;
        }
    }
    return h;
}
bool move(float x,float y){
    float h=roadFloor(x,y);
    if(fabsf(h-pz)>(driving?1.05f:1.15f)+jump)return false;
    if(driving&&!active.kind){
        float si=sinf(yaw),co=cosf(yaw),sgn=speed>=0?1.f:-1.f;
        int blocked=0;
        for(float w:{-.76f,.76f})
            blocked+=fabsf(roadFloor(x+si*sgn*1.6f+w*co,y+co*sgn*1.6f-w*si)-h)>1.5f;
        if(blocked==2||(blocked&&fabsf(roadFloor(x+si*sgn*1.6f,y+co*sgn*1.6f)-h)>1.5f))return false;
    }
    if(jump>0)jump=max(0.f,jump+pz-h);
    px=x;py=y;pz=h;
    if(!stream())fault="SECTOR READ";
    return true;
}
void damage(int amount){
    if(hurt>0||invulnerable)return;
    hurt=.75f;bump=.12f;
    int absorb=min(amount,armor);armor-=absorb;health-=amount-absorb;
    if(health<=0){
        health=100;money=max(0,money-100);stars=ammo=0;armed=false;memset(rounds,0,sizeof rounds);
        if(stage>=CESAR){warp(px,py,pz);setContact(lsProgress());}
        else if(stage>=BDUP){if(room>=0)warp(returnX,returnY,returnZ);setContact(stage>=SWEETS_GIRL?7:stage>=DRIVE_BY?6:stage>=NINES?5:stage>=DRIVE_THRU?4:3);}
        else rescue();
        notice("WASTED",3);
    }
}
void crime(int severity){
    if(noPolice)return;
    stars=min(6,stars+severity);wantedTime=28;
}
void enterCar(){
    float best=25;int pick=-1,who=-1;
    if(active.id&&range(carX,carY)<best&&fabsf(carZ-pz)<4){best=range(carX,carY);pick=-2;}
    for(int i=0;i<objectCount;i++){
        auto& o=nearby[i];
        if(o.kind<400||got(o.id)||fabsf(o.z*.125f-pz)>4)continue;
        float d=range(o.x*.125f,o.y*.125f);
        if(d<best){best=d;pick=i;}
    }
    for(int k=0;k<12;k++){
        auto& c=crowd[k];
        if(!c.vehicle||!c.hp||fabsf(c.z-pz)>3)continue;
        float d=range(c.x,c.y);
        if(d<best){best=d;who=k;}
    }
    if(stage==BIKES||stage==PICADOR||stage==INTRO||(stage>=BARBER&&stage<=BACK)||stage==GREENWOOD||sweetCar()){
        if(range(carX,carY)>25){notice("USE MISSION VEHICLE");return;}
        who=-1;pick=-2;
    }
    if(pick>=0&&trailer(nearby[pick].kind)){notice("USE A TRUCK / H");return;}
    if(who>=0){
        auto& c=crowd[who];park(c.model,c.x,c.y,c.z,c.angle);
        vehicleHP=c.hp<=1?0:c.hp*maxVehicleHP/trafficHP;panelDamage(c.dents);c.hp=0;crime(1);
    }else if(pick>=0){
        auto& o=nearby[pick];park(o.kind,o.x*.125f,o.y*.125f,o.z*.125f,-deg*o.amount);take(o.id);
    }else if(pick!=-2){notice("GET CLOSER");return;}
    if(ground(carX,carY)<-90&&active.kind<3){
        carX=px;carY=py;carZ=pz;
    }
    driving=true;px=carX;py=carY;pz=carZ;yaw=heading;speed=jump=vz=0;motorState={};stride={};
    if(!stream())fault="CAR SECTOR";
    notice(active.name);
}
bool routeAssist;
bool atSpray(){
    if(!driving||active.kind>=2||room>=0)return false;
    if(stage==RESPRAY&&range(goal.x,goal.y)<36&&fabsf(pz-12.5f)<4)return true;
    for(auto g:logic.garage)if(range(g[0],g[1])<sq(11)&&fabsf(pz-g[2])<4)return true;
    return false;
}
void sprayGarage(){
    if(fabsf(speed)>1){notice("STOP THE VEHICLE");return;}
    if(stage==RESPRAY)exchange=1;
    else if(money<100){notice("NEED $100");return;}
    else money-=100;
    stars=0;wantedTime=0;vehicleHP=maxVehicleHP;panelDamage(0);
    paintJob=(paintJob+1)&3;repaint();ding=.35f;
    notice("PAY N SPRAY / REPAIRED",3);
}
void impact(float v,unsigned side=0){
    bump=.14f;
    if(active.kind==2)return;
    if(v>=6&&!active.kind)strike(side?side:speed<0?2:1,v);
    // Keep the mission-specific armour multipliers on top of the larger hull.
    float capacity=stage>=ROLLIN&&stage<=GETAWAY?1.45f:stage==TAIL?3.1f:1.f;
    vehicleHP=max(0,vehicleHP-int(v*v*active.damage*2000/(active.mass*capacity)));
    if(!vehicleHP){notice("ENGINE DAMAGED");speed=0;}
}
#include "traffic.inc"
void balance(unsigned keys,float steer,float initial,float dt){
    auto& m=motorState;auto& b=bikeSpec();
    float v=fabsf(speed),wheelbase=.01f*(b.front-b.rear);
    bool cycle=active.kind==2,skid=(keys&Hand)&&v>3;
    if(jump>0){speed=initial;return;}
    if(v>.2f||m.throttle>0)speed-=9.81f*m.grade*dt;
    m.wheel+=(steer-m.wheel)*min(1.f,dt*(cycle?17.f:11.f));
    float grip=(1-.32f*rain)*active.traction*.65f*(skid?.62f:1.f);
    float tilt=m.wheel*min(1.f,v*v*.032f)*b.lean*deg*min(1.f,grip);
    m.roll+=(-tilt-m.roll)*min(1.f,dt*(1000-b.damping)*.12f);
    float torque=clamp((speed-initial)*.005f/dt,-.1f,.075f);
    if((keys&Kick)&&speed>2)torque=b.up*deg*min(1.f,speed*.19f);
    if((keys&Duck)&&speed>1)torque=-(keys&Brake?b.down*deg*.86f:.09f);
    m.pitchRate+=((torque-m.pitch)*87-14*m.pitchRate)*dt;
    m.pitch+=m.pitchRate*dt;
    float slow=m.wheel*active.lock*deg*speed/wheelbase;
    if(v<1.6f&&keys&(Gas|Brake))slow+=m.wheel*(1.6f-v)*.65f*(keys&Brake?-1:1);
    float lean=-m.roll*12.f/max(2.f,v);
    float rate=clamp(slow,-2.45f,2.45f);
    float blend=clamp((v-3)*.2f,0.f,1.f);
    rate+=(lean-rate)*blend;
    rate*=clamp(1.45f-.007f*b.steer,.6f,1.1f)*(1-fabsf(m.pitch)*.7f);
    yaw+=rate*dt*(skid?1.35f:1.f);
    m.slide+=((skid?-m.wheel*.55f:0)-m.slide)*dt*7*grip;
    if(cycle&&m.throttle>.05f){
        m.spin+=dt*min(stride.fast?16.f:11.f,3+v*1.1f);
        if(m.spin>=8)m.spin-=8;
    }
}
void transmission(unsigned keys,float steer,float gas,float dt){
    auto& m=motorState;auto& v=active;
    const bool bike=v.kind==2,hand=keys&Hand;
    const float top=bike?v.limit*(stride.fast?.47f:.35f):v.limit,reverse=v.kind?2.5f:max(10.f,top*.25f);
    // SA gear intervals with separate upshift and downshift thresholds.
    float half=top*.5f/v.gears,span=(top-half)/v.gears;
    float initial=speed,velocity=fabsf(speed);
    m.shift=max(0.f,m.shift-dt);
    if(speed<-.05f||(gas<0&&speed<.05f))m.gear=0;
    else if(!m.gear)m.gear=1;
    else if(!m.shift){
        float base=m.gear==1?0:half+(m.gear-1)*span;
        if(m.gear<v.gears&&velocity>base+.6667f*(half+span*m.gear-base)){m.gear++;m.shift=.14f;}
        else if(m.gear>1&&velocity<base-.58f*(m.gear==2?span+half:span)){m.gear--;m.shift=.09f;}
    }
    float fraction=1-(m.gear-1.f)/max(1,int(v.gears)-1);
    float boost=v.gears==1?1.f:!m.gear?4.5f:1+fraction*fraction*(v.flags&1?5:v.flags&2?4:3);
    float grip=v.traction*(handling?32.f:15.f)*(1-rain*.22f),drive=v.drive=='4'?1.f:v.drive=='F'?v.bias:1-v.bias;
    m.throttle+=(gas-m.throttle)*min(1.f,dt*120/max(v.inertia,5.f));
    m.rev=velocity/max(1.f,m.gear?half+m.gear*span:reverse);
    if(hand||speed*gas<-.01f){
        float brake=v.kind?v.brake*(hand?.48f:.83f):hand?max(11.f,v.brake*1.6f):v.brake*(1.9f-fabsf(v.brakeBias-.55f));
        speed=copysignf(max(0.f,velocity-brake*dt*(1-rain*.2f)),speed);
        m.throttle=0;
    }else{
        float power=bike?v.accel*(stride.fast?.36f:.25f)*(.95f+.12f*sinf(m.spin*pi*.5f)):
            v.accel*(v.kind?.089f:.4f)*boost*(m.shift>0?.23f:1.f);
        if(nitro&&(keys&Horn))power*=2.5f;
        float limit=grip*(.55f+drive);
        if(vehicleHP<500)power*=vehicleHP*.002f;
        float drag=.17f+v.drag*speed*speed*.001f;
        speed=copysignf(max(0.f,velocity-drag*dt),speed);
        if(!bike||speed<top||m.throttle<0)speed+=min(power,limit)*m.throttle*dt;
        speed=clamp(speed,-reverse,bike?max(initial,top):top);
    }
    if(v.kind){balance(keys,steer,initial,dt);return;}
    float response=clamp(v.mass/max(1.f,v.turnMass)*32.f,6.f,20.f);
    m.wheel+=(steer-m.wheel)*min(1.f,response*dt);
    float steering=m.wheel*v.lock*deg;
    float turn=steering*speed/clamp(1.45f+v.turnMass/v.mass*.38f,1.8f,4.2f);
    float maxTurn=min(2.2f,(grip+4)/max(1.f,velocity));
    if(hand)maxTurn*=1.6f;
    float dyaw=clamp(turn,-maxTurn,maxTurn)*dt;
    if(!v.kind){
        // Damped body lean about the two local axes. The contact plane is still a height field.
        auto spring=[&](float& a,float& rate,float target){
            float force=(target-a)*clamp(v.spring*80,25.f,210.f);
            rate+=(force-rate*clamp(v.damping*80,6.f,24.f))*dt;
            a=clamp(a+rate*dt,-.14f,.14f);
        };
        spring(m.pitch,m.pitchRate,clamp((speed-initial)*.005f/dt,-.08f,.06f));
        spring(m.roll,m.rollRate,clamp(dyaw*speed*.006f/dt,-.1f,.1f));
    }
    yaw+=dyaw;
    m.slide=clamp(m.slide-dyaw,-.8f,.8f)*max(0.f,1-dt*(hand?2.f:12.f)*v.loss);
    if(velocity<2||v.kind)m.slide=0;
}
void physics(unsigned keys,unsigned tap,float dt){
    if(stage==BOARDING||stage==BET||stage==BOUNCE)return;
    if((tap&Action)&&atSpray())sprayGarage();
    if((tap&Horn)&&towTruck())couple();
    if((tap&Use)&&room<0&&!atRange()&&!jump){
        if(!driving){enterCar();if(driving&&!active.kind)effect=12;}
        else if(air()&&pz>max(ground(px,py),waterAt(px,py))+2)notice("LAND FIRST");
        else if(active.kind==5)disembark();
        else{
            driving=false;stride={};
            if(!active.kind)effect=11;
            for(float side:{-1.6f,1.6f,-.7f,.7f})
                if(move(px+side*cosf(yaw),py-side*sinf(yaw)))break;
            speed=0;
        }
    }
    if(tap&CameraKey)camMode^=1;
    if(tap&TimeKey){routeAssist=!routeAssist;notice(routeAssist?"ROUTE ON":"ROUTE OFF");}
    float steer=!!(keys&Right)-!!(keys&Left),gas=!!(keys&Gas)-!!(keys&Brake);
    bool cycle=driving&&active.kind==2;
    stride.window-=dt;stride.landing-=dt;
    if(!driving||cycle){
        if((keys&(WTap|WPair))||(tap&Gas)){
            stride.fast=(keys&WPair)||stride.window>0;
            stride.window=.4f;
        }
        if(gas<=0)stride.fast=false;
        if(keys&Brake)stride.window=0;
        if((tap&Jump)&&!jump){
            vz=cycle?(active.id==481?4.7f:3.6f):superJump?12:5;
            motorState.hop=0;
        }
        if(vz||jump){
            motorState.hop+=dt;
            jump=max(0.f,jump+(vz-6*dt)*dt);vz-=12*dt;
            if(!jump){vz=0;stride.landing=.2f;}
        }
    }
    if(driving){
        if(active.kind>=3){specialDrive(keys,steer,gas,dt);return;}
        if(active.kind&&!jump){
            auto& b=bikeSpec();
            auto wheel=[&](float t){return roadFloor(px+.01f*t*sinf(yaw),py+.01f*t*cosf(yaw));};
            float delta=wheel(b.front)-wheel(b.rear);
            float grade=fabsf(delta)<.92f?delta*100/(b.front-b.rear):0;
            motorState.grade+=(grade-motorState.grade)*min(1.f,dt*6);
        }
        if(towModel)towAngle+=sinf(yaw-towAngle)*dt*min(3.f,fabsf(speed)*.17f);
        int n=max(1,int(ceilf(dt*50)));
        for(int i=0;i<n;i++)transmission(keys,steer,gas,dt/n);
    }else{
        yaw+=steer*(atRange()?.94f:keys&AimKey?1.f:2.1f)*dt;
        speed=gas*(stride.fast?7.2f:(keys&Hand)?5.6f:2.3f);
    }
    float delta=speed*dt;
    float direction=yaw+(driving?motorState.slide:0);
    int steps=1+int(fabsf(delta)*3.f);
    float dx=sinf(direction)*delta/steps,dy=cosf(direction)*delta/steps;
    for(int i=0;i<steps&&speed!=0;i++){
        if(driving&&trafficHit(px+dx,py+dy)){if(!i)yaw=heading;break;}
        if(!move(px+dx,py+dy)){
            if(!driving&&((fabsf(dx)>.001f&&move(px+dx,py))||(fabsf(dy)>.001f&&move(px,py+dy))))continue;
            if(driving&&fabsf(speed)>4)impact(fabsf(speed));
            if(driving&&fabsf(speed)>18)damage(int(fabsf(speed)*.55f));
            speed=0;break;
        }
    }
    if(!driving&&speed&&!jump){
        phase+=delta/(fabsf(speed)>3?3.9f:2.4f);
        phase-=floorf(phase);
    }
    if(driving){carX=px;carY=py;carZ=pz;heading=yaw;}
}
void pickups(){
    for(int i=0;i<objectCount;i++){
        auto& o=nearby[i];
        if(o.kind>=400||got(o.id)||range(o.x*.125f,o.y*.125f)>4||fabsf(o.z*.125f-pz)>3)continue;
        take(o.id);ding=.18f;
        if(o.kind<320){collected++;money+=100;notice("COLLECTIBLE +100");}
        else if(o.kind==373||o.kind==1242){armor=100;notice("ARMOUR");}
        else if(o.kind>=342&&o.kind<=372){giveGun(o.kind,max(12,int(o.amount)));notice("AMMO");}
        else{money+=25;notice("PICKUP +25");}
    }
}
// Connect road links by their common quantized endpoints. A traffic actor
// is recycled only beyond the streamed neighbourhood, or at a dead end.
bool nextLink(People& p){
    float best=-3,dx=0,dy=0,len=0;
    for(auto& c:cells)for(unsigned j=0;j<c.lines;j++){
        auto r=c.roads[j];if(bool(r[6])!=p.vehicle)continue;
        float x=X+int(c.id%N)*S+24,y=Y+int(c.id/N)*S+24;
        for(int k:{0,3}){
            float u=x+(r[k]-128)*.5f,v=y+(r[k+1]-128)*.5f;
            if(sq(u-p.x)+sq(v-p.y)>1.2f)continue;
            float a=(r[3-k]-r[k])*.5f,b=(r[4-k]-r[k+1])*.5f;
            float d=sqrtf(a*a+b*b);if(d<.6f)continue;
            float score=(a*p.dx+b*p.dy)/d;
            if(score>best){best=score;dx=a/d;dy=b/d;len=d;}
        }
    }
    if(!len)return false;
    p.dx=dx;p.dy=dy;p.limit=len;p.angle=atan2f(dx,dy);return true;
}
#ifndef __XTENSA__
bool emptyRoads;
#endif
void spawn(People& p,int k){
    bool car=k<trafficCount;
#ifndef __XTENSA__
    if(car&&emptyRoads)return;
#endif
    unsigned seed=unsigned(lastCell)*731u+k*97u+unsigned(timeGame*.5f)*19;
    for(int j=0;j<90;j++){
        seed=1664525*seed+1013904223;auto& c=cells[(seed>>8)%9];
        if(!c.lines)continue;
        auto r=c.roads[(seed>>16)%c.lines];if(bool(r[6])!=car)continue;
        float x=X+int(c.id%N)*S+24+(r[0]-128)*.5f,y=Y+int(c.id/N)*S+24+(r[1]-128)*.5f;
        float dx=(r[3]-r[0])*.5f,dy=(r[4]-r[1])*.5f,len=sqrtf(dx*dx+dy*dy);
        float z=ground(x,y);
        if(range(x,y)<(car?144:64)||range(x,y)>sq(54)||len<1||(!car&&z<-80))continue;
        if(car){
            constexpr int models[]={411,492,560,400,404,445,412,466,429,600};
            People q{};q.hp=trafficHP;q.vehicle=true;q.model=models[seed%10];
            Driver d{0,0,5,0,int((seed>>7)&1)};
            if(!lane(q,d,c,r,((seed>>5)&1)*3,true)||occupied(Body(q),nullptr))continue;
            drivers[k]=d;p=q;return;
        }
        bool busy=false;
        for(auto& other:crowd)if(other.hp&&sq(x-other.x)+sq(y-other.y)<9)busy=true;
        if(busy)continue;
        p={x,y,z,atan2f(dx,dy),dx/len,dy/len,len,int(seed%9),60,false};return;
    }
}
void ambient(float dt){
    if(room>=0)return;
    pickups();
    if(stars&&(wantedTime-=dt)<=0){stars--;wantedTime=14;}
    for(int k=0;k<12;k++){
        auto& p=crowd[k];float d=range(p.x,p.y);
        if(!p.hp||d>sq(67)){
            p.hp=0;
            if((int(timeGame*12)+k)%3==0)spawn(p,k);
            continue;
        }
        if(p.vehicle){driveTraffic(p,k,dt);continue;}
        bool police=stars&&k>=10;
        if(police)p.model=4;
        float ds=dt*(police?4.8f:1.3f);
        if(police&&d>1){
            float inv=1/sqrtf(d);p.dx=(px-p.x)*inv;p.dy=(py-p.y)*inv;p.angle=atan2f(p.dx,p.dy);
        }else if(p.limit<=0&&!nextLink(p)){p.hp=0;continue;}
        if(police&&d<12&&fabsf(p.z-pz)<2){
            if(driving&&!active.kind&&vehicleHP){
                if(hurt<=0){
                    vehicleHP=max(0,vehicleHP-5-stars);
                    hurt=.7f;bump=.08f;
                    strike(hitZone(p.x-px,p.y-py,yaw),7);
                }
            }else damage(3+stars);
        }
        if(driving&&!p.vehicle&&!police&&d<49&&fabsf(speed)>2&&fabsf(p.z-pz)<2){
            float dx=p.x-px,dy=p.y-py;
            float side=dx*cosf(yaw)-dy*sinf(yaw);
            if(fabsf(side)<2&&dx*sinf(yaw)+dy*cosf(yaw)>0){
                float step=(side>0?1:-1)*dt*5;
                float x=p.x+cosf(yaw)*step,y=p.y-sinf(yaw)*step,h=ground(x,y);
                if(fabsf(h-p.z)<1.2f){p.x=x;p.y=y;p.z=h;p.limit=0;continue;}
            }
        }
        if(driving&&d<sq(1.5f)&&fabsf(p.z-pz)<2&&fabsf(speed)>3){
            bump=.18f;p.hp=0;crime(1);continue;
        }
        ds=police?ds:min(ds,p.limit);
        float x=p.x+p.dx*ds,y=p.y+p.dy*ds,h=ground(x,y);
        if(fabsf(h-p.z)>1.8f){p.hp=0;continue;}
        p.x=x;p.y=y;p.z=h;p.limit-=ds;
    }
}
void fight(unsigned keys,unsigned tap){
    if(driving||(room>=0&&stage!=CLEAR_DEN))return;
    if(spraying()&&range(goal.x,goal.y)<25)return;
    if(stage==FREE){
        auto t=logic.tags[nearestTag({px,py})];
        if(range(t[0],t[1])<25)return;
    }
    if(!atRange()&&(tap&(NextWeapon|PrevWeapon)))cycle(tap&NextWeapon?1:-1);
    if(!(keys&Action)||attack>0)return;
    bool fire=armed&&ammo>0;
    if(fire)effect=weapon==347?17:weapon<=348?16:weapon<=351?18:weapon==353?20:
                   weapon==352||weapon==372?19:weapon<=356?21:22;
    if(fire)equip(weapon);
    attack=!fire?.45f:gun.clip<=2?.72f:gun.clip>=30?.1f:.25f;
    if(fire){
        if(!endless){rounds[weapon-345]=--ammo;if(ammo&&gun.clip&&ammo%gun.clip==0){attack+=.7f;reloadDelay=.26f;}}
        bump=.07f;if(!ammo)armed=false;
    }
    if(atRange()){if(fire)rangeShot();return;}
    People* target=nullptr;
    float best=fire?float(gun.range):2.4f;
    if(stage==DEALER||stage==CLEAR_DEN||stage==SIEGE||stage==VAGOS||stage==RUNNER)
    for(int i=stage==SIEGE||stage==RUNNER?0:1;i<(stage==RUNNER?1:stage==SIEGE||stage==VAGOS?5:4);i++){
        auto& c=crew[i];if(!c.hp||fabsf(pz-c.z)>2.4f)continue;
        float dx=c.x-px,dy=c.y-py,d=sqrtf(dx*dx+dy*dy);
        if(d<best&&dx*sinf(yaw)+dy*cosf(yaw)>d*(fire?.90f:.12f)){best=d;target=&c;}
    }
    bool scripted=target!=nullptr;
    if(!scripted)for(auto& c:crowd){
        if(!c.hp||(c.vehicle&&!fire)||fabsf(pz-c.z)>2.4f)continue;
        float dx=c.x-px,dy=c.y-py,d=sqrtf(dx*dx+dy*dy);
        if(d<best&&dx*sinf(yaw)+dy*cosf(yaw)>d*(fire?.93f:.35f)){best=d;target=&c;}
    }
    if(target){
        int hit=fire?int(gun.damage)*(weapon>=349&&weapon<=351?6:1):superPunch?200:24;
        if(target->vehicle){
            target->dents=bend(target->dents,hitZone(px-target->x,py-target->y,target->angle),7);
            target->hp=max(1,target->hp-max(1,hit/4));crime(1);return;
        }
        target->hp=max(0,target->hp-hit);
        if(!scripted)crime(target->model==4?2:1);
        bump=.1f;if(!target->hp)money+=12;
    }else if(fire&&active.id&&!active.kind&&fabsf(pz-carZ)<2.4f){
        float dx=carX-px,dy=carY-py,d=sqrtf(dx*dx+dy*dy);
        if(d<best&&dx*sinf(yaw)+dy*cosf(yaw)>d*.93f){
            strike(hitZone(-dx,-dy,heading),7);
            vehicleHP=max(0,vehicleHP-int(gun.damage));crime(1);
        }
    }
}
