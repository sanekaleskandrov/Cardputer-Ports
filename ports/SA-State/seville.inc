// HOODS5 / Sweet's Girl. The five enemies, pickup, getaway mark, passengers
// and reward come from the mission block; the pursuit follows our road guide.
Target emmetGun;
void sevilleCast(){
    memset(crew,0,sizeof crew);memset(swing,0,sizeof swing);
    auto gunSpawn=instruction(18,65,0x32b);
    emmetGun={gunSpawn.a[3].real(),gunSpawn.a[4].real(),gunSpawn.a[5].real()};
    if(stage==SIEGE){
        for(int i=0;i<5;i++){
            if(!(targets&(1<<i)))continue;
            int pc=3709+37*i;
            auto v=[&](int n){return instruction(18,pc+10*n,7).a[1].real();};
            int model=instruction(18,pc+30,0x4af).a[1].value-105;
            crew[i]={v(0),v(1),v(2),-pi*.5f,0,0,0,model,100,false};
        }
    }else if(stage==FOUR_DOORS||stage==BOARDING){
        for(int i=0;i<2;i++){
            auto c=instruction(18,i?6613:6672,0xa1);
            crew[i]={c.a[1].real(),c.a[2].real(),c.a[3].real(),0,0,0,0,i?24:18,100,false};
        }
    }
}
void startSeville(){
    sweetPosition(18,3214,3234);
    auto car=byPoint(3106);
    park(492,car.x,car.y,car.z,-deg*instruction(17,3136,7).a[1].real());
    stage=SEVILLE;goal=destination(18,1530,0x18a,0);
    targets=31;enemyHP=100;exchange=0;pursuit=0;fireTime=0;
    sevilleCast();say(23000);notice("SWEET'S GIRL",5);
}
bool fourDoors(int id){
    u8 bits;
    if(id<400||id>611)return false;
    if(!readAt(travel,lateGuides+4096+(id-400)/8,&bits,1)){fault="DOOR DATA";return false;}
    return bits&(1<<((id-400)%8));
}
void sevilleCars(float elapsed){
    struct Sample {int16_t x,y,z;int8_t dx,dy;} pair[2][2];
    float t=clamp(elapsed/.132f,0.f,31.f);
    int step=min(30,int(t));
    if(!readAt(travel,lateGuides+4608+step*16,pair,sizeof pair)){fault="CARREC 153";return;}
    auto mix=[&](float x,float y){return x+(y-x)*(t-step);};
    for(int i=0;i<2;i++){
        auto a=pair[0][i],b=pair[1][i];auto& p=crew[i+2];
        p.x=mix(a.x,b.x)/8;p.y=mix(a.y,b.y)/8;p.z=mix(a.z,b.z)/8;
        p.angle=atan2f(mix(a.dx,b.dx),mix(a.dy,b.dy));
    }
}
void sevilleMission(float dt){
    if(stage<=SIEGE){
        // SCM 3532..3560: remove 2 or 3 points every 2.5 to 6 seconds.
        if((pursuit-=dt)<=0){
            if(fireTime>0)enemyHP-=2+(int(timeGame*10)&1);
            pursuit=2.5f+(int(timeGame*100)%350)*.01f;fireTime=1;
            if(enemyHP<=0){setContact(7);notice("SWEET DIED / MISSION FAILED",5);return;}
        }
        if(room>=0)return;
        if(!exchange&&range(emmetGun.x,emmetGun.y)<9){
            giveGun(346,20);exchange=1;notice("PISTOL / +20");
        }
        if(stage==SEVILLE){
            if(fabsf(px-goal.x)>100||fabsf(py-goal.y)>100||fabsf(pz-15.66f)>50)return;
            stage=SIEGE;sevilleCast();notice("TAKE OUT THE SEVILLE FAMILIES",5);
        }
        float best=1e9f;
        for(int i=0;i<5;i++){
            auto& p=crew[i];float d=range(p.x,p.y);
            if(driving&&fabsf(speed)>5&&d<4&&fabsf(pz-p.z)<2)p.hp=0;
            if(!p.hp){targets&=~(1<<i);continue;}
            if(d<best){best=d;goal={p.x,p.y};}
            if(d>sq(23))continue;
            p.angle=atan2f(px-p.x,py-p.y);
            if((swing[i]-=dt)<=0){
                swing[i]=1.4f+i*.29f;bump=.05f;
                if(driving)vehicleHP=max(0,vehicleHP-3);
                else if(d<sq(10)){damage(3);if(stage!=SIEGE)return;}
            }
        }
        if(targets)return;
        stage=FOUR_DOORS;goal=destination(18,5044,0x18a,0);sevilleCast();
        say(38226);notice("PICK UP SWEET / FOUR DOORS",5);
    }
    if(room>=0)return;
    if(stage==FOUR_DOORS){
        if(!driving||range(goal.x,goal.y)>16)return;
        if(active.kind||!fourDoors(active.id)){notice("GET A FOUR DOOR CAR");return;}
        auto c=instruction(18,6197,0xab);
        carX=px=c.a[1].real();carY=py=c.a[2].real();carZ=pz=c.a[3].real();
        heading=yaw=-deg*instruction(18,6217,0x175).a[1].real();speed=0;
        motorState={};stage=BOARDING;pursuit=4.1f;sevilleCars(0);
    }else if(stage==BOARDING){
        for(int i=0;i<2;i++)chase(crew[i],px+(i?1.f:-1.f),py,dt,.4f);
        pursuit-=dt;
        sevilleCars(4.1f-pursuit);
        if(pursuit>0)return;
        stage=ESCAPE;goal=destination(18,7458,0x18a,0);
        pursuit=-2.5f;exchange=0;fireTime=0;say(38235);notice("BACK TO GROVE STREET",4);
    }else if(stage==ESCAPE){
        if(!vehicleHP||range(carX,carY)>sq(60)){
            setContact(7);notice("MISSION FAILED / RETURN TO SWEET",5);return;
        }
        if(!driving)return;
        if(pursuit<0){
            pursuit=min(0.f,pursuit+dt);
            sevilleCars(4.1f);
            for(int i=2;i<4;i++){
                auto& p=crew[i];float t=1+pursuit/2.5f;
                float x=2764+(i==2?3:-3),y=-1982-(i-2)*5;
                p.angle=atan2f(x-p.x,y-p.y);
                p.x+=t*(x-p.x);p.y+=t*(y-p.y);
                if(range(p.x,p.y)<6){vehicleHP=max(0,vehicleHP-20);bump=.12f;}
            }
            return;
        }
        if(!exchange&&talking<0){exchange=1;say(38228);}
        if(path.n&&routeId==22){
            int i=int(pursuit);auto a=at(i),b=at(i+1);
            float span=sqrtf(sq(b.x-a.x)+sq(b.y-a.y));
            pursuit=clamp(pursuit+dt*10/max(1.f,span),0.f,float(max(0,closest-1)));
            if((fireTime-=dt)<=0&&range(a.x,a.y)<sq(13)){
                vehicleHP=max(0,vehicleHP-2);bump=.07f;fireTime=1.2f;
            }
        }
        if(range(goal.x,goal.y)<16){
            respect+=instruction(18,15323,0x998).a[0].value;
            setContact(8);stars=0;ding=.3f;say(38221);notice("SWEET'S GIRL / RESPECT +7",5);
        }
    }
}
