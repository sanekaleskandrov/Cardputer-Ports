// SWEET6, TWAR7 and SMOKE2. The script sets the contacts, vehicles, destinations
// and rewards. The chases use traversable guides on the reduced collision grid.
int lsProgress(){return stage>=RUNNING?10:stage>=OG_LOC?9:8;}
struct Cue {u16 ms,key;} cues[32];
constexpr unsigned arrows[]={0,Gas,Right,Brake,Left};
void lsCast(){
    memset(crew,0,sizeof crew);memset(swing,0,sizeof swing);
    if(stage==BET||stage==BOUNCE){
        if(!readAt(effects,2048,cues,sizeof cues)){fault="BEATS INDEX";return;}
        for(auto c:cues)if(!c.key||c.key>4)fault="BEATS CUE";
    }else if(stage==VAGOS){
        for(int i=1;i<=4;i++)if(targets&(1<<i)){
            auto c=instruction(27,17174+74*((i-1)%3),0x9a);
            crew[i]={c.a[2].real()+(i==4?2:0),c.a[3].real(),c.a[4].real(),0,0,0,0,i==4?26:27,60,false};
        }
        crew[0]={carX+1,carY,carZ,yaw,0,0,0,28,100,false};
    }else if(stage==RUNNER){
        crew[0]={goal.x,goal.y,pz,0,0,0,1,25,enemyHP,false};
    }else if(stage==LSPD||stage==JEFFERSON||stage==PCJ||stage==SAVANNA){
        crew[0]={carX+2,carY,carZ,-pi*.5f,0,0,0,stage==PCJ?28:stage==SAVANNA?5:20,100,false};
    }
}
void scriptCar(int m,int pc,int dir){
    auto c=instruction(m,pc,0xa5);
    park(c.a[0].value,c.a[1].real(),c.a[2].real(),c.a[3].real(),-deg*instruction(m,dir,0x175).a[1].real());
}
void startLS(int m){
    targets=exchange=enemyHP=0;fireTime=pursuit=0;stars=0;talking=-1;
    if(m==19){
        sweetPosition(19,1893,1913);
        auto p=byPoint(3106);park(492,p.x,p.y,p.z,-pi*.5f);
        stage=WILLOW;goal=destination(19,2007,0x18a,0);notice("CESAR VIALPANDO / WILLOWFIELD",5);
    }else if(m==27){
        sweetPosition(27,1218,1238);scriptCar(27,913,936);
        stage=LSPD;goal=destination(27,2095,0x18a,0);notice("OG LOC / GET IN GLENDALE",5);
    }else{
        sweetPosition(28,1436,1456);
        auto f=[](int pc){return instruction(28,pc,pc<111?7:5).a[1].real();};
        park(466,f(71),f(81),f(91),-deg*f(101));
        stage=JEFFERSON;goal={f(111),f(121)};notice("RUNNING DOG / GET IN GLENDALE",5);
    }
    lsCast();
}
void lostLS(){
    setContact(lsProgress());talking=-1;notice("MISSION FAILED / RETURN TO CONTACT",5);
}
void lowrider(unsigned tap){
    if(stage==BET){
        if(tap&Left)exchange=max(50,exchange-50);
        if(tap&Right)exchange=max(50,min(min(1000,money),exchange+50));
        if(!(tap&Action))return;
        if(money<exchange){lostLS();say(22806);return;}
        money-=exchange;stage=BOUNCE;talking=-1;msgTime=0;
        targets=enemyHP=0;pursuit=0;
    }
    int ms=int(pursuit)/16;
    motorState.pitch*=.76f;motorState.roll*=.76f;
    if(targets<32){
        int diff=ms-cues[targets].ms;
        if(diff>240)targets++;
        else if(diff>=-240&&(tap&15)){
            unsigned move=tap&15;
            if(move==arrows[cues[targets].key])enemyHP+=abs(diff)<=120?10:6;
            motorState.pitch=move&Gas?.19f:move&Brake?-.19f:0;
            motorState.roll=move&Left?.27f:move&Right?-.27f:0;
            targets++;effect=15;
        }
    }
    if(ms<cues[31].ms+800)return;
    motorState={};
    if(enemyHP<160){stage=BET;say(22813);notice("TRY AGAIN / E",3);return;}
    money+=2*exchange;ding=.3f;setContact(9);
    playScene(18,18);notice("CESAR VIALPANDO / FIND BIG SMOKE",5);
}
void movingTarget(float dt){
    bool bike=stage==BIKE_CHASE;
    if(!path.n||routeId!=(bike?27:30))return;
    if(!bike){
        enemyHP=crew[0].hp;
        if(!enemyHP){
            respect+=instruction(28,11392,0x998).a[0].value;
            stage=FREE;ding=.3f;stars=0;notice("RUNNING DOG / RESPECT +3",5);return;
        }
    }
    if(pursuit>=path.n-1){
        if(!bike){lostLS();return;}
        stage=VAGOS;targets=30;lsCast();say(35047);notice("TAKE OUT FREDDY AND THE VAGOS",4);return;
    }
    int i=int(pursuit);auto a=at(i),b=at(i+1);
    float dx=b.x-a.x,dy=b.y-a.y;
    goal={a.x+dx*(pursuit-i),a.y+dy*(pursuit-i)};
    float dist=range(goal.x,goal.y);
    if(dist>sq(bike?100:75)){lostLS();return;}
    enemyZ=ground(goal.x,goal.y);enemyAngle=atan2f(dx,dy);
    if(enemyZ<-80)enemyZ=pz;
    if(!bike){
        auto& p=crew[0];p.x=goal.x;p.y=goal.y;p.z=enemyZ;p.angle=enemyAngle;
        if(driving&&dist<4&&fabsf(speed)>5)p.hp=0;
    }
    if(!exchange&&i>path.n/4){exchange=1;say(bike?35035:35214);}
    float pace=bike?(dist>sq(35)?4.f:8.f):3.9f;
    pursuit+=dt*pace/max(1.f,sqrtf(dx*dx+dy*dy));
}
void losSantos(float dt,unsigned tap){
    if(room>=0)return;
    if(stage==BET||stage==BOUNCE){lowrider(tap);return;}
    if(stage==BIKE_CHASE||stage==RUNNER){movingTarget(dt);return;}
    if(stage==VAGOS){
        float nearest=1e9f;
        for(int i=1;i<=4;i++){
            auto& p=crew[i];float d=range(p.x,p.y);
            if(driving&&d<4&&fabsf(speed)>4)p.hp=0;
            if(!p.hp){targets&=~(1<<i);continue;}
            if(d<nearest){nearest=d;goal={p.x,p.y};}
            if(d<sq(18)){
                chase(p,px,py,dt,1.3f);
                if(d<3&&(swing[i]-=dt)<=0){swing[i]=2;damage(3);if(stage!=VAGOS)return;}
            }
        }
        if(nearest>sq(100)&&targets){lostLS();return;}
        if(targets)return;
        stage=BURGER;goal=destination(27,20929,0x18a,0);exchange=0;
        say(35061);notice("BURGER SHOT / VERONA BEACH",5);return;
    }
    if(!driving&&stage!=WILLOW&&stage!=BURGER)return;
    if(!vehicleHP&&sweetCar()){lostLS();return;}
    float d=range(goal.x,goal.y);
    if(stage==WILLOW&&d<25){
        sweetPosition(19,3869,3889);
        auto c=instruction(19,3526,0xab);
        park(567,c.a[1].real(),c.a[2].real(),c.a[3].real(),-deg*instruction(19,3546,0x175).a[1].real());
        stage=SAVANNA;goal={carX,carY};lsCast();say(22833);
    }else if(stage==SAVANNA){
        stage=UNITY;goal=destination(19,7575,0x18a,0);exchange=0;
        notice("TAKE THE SAVANNA TO UNITY STATION",5);
    }else if(stage==UNITY&&d<36){
        scriptCar(19,21098,21121);px=carX;py=carY;pz=carZ;yaw=heading;speed=0;
        stage=BET;exchange=50;lsCast();say(22808);
    }else if(stage==LSPD&&d<36){
        scriptCar(27,3078,3101);px=carX;py=carY;pz=carZ;yaw=heading;speed=0;
        stage=FREDDY;goal=destination(27,3477,0x18a,0);playScene(20,20);say(35008);
    }else if(stage==FREDDY&&d<49){
        sweetPosition(27,7925,7945);scriptCar(27,6067,6090);
        stage=PCJ;goal={carX,carY};lsCast();say(35015);
    }else if(stage==PCJ){
        stage=BIKE_CHASE;exchange=0;pursuit=3;goal=destination(27,6131,0xa5,1);
        say(35030);notice("FOLLOW FREDDY",5);
    }else if(stage==BURGER&&d<16){
        respect+=instruction(27,23203,0x998).a[0].value;
        setContact(10);ding=.3f;say(35071);notice("OG LOC / RESPECT +5",5);
    }else if(stage==JEFFERSON&&d<49){
        sweetPosition(28,6484,6504);goal=destination(28,6355,0x9a,2);
        stage=RUNNER;enemyHP=75;pursuit=1;exchange=0;lsCast();playScene(22,22);
        notice("CHASE THE VAGOS DEALER",4);
    }else if(!exchange&&(stage==LSPD||stage==JEFFERSON||talking<0)){
        if(stage==LSPD)say(35000);
        if(stage==JEFFERSON)say(35203);
        if(stage==UNITY)say(22836);
        if(stage==BURGER)say(35053);
        exchange=1;
    }
}
