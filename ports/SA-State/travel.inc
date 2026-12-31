// The two closed loops and the water height tiles follow the road guides.
void impact(float,unsigned);
float waterAt(float x,float y){
    static int block=-1;
    static int16_t levels[256];
    int i=int(x-X)/2,j=int(y-Y)/2;
    if(unsigned(i)>=3072||unsigned(j)>=3072)return -1024;
    int key=j/16*192+i/16;
    if(key!=block){
        if(!readAt(travel,58368+key*512,levels,512)){fault="WATER DATA";return -1024;}
        block=key;
    }
    return levels[j%16*16+i%16]/32.f;
}
bool railPair(bool tram,int i,Target* p){
    static int keys[12];
    static Target cache[12][2];
    int key=i+(tram?927:0),slot=i%12;
    if(unsigned(i)>=(tram?300:926)){fault="RAIL INDEX";return false;}
    if(keys[slot]!=key+1){
        if(!readAt(travel,43008+12*key,cache[slot],24)){fault="RAIL DATA";return false;}
        keys[slot]=key+1;
    }
    memcpy(p,cache[slot],24);
    return true;
}
void disembark(){
    for(int r=1;r<=5;r++)for(int i=0;i<16;i++){
        float x=px+r*sinf(i*pi/8),y=py+r*cosf(i*pi/8),z=ground(x,y);
        if(z>pz+.1f&&z<pz+2.6f){
            driving=false;speed=0;px=x;py=y;pz=z;
            if(!stream())fault="SHORE SECTOR";
            return;
        }
    }
    notice("FIND THE SHORE");
}
void trainPosition(bool tram,float delta){
    int n=tram?300:926;
    railDistance+=delta;
    for(int k=0;k<12;k++){
        Target pair[2];if(!railPair(tram,railIndex,pair))return;
        auto a=pair[0],b=pair[1];float dx=b.x-a.x,dy=b.y-a.y;
        float len=max(.01f,sqrtf(dx*dx+dy*dy));
        if(railDistance>=len){railDistance-=len;railIndex=(railIndex+1)%n;continue;}
        if(railDistance<0){
            railIndex=(railIndex+n-1)%n;
            if(!railPair(tram,railIndex,pair))return;
            railDistance+=sqrtf(sq(pair[1].x-pair[0].x)+sq(pair[1].y-pair[0].y));continue;
        }
        float t=railDistance/len;
        px=a.x+dx*t;py=a.y+dy*t;pz=a.z+(b.z-a.z)*t;yaw=atan2f(dx,dy);
        return;
    }
}
bool trailer(int id){
    return id==435||id==450||id==584||id==591||(id>=606&&id<=608)||id==610||id==611;
}
bool towTruck(){
    return driving&&(active.id==403||active.id==514||active.id==515||active.id==531||
                     active.id==583||active.id==552);
}
void hitch(int id){towModel=id;towAngle=yaw;notice("TRAILER ATTACHED");}
void couple(){
    if(towModel){towModel=0;notice("TRAILER RELEASED");return;}
    for(int i=0;i<objectCount;i++){
        auto& o=nearby[i];
        if(trailer(o.kind)&&!got(o.id)&&range(o.x*.125f,o.y*.125f)<100&&fabsf(o.z*.125f-pz)<5){
            take(o.id);hitch(o.kind);return;
        }
    }
}
bool specialSpawn(int id){
    if(trailer(id)){
        if(towTruck())hitch(id);else notice("USE A TRUCK");
        return true;
    }
    if(id==449||id==537||id==538||id==569||id==570||id==590){
        bool tram=id==449;
        railIndex=tram?0:331;railDistance=0;
        trainPosition(tram,0);warp(px,py,pz);
        int engine=tram?449:id==538||id==570?538:537;
        park(engine,px,py,pz,yaw);driving=true;
        towModel=tram?0:id==569||id==590?id:engine==538?570:590;
        towAngle=yaw;return true;
    }
    u16 kind;
    if(!readAt(cars,(id-400)*sizeof(Vehicle)+2,&kind,2))return true;
    if(kind==5||id==460){
        float w=waterAt(px,py);
        if(w<-100||ground(px,py)>w+.7f){warp(-1475,690,0);yaw=0;w=waterAt(px,py);}
        if(w<-100){notice("NO WATER");return true;}
        park(id,px,py,w,yaw);pz=carZ=w;driving=true;speed=0;
        return true;
    }
    return false;
}
bool air(){return active.kind==3||(active.kind==4&&active.id!=539);}
void specialDrive(unsigned keys,float steer,float gas,float dt){
    auto& m=motorState;
    bool rail=active.kind==6,heli=active.kind==3,hover=active.id==539;
    float limit=rail?min(32.f,active.limit):air()?clamp(active.limit*1.6f,30.f,49.f):hover?23.f:clamp(active.limit,12.f,34.f);
    float power=clamp(active.accel*.56f,3.8f,10.f);
    if(rail)power=3;
    if(!vehicleHP)gas=0;
    speed=clamp(speed+dt*(gas*power-speed*(gas?.05f:.17f)),rail?-18.f:-7.f,limit);
    if((keys&Hand)&&!air())speed*=max(0.f,1-2*dt);
    m.rev=fabsf(speed)/limit;
    if(rail)trainPosition(active.id==449,speed*dt);
    else{
        float turn=heli?1.35f:air()?.83f:1.55f;
        yaw+=dt*steer*turn*(heli?1.f:clamp(speed*.2f,-1.f,1.f));
        float x=px+speed*dt*sinf(yaw),y=py+speed*dt*cosf(yaw);
        if(fabsf(x)>3018||fabsf(y)>3018){speed=0;return;}
        float land=ground(x,y),sea=waterAt(x,y);
        float surface=max(land,sea);
        if(air()){
            if(surface<-80)surface=0;
            bool lift=vehicleHP&&(heli||speed>limit*.37f);
            float climb=lift?float(!!(keys&Jump)-!!(keys&Hand))*10:-7;
            vz+=(climb-vz)*min(1.f,dt*3);
            float z=pz+dt*vz;
            if(z<surface){
                if(surface-pz>1.3f){impact(fabsf(speed),1);speed=0;return;}
                if(vz<-6&&pz>surface+.01f)impact(12,1);
                z=surface;vz=0;
            }
            pz=min(z,675.f);
            m.roll+=(-steer*.32f-m.roll)*min(1.f,dt*3);
            m.pitch=heli?-speed*.004f:vz*.022f;
        }else{
            if((!hover&&(sea<-80||land>sea+.65f))||(hover&&fabsf(surface-pz)>1.4f)){
                speed=0;return;
            }
            pz=hover?surface:sea;
            m.roll=-steer*speed*.006f+.025f*sinf(timeGame*2);
            m.pitch=.025f*cosf(timeGame*3);
        }
        px=x;py=y;
    }
    if(!stream())fault="TRAVEL SECTOR";
    carX=px;carY=py;carZ=pz;heading=yaw;
    if(rail)towAngle=yaw;
}
