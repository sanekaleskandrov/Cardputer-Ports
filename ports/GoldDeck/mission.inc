// Map slot numbers 0..9 are stable for saves from the first edition.
int nextSector(int d=1){
    static constexpr u8 order[]={26,27,28,29,30,31,20,21,22,23,24,25,
        0,1,2,3,4,5,32,6,7,10,33,11,34,35,36,37,8,38,39,40,41,42,43,44,45,46,47,
        12,13,14,48,15,16,49,9,17,18,50,51,52,53,54,55,58,19,56,57,59,60};
    static_assert(CS||sizeof order==mapCount);
    for(int i=0;i<int(sizeof order);i++)if(order[i]==level)return order[(i+d+int(sizeof order))%sizeof order];
    return 26;
}
constexpr int rideSeconds[]={38,43,54,67,51,21};
void trainCamera(){
    float index=clamp(rideTime/rideSeconds[level-26],0.f,1.f)*(nodes-1);
    int lo=int(index),hi=min(lo+1,int(nodes)-1);
    float t=index-lo;p.id=int(index+.5f);
    Rail a=rail(lo),b=rail(hi),back=rail(max(0,lo-5)),front=rail(min(int(nodes)-1,hi+5));
    if(front.x!=back.x||front.y!=back.y)railYaw=atan2f(front.y-back.y,front.x-back.x);
    p.yaw=railYaw+freeLook;
    p.x=a.x+(b.x-a.x)*t+85*cosf(railYaw);
    p.y=a.y+(b.y-a.y)*t+85*sinf(railYaw);
    eye=a.z+(b.z-a.z)*t;p.z=eye-28;
}
void advance(int dest){
    completed()|=levelBit();
    level=dest;persist();start();
}
void offer(unsigned tap){
    if(!(tap&(Action|Hand)))return;
    stage=(tap&Action)?1:2;
    sfx(stage==1?57:58,5);
    mode=Won;completed()|=levelBit();persist();
}
void ride(unsigned keys,unsigned tap,float dt){
    if(tap&Hand){advance(20);return;}
    int j=level-26;
    rideTime+=dt*((keys&Gas)?5:1);
    if(rideTime>=rideSeconds[j]||(tap&Action)){advance(nextSector());return;}
    freeLook+=dt*1.6f*(bool(keys&LookLeft)-bool(keys&LookRight));
    p.pitch=clamp(p.pitch+dt*(bool(keys&DoorKey)-bool(keys&Job)),-.55f,.55f);
    if(tap&Use)p.pitch=freeLook=0;
    trainCamera();
    static constexpr int voice[]={26,28,29,31,33,35},second[]={14,0,16,27,42,0};
    if(!voiceStep){sfx(voice[j],4);voiceStep++;}
    else if(voiceStep==1&&second[j]&&rideTime>second[j]){sfx(voice[j]+1,4);voiceStep++;}
}
int taskNode(){return ent[1+min(stage,stageCount-1)].id;}
const char* objective(){
    switch(level){
        case 20:return stage?"GO TO SECTOR C":"REPORT TO SECURITY";
        case 21:return stage?"RETURN TO THE AIRLOCK":"PUT ON THE HEV SUIT";
        case 22:return "CALL THE ELEVATOR";
        case 23:return stage?"USE THE LIFT":"TALK TO THE SCIENTISTS";
        case 24:return !stage?"ENTER THE TEST CHAMBER":stage==1?"START THE ROTORS":"PUSH THE SAMPLE";
        default:return "PICK UP THE CROWBAR";
    }
}
void lab(unsigned tap,float dt){
    if(cutscene>0){
        float prev=cutscene;cutscene-=dt;
        if(prev>4&&cutscene<=4)sfx(43,5);
        if(cutscene<=0)advance(nextSector());
        return;
    }
    if(!(tap&Action))return;
    if(range(taskNode())>96||fabsf(p.z-nav[taskNode()].z)>78){
        for(int i=0;i<civilianCount;i++)if(range(civilians[i].id)<100){
            sfx(civilians[i].kind?36:37,4);return;
        }
        note("FOLLOW THE MARKER");return;
    }
    if(level==20&&!stage)sfx(36,4);
    if(level==21&&!stage){p.armor=100;sfx(38,4);}
    if(level==23&&!stage)sfx(40,4);
    if(level==24)sfx(stage==0?41:stage==1?11:42,5);
    stage++;
    if(stage>=stageCount){
        if(level==25){p.gun=1;owns=2;sfx(7,4);}
        if(level==24){
            // Look along the cart rail towards the spectrometer.
            p.x=1280;p.y=716;p.z=-348;p.yaw=-.28f;p.pitch=.08f;eye=p.z+28;
        }
        cutscene=level==24?7.f:level==21?2.8f:1.2f;
        if(level==21)sfx(39,4);
    }else makePath(taskNode());
}
int guide(){
    int node=p.id;
    for(int i=0;i<5&&nav[node].path<5;i++){
        int next=neighbor(node,nav[node].path);if(next<0)break;node=next;
    }
    return node;
}
int rescuePoint(int id){
    int best=ent[2].id;float score=1e10f;
    for(unsigned i=2;i<entities&&ent[i].type==3;i++){
        int j=ent[i].id;
        float cost=sq(nx(j)-nx(id))+sq(ny(j)-ny(id))+sq(nav[j].z-nav[id].z);
        if(cost<score){score=cost;best=j;}
    }
    return best;
}
int firstWaiting(){
    for(int i=0;i<civilianCount;i++)if(civilians[i].hp==100)return i;
    return -1;
}
int botGoal(){
    if(rescue()){
        int who=firstWaiting();
        return who<0?site:civilians[who].id;
    }
    if(CS)return bomb>=0?bomb:site;
    return p.id;
}
void follow(Actor& a,float step,bool second=false){
    // Keep the remaining distance after entering a new cell even at low frame rates.
    while(step>0){
        if(a.target==a.id&&pathAt(a.id,second)<5){
            int j=neighbor(a.id,pathAt(a.id,second));
            if(j>=0)a.target=j;
        }
        if(a.target==a.id)return;
        float vx=nx(a.target)-a.x,vy=ny(a.target)-a.y;
        float length=max(distance(vx,vy),fabsf(nav[a.target].z-a.z)),scale=length>step?step/length:1.f;
        a.x+=scale*vx;a.y+=scale*vy;a.z+=scale*(nav[a.target].z-a.z);
        a.angle=atan2f(vy,vx);a.walk+=min(length,step)*.07f;
        if(scale<1)return;
        a.id=a.target;step-=length;
    }
}
void escort(unsigned keys,float dt){
    if(vip()){
        if(solo()&&!side){if(!p.hp)finish(false);return;}
        if((!side&&bots[0].hp<=0)||(side&&!p.hp)){finish(!side);return;}
        int id=side?p.id:bots[0].id;
        if(distance(nx(site)-nx(id),ny(site)-ny(id))<88&&abs(nav[id].z-nav[site].z)<68){finish(side);return;}
    }else{
        for(int i=0;i<civilianCount;i++){
            Actor& a=civilians[i];if(!a.hp)continue;
            if(a.hp==100){
                bool contacted=side&&p.hp&&(keys&Action)&&range(a.id)<112&&fabsf(p.z-a.z)<68;
                bool human=contacted;
                if(!contacted)for(int j=0;j<botCount;j++){
                    auto& b=bots[j];
                    if(teamOf(j)&&b.hp>0&&distance(b.x-a.x,b.y-a.y)<88&&fabsf(b.z-a.z)<68)contacted=true;
                }
                if(contacted){a.hp=human?1:2;note("HOSTAGE FOLLOWING");sfx(47,2);}
            }
            if(a.hp==100)continue;
            if(!p.hp)a.hp=2;
            float gap=range(a.id);
            if(a.hp==2||gap>48+6*i||fabsf(p.z-a.z)>40){
                a.attack=0;follow(a,dt*210,a.hp==1&&secondaryRoute>=0);
            }
            else a.attack=1;
            int j=rescuePoint(a.id);
            if(distance(a.x-nx(j),a.y-ny(j))<145&&fabsf(a.z-nav[j].z)<72){
                a.hp=0;rescued++;sfx(15,3);note("HOSTAGE RESCUED");
                if(side)money=min(16000,money+1000);
            }
        }
        if(rescued==civilianCount){finish(side);return;}
    }
    if(!solo()&&!alive)finish(true);
    else if(!friendsAlive())finish(false);
    else if(timeLeft<=0)finish(!side);
}
