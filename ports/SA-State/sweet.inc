// SWEET3 and SWEET2 share the original SWEET contact but have different
// mission and cutscene numbering. Keep script positions in PC byte offsets.
bool greenShirt;
struct Target {float x,y,z;};
Target bottles[5],tank;
int targets;
float pursuit,enemyAngle,enemyZ,fireTime,blast;
int enemyHP;
bool atRange(){return stage>=RANGE1&&stage<=TANK;}
bool sweetCar(){return (stage>=ORDER&&stage<=DROP_SMOKE)||stage==EMMET||stage==LEAVE_RANGE||stage==SMOKE_HOME||(stage>=ROLLIN&&stage<=GETAWAY)||(stage>=BOARDING&&stage<=ESCAPE)||
    (stage>=SAVANNA&&stage<=BOUNCE)||(stage>=LSPD&&stage<=VAGOS)||stage==JEFFERSON;}
void sweetCast(){
    memset(crew,0,sizeof crew);memset(swing,0,sizeof swing);
    auto add=[](int i,int model,int m,int pc,bool create){
        auto c=instruction(m,pc,create?0x9a:0xa1);auto a=c.a+(create?2:1);
        crew[i]={a[0].real(),a[1].real(),a[2].real(),-1.4f,0,0,0,model,500,false};
    };
    if(stage==ORDER){
        add(0,20,15,2400,true);add(1,18,15,2535,true);add(2,12,15,2669,true);
    }else if(stage==EMMET)add(0,20,16,1637,true);
    else if(atRange()||stage==LEAVE_RANGE){
        add(0,20,16,3252,false);add(1,22,16,3073,true);
        for(int i=0;i<5;i++){
            auto value=[&](int k){return instruction(16,1187+30*i+10*k,7).a[1].real();};
            bottles[i]={value(0),value(1),value(2)};
        }
        auto c=instruction(16,12190,0xab);
        tank={c.a[1].real(),c.a[2].real(),c.a[3].real()};
    }
}
void sweetPosition(int m,int pc,int dir){
    auto pos=instruction(m,pc,0xa1);
    warp(pos.a[1].real(),pos.a[2].real(),pos.a[3].real());
    yaw=-deg*instruction(m,dir,0x173).a[1].real();
}
void startSweet(int m){
    bool food=m==15;
    auto car=instruction(m,food?2100:1575,0xa5);
    sweetPosition(m,food?2870:1737,food?2890:1757);
    park(car.a[0].value,car.a[1].real(),car.a[2].real(),car.a[3].real(),
         -deg*instruction(m,food?2147:1607,0x175).a[1].real());
    stage=food?ORDER:EMMET;goal={carX,carY};exchange=0;blast=0;sweetCast();
    notice(food?"DRIVE THRU / GET IN GREENWOOD":"NINES AND AKS / GET IN GLENDALE",5);
}
void chaseFailure(){
    setContact(4);notice("MISSION FAILED / RETURN TO SWEET",5);
}
void tail(float dt){
    if(!path.n)return;
    if(!vehicleHP||pursuit>=path.n-2||range(goal.x,goal.y)>sq(115)){chaseFailure();return;}
    int i=int(pursuit);auto a=at(i),b=at(i+1);
    if(i<4){
        auto start=destination(15,5816,0xa5,1),merge=at(4);
        auto exit=[&](int k){return Point{start.x+(merge.x-start.x)*k*.25f,start.y+(merge.y-start.y)*k*.25f};};
        a=exit(i);b=exit(i+1);
    }
    float dx=b.x-a.x,dy=b.y-a.y;
    goal={a.x+(pursuit-i)*dx,a.y+(pursuit-i)*dy};
    enemyAngle=atan2f(dx,dy);enemyZ=ground(goal.x,goal.y);
    pursuit+=dt*7.1f/max(1.f,sqrtf(dx*dx+dy*dy));
    float d=range(goal.x,goal.y);
    fireTime-=dt;
    if(driving&&d<sq(32)&&fireTime<=0&&fabsf(pz-enemyZ)<4){
        fireTime=.32f;bump=.075f;
        enemyHP-=d<sq(13)?105:72;
        if(d<9)enemyHP-=int(fabsf(speed)*18);
        if(enemyHP<=250){
            stage=DROP_CREW;goal=destination(15,9465,0x18a,0);ding=.3f;
            notice("TAKE SWEET AND RYDER HOME",4);
        }
    }
}
void rangeShot(){
    int hit=-1;float best=.075f;
    for(int i=0;i<5;i++)if(targets&(1<<i)){
        auto t=stage==TANK?tank:bottles[i];
        float x=t.x-px,y=t.y-py,d=sqrtf(x*x+y*y);
        float error=fabsf(x*cosf(yaw)-y*sinf(yaw))/max(d,.01f);
        if(d<30&&x*sinf(yaw)+y*cosf(yaw)>0&&error<best){best=error;hit=i;}
    }
    if(hit<0)return;
    targets&=~(1<<hit);ding=.1f;
    if(targets)return;
    if(stage==TANK){
        stage=LEAVE_RANGE;blast=1.5f;effect=14;goal={carX,carY};notice("F / GET BACK IN GLENDALE",5);
        rounds[1]=ammo=30;weapon=346;armed=true;
    }else{
        stage=Stage(stage+1);targets=stage==RANGE3?7:stage==RANGE5?31:1;
        if(stage==TANK){goal={tank.x,tank.y};notice("SHOOT THE GAS TANK",5);}
    }
}
void sweetMission(float dt,unsigned tap,unsigned){
    if(room>=0){
        if(stage==CHANGE&&doors[room].kind==17&&(tap&Action)){
            if(!greenShirt&&money<30){notice("NEED $30");return;}
            if(!greenShirt)money-=30;
            greenShirt=true;stage=EXIT_STORE;notice("I / LEAVE BINCO");
        }
        return;
    }
    if(blast>0)blast-=dt;
    float d=range(goal.x,goal.y);
    if(stage==ORDER||stage==EMMET){
        bool food=stage==ORDER;
        if(!driving)return;
        if(!exchange){
            goal=destination(food?15:16,food?3454:1868,0x18a,0);
            exchange=1;say(food?37601:37800);return;
        }
        if(d>16||fabsf(pz-12.5f)>4)return;
        if(food){
            auto car=instruction(15,5284,0xa5);
            warp(car.a[1].real(),car.a[2].real(),car.a[3].real());
            driving=true;carX=px;carY=py;carZ=pz;heading=yaw=-deg*instruction(15,5755,0x175).a[1].real();
            goal=destination(15,5816,0xa5,1);enemyHP=instruction(15,5862,0x224).a[1].value;
            pursuit=fireTime=0;stage=TAIL;playScene(9,9);notice("CHASE THE BALLAS",5);
        }else{
            sweetPosition(16,3428,3475);stage=RANGE1;targets=1;sweetCast();
            goal={bottles[0].x,bottles[0].y};giveGun(346,300);
            playScene(11,11);notice("A D / AIM   E / SHOOT",5);
        }
    }else if(stage==TAIL)tail(dt);
    else if(stage==DROP_CREW&&driving&&d<25){
        stage=DROP_SMOKE;goal=destination(15,11486,0x18a,0);notice("TAKE SMOKE HOME");
    }else if(stage==DROP_SMOKE&&driving&&d<25){
        money+=instruction(15,12942,0x109).a[1].value;
        respect+=instruction(15,12938,0x998).a[0].value;
        stars=0;setContact(5);ding=.3f;notice("DRIVE THRU / +200",5);
    }else if(stage==LEAVE_RANGE&&driving){
        stage=SMOKE_HOME;goal=destination(16,17433,0x18a,0);
    }else if(stage==SMOKE_HOME&&driving&&d<25){
        sweetPosition(16,18651,18698);exchange=0;
        stage=BINCO;goal=destination(16,19672,0x18a,0);notice("GO TO BINCO",5);
    }else if(stage==BINCO&&!exchange&&talking<0){
        exchange=1;say(29066);
    }else if(stage==BINCO&&d<64){
        stage=CHANGE;goal={doors[25].x,doors[25].y};notice("I / ENTER BINCO",5);
    }else if(stage==EXIT_STORE){
        respect+=instruction(16,20340,0x998).a[0].value;
        setContact(6);ding=.3f;notice("NINES AND AKS / RESPECT +4",5);
    }
}

