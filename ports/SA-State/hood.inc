// SWEET1B adapter. Read the original spawn commands and translate the LACRAK
// interior into the separate grid produced by world.py.
People crew[5];
float swing[5];
int exchange;
void say(unsigned);
void damage(int);
void placeCrew(int i,int offset,int hp){
    auto c=instruction(14,offset,0x9a);
    int model=c.a[1].value;
    float x=c.a[2].real(),y=c.a[3].real(),z=c.a[4].real();
    if(room>=0){
        x+=doors[room].u-318.565f;y+=doors[room].v-1118.21f;z+=24-1082.98f;
    }
    crew[i]={x,y,z,0,0,0,0,model==290?12:model==28?14:16,hp,false};
}
void positionCrew(int i,int offset){
    auto c=instruction(14,offset,0xa1);auto& p=crew[i];
    p.x=c.a[1].real();p.y=c.a[2].real();p.z=c.a[3].real();
    if(room>=0){
        p.x+=doors[room].u-318.565f;p.y+=doors[room].v-1118.21f;p.z+=24-1082.98f;
    }
}
void resetCrew(){
    memset(crew,0,sizeof crew);memset(swing,0,sizeof swing);exchange=0;
    placeCrew(0,1580,instruction(14,1683,0x223).a[1].value);
    crew[0].x=px-1;crew[0].y=py;crew[0].z=pz;
    if(stage==DEALER){
        placeCrew(1,2966,instruction(14,2997,0x223).a[1].value);
        goal={crew[1].x,crew[1].y};
    }
}
void startHood(){
    auto pos=instruction(14,1725,0xa1),car=instruction(14,1920,0xa5);
    warp(pos.a[1].real(),pos.a[2].real(),pos.a[3].real());
    yaw=-deg*instruction(14,1745,0x173).a[1].real();
    park(car.a[0].value,car.a[1].real(),car.a[2].real(),car.a[3].real(),
         -deg*instruction(14,1952,0x175).a[1].real());
    stage=BDUP;goal=destination(14,1985,0x18a,0);resetCrew();placeCrew(0,1580,crew[0].hp);
    notice("CLEANING THE HOOD / B DUP",4);
}
// Build a small reverse distance field through open doorways. Simulation
// precedes the depth clear, so the queue needs no persistent SRAM.
constexpr int gridWidth=24,gridCells=gridWidth*gridWidth;
int gridX,gridY;
int gridIndex(float x,float y){
    int i=int(floorf(x))-gridX,j=int(floorf(y))-gridY;
    return unsigned(i)<gridWidth&&unsigned(j)<gridWidth?i+j*gridWidth:-1;
}
void indoorPath(){
    auto next=reinterpret_cast<u16*>(depth),queue=next+gridCells;
    gridX=int(floorf(px))-12;gridY=int(floorf(py))-12;
    std::fill_n(next,gridCells,0xffff);
    int start=gridIndex(px,py);
    queue[0]=next[start]=start;
    for(int head=0,end=1;head<end;head++){
        int k=queue[head];
        for(int step:{-1,1,-gridWidth,gridWidth}){
            int j=k+step;
            if(unsigned(j)>=gridCells||abs(j%gridWidth-k%gridWidth)>1||next[j]!=0xffff)continue;
            next[j]=0xfffe;
            float h=ground(gridX+j%gridWidth+.5f,gridY+j/gridWidth+.5f);
            if(fabsf(h-pz)>1.2f)continue;
            next[j]=k;queue[end++]=j;
        }
    }
}
void chase(People& p,float x,float y,float dt,float stop){
    float dx=x-p.x,dy=y-p.y,d=sqrtf(dx*dx+dy*dy);
    p.limit=0;p.angle=atan2f(dx,dy);
    if(d<=stop)return;
    if(room>=0&&x==px&&y==py&&d>2){
        int i=gridIndex(p.x,p.y);
        if(i>=0){
            int j=reinterpret_cast<u16*>(depth)[i];
            if(j<gridCells&&j!=i){
                dx=gridX+j%gridWidth+.5f-p.x;dy=gridY+j/gridWidth+.5f-p.y;
                d=sqrtf(dx*dx+dy*dy);stop=0;p.angle=atan2f(dx,dy);
            }
        }
    }
    float r=min(d-stop,dt*4.4f)/d;
    for(int k=0;k<3;k++){
        float u=p.x+(k==2?0:dx*r),v=p.y+(k==1?0:dy*r),z=ground(u,v);
        if(fabsf(z-p.z)<1.3f&&sq(u-p.x)+sq(v-p.y)>.00001f){
            p.x=u;p.y=v;p.z=z;p.limit=1;return;
        }
    }
}
void hoodMission(float dt){
    auto& ry=crew[0];
    float d=range(goal.x,goal.y);
    if(room>=0){
        if(stage==DEN&&doors[room].kind==18){
            stage=CLEAR_DEN;exchange=0;
            positionCrew(0,10393);
            placeCrew(1,10182,instruction(14,10228,0x223).a[1].value);
            placeCrew(2,9631,instruction(14,9662,0x223).a[1].value);
            placeCrew(3,9794,100);
            positionCrew(1,12086);positionCrew(2,12299);positionCrew(3,12145);
            notice("E / FIGHT THE BALLAS",4);
        }
        if(stage!=CLEAR_DEN)return;
    }else if(stage==CLEAR_DEN){
        stage=DEN;goal=destination(14,8608,0x18a,0);resetCrew();notice("RETURN TO THE DEN");return;
    }else if(stage==BDUP&&d<16&&fabsf(pz-12.54f)<4){
        auto pos=instruction(14,3089,0xa1);
        warp(pos.a[1].real(),pos.a[2].real(),pos.a[3].real());
        yaw=-deg*instruction(14,3109,0x173).a[1].real();
        stage=DEALER;resetCrew();positionCrew(0,3135);playScene(7,7);
        notice("STOP THE DEALER",4);return;
    }else if(stage==DEN&&d<16&&exchange<3){
        goal=destination(14,8608,0x18a,0);exchange=3;say(37485);notice("I / ENTER THE DEN",5);
    }else if(stage==HOMEWARD&&d<16&&fabsf(pz-12.52f)<4){
        respect+=instruction(14,16015,0x998).a[0].value;
        stars=0;setContact(4);ding=.3f;notice("CLEANING THE HOOD / RESPECT +3",5);return;
    }
    for(auto& t:swing)t-=dt;
    if(driving||range(ry.x,ry.y)>sq(14)||fabsf(ry.z-pz)>3){
        ry.x=px-cosf(yaw);ry.y=py+sinf(yaw);ry.z=pz;
    }
    if(stage!=DEALER&&stage!=CLEAR_DEN){
        if(!driving)chase(ry,px,py,dt,1.8f);
        if(stage==DEN&&!exchange&&d<sq(68)){exchange=1;say(37491);}
        else if(stage==DEN&&exchange==1&&d<sq(35)){exchange=2;say(37483);}
        return;
    }
    if(stage==DEALER){
        if(!exchange&&d<sq(45)){exchange=1;say(37446);}
        if(exchange==1&&d<sq(15)){exchange=2;say(37474);}
    }else if(!exchange&&swing[0]<=-4){exchange=1;say(4001);}
    if(room>=0)indoorPath();
    int alive=0;float best=1e9f;
    for(int i=1;i<4;i++){
        auto& p=crew[i];if(!p.hp)continue;
        float dist=range(p.x,p.y);
        if(driving&&dist<4&&fabsf(speed)>5&&fabsf(p.z-pz)<2){p.hp=0;continue;}
        alive++;
        if(dist<best){best=dist;goal={p.x,p.y};}
        if(dist>sq(15))continue;
        bool partner=i==2;
        float x=partner?ry.x:px,y=partner?ry.y:py;
        chase(p,x,y,dt,1.15f);
        if(sq(x-p.x)+sq(y-p.y)<sq(1.7f)&&swing[i]<=0){
            swing[i]=1.1f;
            if(partner)ry.hp-=12;
            else if(!driving){damage(i==1?12:7);if(stage<BDUP)return;}
        }
    }
    if(ry.hp<=0){setContact(3);notice("RYDER IS DOWN / MISSION FAILED",4);return;}
    if(!driving){
        if(crew[2].hp){
            auto& foe=crew[2];chase(ry,foe.x,foe.y,dt,1.15f);
            if(sq(foe.x-ry.x)+sq(foe.y-ry.y)<sq(1.7f)&&swing[0]<=0){
                foe.hp=max(0,foe.hp-18);swing[0]=1.1f;
            }
        }else chase(ry,px,py,dt,2);
    }
    if(alive)return;
    exchange=0;
    if(stage==DEALER){
        stage=DEN;goal=destination(14,7482,0x18a,0);notice("GO TO THE DEN",4);
    }else{
        stage=HOMEWARD;goal=destination(14,13870,0x18a,0);notice("I / TAKE RYDER HOME",5);
    }
}
