// Only the camera's BSP page is resident. Away from the camera require an
// unbroken line of walkable cells instead of tracing against unrelated faces.
bool openLane(Actor& a,Actor& b){
    if(range(a.id)<440||range(b.id)<440)
        return trace({a.x,a.y,a.z+18},{b.x-a.x,b.y-a.y,b.z-a.z-10})==1;
    int j=a.id,x=nav[b.id].x-nav[j].x,y=nav[b.id].y-nav[j].y;
    int w=abs(x),h=abs(y),err=0;
    for(int k=0;k<w+h;k++){
        err+=w;
        bool horizontal=err*2>=w+h;
        if(horizontal)err-=w+h;
        int next=neighbor(j,horizontal?int(x<0):2+int(y<0));
        if(next<0)return false;
        j=next;
    }
    return j==b.id;
}
bool engage(int i){
    auto& a=bots[i];
    if(a.wait>0)return a.attack>0;
    int victim=-1;
    float best=780*780,tx=0,ty=0;
    for(int j=0;j<=playerId;j++){
        bool human=j==playerId;
        if(teamOf(i)==teamOf(j)||(human?!p.hp:j>=botCount||bots[j].hp<=0))continue;
        float x=(human?p.x:bots[j].x)-a.x,y=(human?p.y:bots[j].y)-a.y;
        float d=x*x+y*y;
        if(d>=best||fabsf((human?p.z:bots[j].z)-a.z)>230)continue;
        if(smoke>0){
            float t=clamp(((fxX-a.x)*x+(fxY-a.y)*y)/max(1.f,d),0.f,1.f);
            if(distance(fxX-a.x-t*x,fxY-a.y-t*y)<125)continue;
        }
        if(human?!clearRay(a.x,a.y,center(a)):!openLane(a,bots[j]))continue;
        best=d;victim=j;tx=x;ty=y;
    }
    if(victim<0){a.wait=.16f;return false;}
    int skill=training?0:difficulty;
    a.angle=atan2f(ty,tx);a.attack=.25f;
    a.wait=.84f-.14f*skill+(random16()%18)*.01f;
    if(range(a.id)<830&&(sample>=sound.n||priority<2))sfx(teamOf(i)?3:1,2);
    if(int(random16()%100)<int(61+skill*10-sqrtf(best)*.052f)){
        int damage=14+random16()%10;
        if(victim==playerId){
            damage=training?3:damage/2+skill;
            int absorb=min(damage/2,p.armor);p.armor-=absorb;
            p.hp=max(0,p.hp-damage+absorb);hurt=.23f;
            if(!p.hp)death(playerId,i);
        }else{
            auto& b=bots[victim];b.hit=.1f;b.hp-=damage;
            if(b.hp<=0)death(victim,i);
        }
    }
    return true;
}
void squads(float dt){
    int goal=botGoal();
    if(route!=goal)makePath(goal);
    int escortGoal=dropped>=0?dropped:vip()&&!side&&!solo()?bots[0].id:p.id;
    secondaryTime-=dt;
    if((vip()||dropped>=0||(rescue()&&side&&p.hp))&&secondaryRoute!=escortGoal&&
       (secondaryTime<=0||dropped>=0))makePath(escortGoal,true);
    bool busy=false;
    for(int i=0;i<botCount&&mode==Playing;i++){
        auto& a=bots[i];if(a.hp<=0)continue;
        bool ct=teamOf(i),isVIP=vip()&&!side&&!i;
        a.wait-=dt;a.hit=max(0.f,a.hit-dt);a.attack=max(0.f,a.attack-dt);
        if(dropped>=0&&!ct&&a.id==dropped){carrier=i;dropped=-1;}
        bool perform=demolition()&&(bomb>=0?ct:i==carrier);
        float gap=distance(a.x-nx(goal),a.y-ny(goal));
        if(perform&&!busy&&gap<56&&fabsf(a.z-nav[goal].z)<65){
            busy=true;
            if(worker!=i){worker=i;botPlant=0;}
            botPlant+=dt;
            if(botPlant>=(ct?5.f:3.f)){
                if(ct){finish(side);sfx(12,6);return;}
                bomb=site;carrier=worker=-1;timeLeft=35;sfx(11,4);note("BOMB PLANTED");botPlant=0;
                return;
            }
            continue;
        }
        if(!isVIP&&engage(i))continue;
        bool second=(vip()&&!isVIP)||(dropped>=0&&!ct);
        if(rescue()&&ct&&side&&p.hp&&firstWaiting()<0){
            bool humanOnly=true;
            for(int j=0;j<civilianCount;j++)if(civilians[j].hp==2)humanOnly=false;
            second=humanOnly;
        }
        // Keep support players behind the lead instead of merging ten models.
        int rank=ally(i)?i-opponents:i;
        if(!perform&&!isVIP&&!second&&gap<52+31*rank&&fabsf(a.z-nav[goal].z)<55&&!(rescue()&&ct))
            continue;
        if(second&&vip()&&distance(a.x-nx(escortGoal),a.y-ny(escortGoal))<72+16*rank&&fabsf(a.z-nav[escortGoal].z)<42)continue;
        follow(a,dt*(isVIP?165.f:201.f-9*rank),second);
    }
    if(!busy){botPlant=0;worker=-1;}
}
void spectate(unsigned tap){
    if(p.hp)return;
    if(!friendsAlive()){watch=-1;return;}
    if(watch<opponents||watch>=botCount||bots[watch].hp<=0||(tap&(Hand|NextWeapon))){
        for(int i=opponents;i<botCount;i++){
            watch=watch<opponents||watch+1>=botCount?opponents:watch+1;
            if(bots[watch].hp>0)break;
        }
    }
    if(bots[watch].hp>0){
        auto& a=bots[watch];p.id=a.id;p.x=a.x;p.y=a.y;p.z=a.z;
        p.yaw=a.angle;p.pitch=p.up=0;eye=p.z+28;
    }
}
void practice(unsigned keys){
    switch(lesson){
        case 0:if(keys&(Gas|Brake|Left|Right))lesson++;break;
        case 1:if(keys&(LookLeft|LookRight|DoorKey|Job))lesson=vip()&&side?3:2;break;
        case 2:if(money<16000)lesson++;break;
        case 3:if(p.burst||p.clip[p.gun]<guns[p.gun].clip)lesson++;break;
        case 4:if(p.reload>0||meleeWeapon()||p.gun>=25)lesson++;break;
    }
}