// SWEET4. Read the mission-local XYZ triples instead of carrying the whole
// 550-local VM bank. The three passengers acquire nearby targets automatically.
Target byPoint(int pc){
    auto v=[&](int i){return instruction(17,pc+i*10,7).a[1].real();};
    return {v(0),v(1),v(2)};
}
bool wave(){return stage>=WAVE1&&stage<=WAVE4;}
void byCast(){
    memset(crew,0,sizeof crew);memset(swing,0,sizeof swing);
    if(stage!=ROLLIN&&!wave())return;
    const int spawn[]={154,300,452,0,882,1033,1161,1289,1459,1603,1731,1859,
                       1989,2117,2245,2373,2503,2631,2759,2894};
    for(int i=0;i<4;i++){
        if(!(targets&(1<<i)))continue;
        int pc=spawn[(stage-ROLLIN)*4+i];if(!pc)continue;
        auto p=byPoint(pc);
        int model=stage==ROLLIN?(i==0?20:i==1?18:12):16;
        crew[i]={p.x,p.y,p.z,-deg*instruction(17,pc+30,7).a[1].real(),0,0,0,model,100,false};
    }
}
void startBy(){
    sweetPosition(17,7510,7530);
    auto p=byPoint(3106);
    park(492,p.x,p.y,p.z,-deg*instruction(17,3136,7).a[1].real());
    stage=ROLLIN;targets=7;exchange=0;stars=0;goal={carX,carY};byCast();
    notice("DRIVE BY / GET IN GREENWOOD",5);
}
void beginWave(int n){
    stage=Stage(WAVE1+n);targets=15;fireTime=0;exchange=0;byCast();
    goal={crew[0].x,crew[0].y};
    say(n?38044+n:38011);
}
void byMission(float dt){
    if(room>=0)return;
    if(!vehicleHP||(!driving&&range(carX,carY)>sq(45))){
        setContact(6);notice("MISSION FAILED / RETURN TO SWEET",4);return;
    }
    if(!driving)return;
    if(stage==ROLLIN){
        if(!exchange){
            exchange=1;auto p=byPoint(5385);goal={p.x,p.y};say(38000);
        }else if(range(goal.x,goal.y)<sq(15))beginWave(0);
    }else if(wave()){
        int who=-1;float best=sq(27);
        for(int i=0;i<4;i++){
            auto& p=crew[i];if(!p.hp)continue;
            p.angle=atan2f(px-p.x,py-p.y);
            float d=range(p.x,p.y);
            if(d<best&&fabsf(pz-p.z)<5){best=d;who=i;}
        }
        fireTime-=dt;
        if(who<0||fireTime>0)return;
        fireTime=.21f;bump=.08f;
        if(fabsf(speed)<1&&++exchange==6)say(38019+stage-WAVE1);
        vehicleHP=max(0,vehicleHP-(fabsf(speed)<1?15:3));
        auto& p=crew[who];
        p.hp=max(0,p.hp-(best<16?100:55));
        if(!p.hp)targets&=~(1<<who);
        if(targets)return;
        if(stage<WAVE4)beginWave(stage-WAVE1+1);
        else{
            stage=RESPRAY;goal=destination(17,17757,0x18a,0);
            stars=2;wantedTime=9999;exchange=0;say(38032);notice("LOSE THE COPS / PAY N SPRAY",5);
        }
    }else if(stage==RESPRAY&&exchange){
        stage=GETAWAY;auto p=byPoint(5055);goal={p.x,p.y};say(38034);
    }else if(stage==GETAWAY&&range(goal.x,goal.y)<sq(8)){
        money+=instruction(17,23815,0x109).a[1].value;
        respect+=instruction(17,23823,0x998).a[0].value;
        setContact(7);stars=0;ding=.3f;say(38036);notice("DRIVE BY / +500",5);
    }
}
