// Cast the two headlight fans on the road. Compare with world depth to
// avoid brightening the sky or painting straight through a wall.
void headlamps(){
    if(!driving||active.kind>=2||!vehicleHP||room>=0||night+rain<.08f)return;
    auto l=trim(active).lamps[0];
    float si=sinf(yaw),co=cosf(yaw),strength=min(1.f,night+rain*.65f);
    float forward=si*sn+co*cs,right=si*cs-co*sn;
    float tx=(viewX-px)*si+(viewY-py)*co-l[1],ty=(viewX-px)*co-(viewY-py)*si;
    for(int y=int(horizon)+1;y<H;y++){
        float z=(viewZ-pz)*focal/(y-horizon);
        if(z<1||z>38)continue;
        float inv=16160.f/z;
        float f=tx+z*(forward-80*right/focal),s=ty-z*(right+80*forward/focal);
        for(int x=0;x<W;x++,f+=right*z/focal,s+=forward*z/focal){
            if(f<=0||f>23||fabsf(s)>7||fabsf(depth[y][x]-inv)>.16f*inv)continue;
            if((damageMask&1)&&s<0)continue;
            float t=1-fabsf(fabsf(s)-l[0]-.045f*f)/(.68f+.23f*f);
            if(t<=0)continue;
            auto& c=pixels()[y*W+x];
            c=blend(c,0xffd9,int(strength*(1-f/23)*t*16));
        }
    }
}
float bikeLift(){
    auto& b=bikeSpec();float p=motorState.pitch;
    return .08f+jump-.01f*(p>0?b.rear:b.front)*sinf(p);
}
void drawVehicle(Vehicle& v,float x,float y,float z,float a,unsigned dents=0){
    shownPanels=&v==&active?damageMask:dents;
    unsigned available=reinterpret_cast<u16*>(v.mesh)[5978];
    shownPanels&=available|(available<<16);
    if(v.kind<3)shadow(x,y,z,v.kind?.67f:1.75f);
    if(v.kind>=3){
        bool own=&v==&active&&driving;
        float fog=fogDepth;
        if(own||v.id==towModel)fogDepth=0;
        model(v.mesh,sizeof v.mesh,x,y,z+(v.kind==5?-.45f:.08f),a,own?motorState.roll:0,own?motorState.pitch:0);
        fogDepth=fog;
        return;
    }
    if(&v==&active&&driving&&v.kind){
        z+=bikeLift()-.08f;
        model(v.mesh,sizeof v.mesh,x,y,z+.08f,a,motorState.roll,motorState.pitch+motorState.grade);
    }else if(&v==&active&&driving){
        float dx=sinf(a)*1.3f,dy=cosf(a)*1.3f;
        float front=surface(x+dx,y+dy,z),rear=surface(x-dx,y-dy,z);
        float grade=fabsf(front-z)<.85f&&fabsf(rear-z)<.85f?(front-rear)/2.6f:0;
        float lift=stage==BOUNCE?fabsf(motorState.roll)+2*fabsf(motorState.pitch):0;
        model(v.mesh,sizeof v.mesh,x,y,z+.08f+lift,a,motorState.roll,grade+motorState.pitch);
    }else model(v.mesh,sizeof v.mesh,x,y,z+.08f,a);
    if(&v==&active&&wreck.parts&&timeGame-wreck.start<1.6f){
        float t=timeGame-wreck.start,d=min(t,.85f),si=sinf(wreck.yaw),co=cosf(wreck.yaw);
        float u=wreck.side*d*3,f=wreck.along*d*2;
        loosePanel=wreck.parts&available;
        if(loosePanel)model(v.mesh,sizeof v.mesh,wreck.x+co*u+si*f,wreck.y-si*u+co*f,
            wreck.z+.08f+max(-.38f,t*(3.7f-5.8f*t)),wreck.yaw+d*.4f,-wreck.side*d*.4f,-wreck.along*d*.2f);
        loosePanel=0;
    }
    if(v.kind==2||(&v==&active&&(!driving||!vehicleHP)))return;
    float si=sinf(a),co=cosf(a),dir=si*sn+co*cs;
    int rear=dir>=0;
    bool braking=rear&&(&v==&active)&&(previous&(Brake|Hand));
    if(!braking&&night+rain<.25f)return;
    auto lamp=trim(v).lamps[rear];
    for(int side:{-1,1}){
        if(&v==&active&&side<0&&(damageMask&(1<<rear)))continue;
        float u=lamp[0]*side,f=lamp[1];
        auto pos=camera(x+si*f+co*u,y+co*f-si*u,z+lamp[2]+.08f);
        if(pos.z<1||pos.z>42)continue;
        auto p=project(pos);int i=int(p.x),j=int(p.y);
        if(unsigned(i)>=W||unsigned(j)>=H||depth[j][i]>p.z*1.1f)continue;
        glow(i,j,clamp(int(19/pos.z)+(braking?1:0),1,4),rear?0xf902:0xfffa,braking?32:24);
    }
}
bool visible(float x,float y,float limit){
    auto v=camera(x,y,0);
    return v.z>.5f&&v.z<limit&&fabsf(v.x)<.8f*v.z+2.5f;
}
void marker(float x,float y,float z,u16 color,float w){
    if(!visible(x,y,56))return;
    float h=z+1.35f+.16f*sinf(timeGame*4);
    auto a=camera(x-cs*w,y+sn*w,h),b=camera(x+cs*w,y-sn*w,h);
    triangle(a,b,camera(x,y,h-w*1.6f),0,color);
    triangle(a,b,camera(x,y,h+w),0,blend(color,white,8));
}
constexpr int bikeActors=182*8192+1024+6*8*4096;
constexpr int doorActors=bikeActors+3*8192;
void doorArrow(const Door& d){
    Point p=threshold(d);
    if(passage.time||!visible(p.x,p.y,38)||range(p.x,p.y)>sq(36))return;
    if(!readAt(actors,doorActors+24*8192,ped,2048)){fault="ACTORS.BIN";return;}
    float h=room<0?d.z:24;
    model(ped,2048,p.x,p.y,h+1.10f+.13f*sinf(timeGame*4),timeGame*2);
}
void characters(){
    extra.id=0;
    if(room<0){
        if(active.id&&range(carX,carY)<sq(53))drawVehicle(active,carX,carY,carZ,heading);
        if(path.n&&(stage==UNDERPASS||stage==GROVE)){
            for(int i=stage==GROVE?1:0;i<3;i++){
                float t=leader+1.5f*i;
                if(t>=path.n-1)continue;
                auto a=at(int(t)),b=at(int(t)+1);
                float x=a.x+(b.x-a.x)*(t-int(t)),y=a.y+(b.y-a.y)*(t-int(t));
                if(!visible(x,y,36))continue;
                float h=ground(x,y),dir=atan2f(b.x-a.x,b.y-a.y);
                if(h<-80)continue;
                extra.id=0;
                if(active.id!=481&&!vehicle(extra,481))return;
                drawVehicle(active.id==481?active:extra,x,y,h,dir);
                int pose=(9+i)*8+(int(timeGame*9)&7);
                if(!readAt(actors,8192*43+pose*4096,ped,sizeof ped)){fault="RIDERS";return;}
                model(ped,sizeof ped,x,y,h+.24f,dir);
            }
        }
        int vehicles=0,people=0;
        auto other=[&](int id,float x,float y,float z,float a,unsigned dents=0){
            if(vehicles>=6||!visible(x,y,44))return;
            vehicles++;
            auto& v=extra;v.id=0;
            if(!vehicle(v,id))return;
            if(dents&&!readPanels(v,dents))return;
            drawVehicle(v,x,y,z,a,dents);
            if(dents)v.id=0; // a later undamaged car may use this model
        };
        if(towModel&&range(carX,carY)<sq(50)&&vehicle(extra,towModel)){
            float offset=active.kind==6?18:active.id==583?4:8;
            float x=carX-offset*sinf(towAngle),y=carY-offset*cosf(towAngle),z=ground(x,y);
            drawVehicle(extra,x,y,fabsf(z-carZ)<2?z:carZ,towAngle);
            vehicles++;
        }
        if(stage==TAIL){
            other(412,goal.x,goal.y,enemyZ,enemyAngle,enemyHP<1200?3:enemyHP<2400?2:0);
            if(fireTime>.245f)glow(W/2,H/2,4,0xff60,14);
        }
        if(stage==BIKE_CHASE){
            other(461,goal.x,goal.y,enemyZ,enemyAngle);
            if(visible(goal.x,goal.y,44)){
                if(!readAt(actors,bikeActors,ped,sizeof ped)){fault="FREDDY";return;}
                model(ped,sizeof ped,goal.x,goal.y,enemyZ+.22f,enemyAngle);
            }
        }
        if(stage==BET||stage==BOUNCE)other(534,carX-4.5f,carY,carZ+.12f,heading);
        if((stage==SEVILLE||stage==SIEGE)&&!exchange)
            marker(emmetGun.x,emmetGun.y,emmetGun.z,green,.35f);
        if(stage==BOARDING||(stage==ESCAPE&&pursuit<0)){
            for(int j=2;j<4;j++){
                auto& p=crew[j];other(405,p.x,p.y,p.z,p.angle);
            }
        }else if(stage==ESCAPE&&routeId==22&&path.n)for(int j=0;j<2;j++){
            float t=pursuit-j*1.6f;if(t<0)continue;
            int i=int(t);auto a=at(i),b=at(i+1);
            float x=a.x+(b.x-a.x)*(t-i),y=a.y+(b.y-a.y)*(t-i);
            other(405,x,y,roadFloor(x,y),atan2f(b.x-a.x,b.y-a.y));
        }
        if(atRange()||stage==LEAVE_RANGE){
            other(549,tank.x,tank.y,tank.z,-101.85f*deg,stage==LEAVE_RANGE?15:0);
            if(targets&&stage!=TANK){
                if(!readAt(actors,182*8192,ped,1024)){fault="BOTTLE MESH";return;}
            }
            for(int i=0;i<5;i++)if(targets&(1<<i)){
                auto t=stage==TANK?tank:bottles[i];
                marker(t.x,t.y,t.z-.45f,0xf902,.22f);
                if(stage!=TANK)model(ped,1024,t.x,t.y,t.z-.25f,0);
            }
            if(blast>0){
                auto c=camera(tank.x,tank.y,tank.z+1);
                if(c.z>1){auto p=project(c);glow(int(p.x),int(p.y),int(18*blast),0xfd00,32);}
            }
        }
        for(auto& c:crowd)if(c.hp&&c.vehicle)other(c.model,c.x,c.y,c.z,c.angle,c.dents);
        for(int i=0;i<objectCount;i++){
            auto& o=nearby[i];if(got(o.id))continue;
            float x=o.x*.125f,y=o.y*.125f,z=o.z*.125f;
            if(o.kind>=400)other(o.kind,x,y,z,-deg*o.amount);
            else marker(x,y,z-.55f,o.kind<320?gold:green,.34f);
        }
        for(auto& c:crowd){
            if(!c.hp)continue;
            if(c.vehicle)continue;
            if(people>=4||!visible(c.x,c.y,32))continue;
            people++;
            bool running=stars&&(&c>=crowd+10);
            int pose=c.model*8+((int(timeGame*(running?13:7))+int(&c-crowd)*3)&7);
            if(!readAt(actors,(running?runners:8192*43)+pose*4096,ped,sizeof ped)){fault="PED READ";return;}
            shadow(c.x,c.y,c.z,.45f);
            model(ped,sizeof ped,c.x,c.y,c.z+.06f,c.angle);
        }
        for(int i=0;i<doorCount;i++)if(range(doors[i].x,doors[i].y)<sq(36))doorArrow(doors[i]);
        if(stage>=IDLEWOOD&&stage<=FREE)for(int i=0;i<100;i++){
            auto t=logic.tags[i];
            if(range(t[0],t[1])<sq(22))marker(t[0],t[1],t[2]-.2f,got(1800+i)?green:0x99bf,.38f);
        }
        bool doorway=stage==HAIR||stage==MEAL||stage==CHANGE||stage==DEN;
        if(!passage.time&&!doorway&&stage!=FREE&&stage!=DEALER&&stage!=BOUNCE&&stage!=BET&&!atRange()&&range(goal.x,goal.y)<sq(52)){
            float h=ground(goal.x,goal.y);
            if(!driving||stage!=INTRO)marker(goal.x,goal.y,(h<-80?pz:h)+1,0xf988,.42f);
        }
    }else doorArrow(doors[room]);
    bool seville=room<0&&((stage>=SIEGE&&stage<=BOARDING)||stage==RUNNER||stage==VAGOS||
        (!driving&&(stage==SAVANNA||stage==LSPD||stage==JEFFERSON||stage==PCJ)));
    if(seville||(stage>=BDUP&&stage<=HOMEWARD&&(room<0||stage==CLEAR_DEN))||(room<0&&(wave()||(stage==ROLLIN&&!driving)))||
        (room<0&&!driving&&(stage==ORDER||stage==EMMET||atRange()||stage==LEAVE_RANGE)))for(int i=0;i<5;i++){
        auto& p=crew[i];
        if(!p.hp||(stage==BOARDING&&pursuit<2.5f)||(!i&&driving&&!wave()&&!seville)||!visible(p.x,p.y,38))continue;
        bool hit=!seville&&swing[i]>.50f;
        int pose=(p.model+int(hit))*8+(hit?clamp(int((1.1f-swing[i])*13),0,7):p.limit?(int(timeGame*10)&7):0);
        int bank=p.model>=24?182*8192+1024+(pose-192)*4096:8192*43+pose*4096;
        if(!readAt(actors,bank,ped,sizeof ped)){fault="CREW READ";return;}
        shadow(p.x,p.y,p.z,.47f);model(ped,sizeof ped,p.x,p.y,p.z+.05f,p.angle);
        marker(p.x,p.y,p.z+.95f,(i&&stage<=HOMEWARD)||wave()||stage==SIEGE||stage==RUNNER||(stage==VAGOS&&i)?0xf902:green,.24f);
    }
    if(!driving||active.kind==1||active.kind==2){
        auto cj=reinterpret_cast<u8*>(screen[109]);
        int offset=-1,size=12288;
        float frame=0,roll=0,pitch=0,seat=0,height=0,z=pz+jump+.06f;
        if(driving){
            auto& b=bikeSpec();auto& m=motorState;
            roll=m.roll;pitch=m.pitch+m.grade;seat=.01f*b.seat;height=.01f*b.height;z=pz+bikeLift();
            int start=b.style<3?55+b.style*24:127+(b.style-3)*16;
            float lean=fabsf(roll);
            if(active.kind==2&&jump>0)frame=18+clamp(m.hop*7.f,0.f,5.f);
            else if(fabsf(speed)<.4f)frame=1;
            else if(active.kind==2){
                if(m.throttle>.05f)frame=(stride.fast?10:2)+m.spin;
            }else if(m.pitch>.12f)frame=13+min(2.f,m.pitch*5);
            else if(m.pitch<-.1f)frame=10+min(2.f,-m.pitch*6);
            else if(lean>.055f)frame=(roll>0?2:6)+min(3.f,lean*5);
            frame+=start;
        }else{
            shadow(px,py,pz,.52f);
            if(passage.time>0&&passage.time<=.8f)offset=doorActors+(min(11,int(passage.time*15))+12*greenShirt)*8192;
            else if(jump>0)frame=vz>2.6f?36+clamp((5-vz)*.83f,0.f,2.f):39+clamp((2.6f-vz)*.41f,0.f,3.f);
            else if(stride.landing>0)frame=43+clamp(3-stride.landing*15,0.f,3.f);
            else if(attack>0&&!armed)offset=((greenShirt?139:0)+36+clamp(int((.45f-attack)*13),0,5))*8192;
            else if(armed&&fabsf(speed)<.1f)offset=((greenShirt?139:0)+42)*8192;
            else if(fabsf(speed)<.1f)frame=fmodf(timeGame*2,4);
            else if(armed&&fabsf(speed)>3)frame=47+phase*8;
            else if(fabsf(speed)>6)frame=26+phase*10;
            else if(fabsf(speed)>3)frame=16+phase*10;
            else frame=4+phase*12;
        }
        if(offset<0)offset=motionBase+(int(frame)+207*greenShirt)*size;
        else size=8192;
        if(!readAt(actors,offset,cj,size)){fault="CJ READ";return;}
        model(cj,size,px,py,z,yaw,roll,pitch,frame-int(frame),seat,height);
        if(driving&&active.kind==1&&(stage==BIKE_CHASE||stage==BURGER)){
            if(!readAt(actors,bikeActors+4096,ped,sizeof ped)){fault="OG LOC";return;}
            model(ped,sizeof ped,px,py,z,yaw,roll,pitch,0,-.51f,.24f);
        }
    }
}
// Two scrolling samples of the original ripple texture, plus the wake.
void waterSurface(){
    static u8 waves[1024],wake[1024];
    static bool ready;
    if(!ready){
        ready=readAt(atlas,34304,waves,1024)&&readAt(atlas,35328,wake,1024);
        if(!ready){fault="WATER TEXTURES";return;}
    }
    float height=viewZ-pz,si=sinf(yaw),co=cosf(yaw);
    int step=int(timeGame*6);
    for(int j=int(horizon)+1;j<H;j++){
        float d=height*focal/(j-horizon);
        if(d>72)continue;
        float f=d*2/focal,u=(viewX+d*sn)*2-cs*f*80,v=(viewY+d*cs)*2+sn*f*80;
        int z=int(16160/d);
        u16 base=blend(waterTint,haze,clamp(int(d*.44f),0,32));
        for(int i=0;i<W;i++,u+=cs*f,v-=sn*f){
            if(depth[j][i]>z)continue;
            int a=int(u),b=int(v);
            int l=waves[((a+step)&31)+32*(b&31)]+waves[(b&31)+32*((a-step)&31)]-194;
            u16 color=blend(base,l>0?white:0,min(9,abs(l)/6));
            float x=u*.5f-px,y=v*.5f-py;
            float behind=-x*si-y*co;
            if(behind>2&&behind<16&&fabsf(speed)>2){
                int k=int(16+(x*co-y*si)*42/(behind+3));
                if(unsigned(k)<32)color=blend(color,white,wake[k+32*int((behind-2)*2)]/10);
            }
            pixels()[j*W+i]=color;depth[j][i]=z;
        }
    }
}
void railBed(){
    bool tram=active.id==449;
    int n=tram?300:926;
    for(int k=-3;k<=4;k++){
        Target pair[2];if(!railPair(tram,(railIndex+n+k)%n,pair))return;
        auto a=pair[0],b=pair[1];float dx=b.x-a.x,dy=b.y-a.y;
        float len=max(.01f,sqrtf(dx*dx+dy*dy));
        auto pos=[&](float t,float side,float h){
            return camera(a.x+t*dx+side*dy/len,a.y+t*dy-side*dx/len,a.z+(b.z-a.z)*t+h);
        };
        auto strip=[&](float x,float y,float w,float e,float h,u16 c){
            auto l=pos(x,w,h),r=pos(x,e,h),p=pos(y,w,h),q=pos(y,e,h);
            triangle(l,r,p,0,c);triangle(p,q,r,0,c);
        };
        strip(0,1,-1.45f,1.45f,.01f,0x52aa);
        for(float side:{-.8f,.8f})strip(0,1,side-.08f,side+.08f,.1f,0xad55);
        if(!tram)for(int j=0;j<len;j++){
            float t=j/len;if(range(a.x+dx*t,a.y+dy*t)<sq(42))strip(t,t+.24f/len,-1.27f,1.27f,.05f,0x6224);
        }
    }
}
void drawWorld(unsigned keys){
    bool rear=driving&&(keys&AimKey);
    float angle=yaw+(rear?pi:(keys&LookLeft)?-1.42f:(keys&LookRight)?1.42f:0);
    cs=cosf(angle);sn=sinf(angle);
    float back=(driving?(active.kind?5.4f:9.f):4.1f)+camMode*2.6f;
    viewZ=pz+(driving?(active.kind?2.54f:3.4f):2.28f)+camMode*1.7f+jump*.35f;
    horizon=29-camMode*6;
    if(driving&&(active.kind>=3||towModel)){
        back=active.id==577||active.id==592?46:active.kind==6?(active.id==449?15:32):towModel?20:air()?18:14;
        back+=camMode*5;viewZ=pz+back*.36f;horizon=21;
        if(towModel&&!rear&&!(keys&(LookLeft|LookRight))){cs=cosf(yaw+.37f);sn=sinf(yaw+.37f);}
    }
    if(room>=0){back=camMode?2.6f:1.9f;viewZ=pz+1.7f;horizon=33;}
    for(float t=.6f;t<back&&(!driving||active.kind<3);t+=.4f){
        float h=surface(px-t*sn,py-t*cs,pz);
        if(h<-90||h>viewZ-.25f){back=max(.8f,t-.25f);break;}
    }
    viewX=px-back*sn;viewY=py-back*cs;
    memset(depth,0,sizeof depth);
    sky();buildings(driving&&active.kind==6?back*1.1f:0);
    if(driving&&active.kind==6)railBed();
    if(driving&&(active.kind==5||(active.id==539&&fabsf(pz-waterAt(px,py))<.2f)))waterSurface();
    // Thin shop facades are missing from the single-layer collision field.
    // Pull in only when the rendered depth hides the character's torso.
    if(!driving&&back>2){
        int y=clamp(int(horizon+(viewZ-pz-1.25f)*focal/back),0,H-1);
        float distance=16160.f/max(1,int(depth[y][W/2]));
        if(distance<back-.45f){
            back=max(1.f,back-distance-.22f);viewX=px-back*sn;viewY=py-back*cs;
            viewZ=pz+1.4f+back*.18f;memset(depth,0,sizeof depth);sky();buildings();
        }
    }
    lightEffects();headlamps();characters();
    if(room<0&&active.id&&!active.kind&&vehicleHP<1000&&range(carX,carY)<sq(30)){
        float sx=sinf(heading),sy=cosf(heading),front=trim(active).lamps[0][1]*.65f;
        for(int i=0;i<6;i++){
            float t=fmodf(timeGame*1.6f+i*.17f,1.f);
            auto hood=camera(carX+sx*(front-t)+sy*.22f*sinf(i+timeGame),carY+sy*(front-t),carZ+1.05f+t*2.7f);
            if(hood.z<1)continue;
            auto p=project(hood);
            int x=int(p.x),y=int(p.y);
            if(unsigned(x)<W&&unsigned(y)<H&&depth[y][x]<p.z*1.1f)
                glow(x,y,clamp(int((25+t*50)/hood.z),1,12),vehicleHP<360?0x1082:0xbdf7,int((1-t)*21));
        }
    }
    precipitation();
    for(int y=134;y>=0;y--)for(int x=239;x>=0;x--){
        u16 c=pixels()[y*2/3*W+x*2/3];
        screen[y][x]=swap(c);
    }
    if(hurt>.5f){box(0,0,240,2,0xf800);box(0,133,240,2,0xf800);}
    if(armed&&!driving){box(116,66,9,1,white);box(120,62,1,9,white);}
}
void sprite(int x,int y,const u16* p,int w){
    for(int j=0;j<w;j++)for(int i=0;i<w;i++,p++)
        if(*p!=0xf81f&&unsigned(x+i)<240&&unsigned(y+j)<135)screen[y+j][x+i]=swap(*p);
}
bool zoomMap;
int mapCol,mapRow,mapFilter;
void radar(bool full){
    int cx=full?65:30,cy=full?67:106;
    float x=room<0?px:returnX,y=room<0?py:returnY;
    if(full){
        int pos=zoomMap?29696+(mapRow*33+mapCol)*9216:0;
        if(!readAt(tiles,pos,depth,zoomMap?9216:28800)){fault="MAP.BIN";return;}
        for(int j=0;j<120;j++)for(int i=0;i<120;i++){
            auto color=zoomMap?mapColors[reinterpret_cast<u8*>(depth)[j*4/5*96+i*4/5]]:
                               reinterpret_cast<u16*>(depth)[j*120+i];
            screen[7+j][5+i]=swap(color);
        }
    }else{
        float u=(x+3000)*.256f,v=(3000-y)*.256f;
        // Keep only the centre 64x64 around CJ. The depth buffer is free
        // after scaling the world and before the audio mix.
        static int left=-1000,top=-1000;
        if(u-left<22||u-left>=42||v-top<22||v-top>=42){
            int a=clamp(int(u/48+.5f),0,32),b=clamp(int(v/48+.5f),0,32);
            auto src=reinterpret_cast<u8*>(depth);
            if(!readAt(tiles,29696+(b*33+a)*9216,src,9216)){fault="MAP.BIN";return;}
            left=clamp(int(u)-32,a*48-48,a*48-16);top=clamp(int(v)-32,b*48-48,b*48-16);
            int x=left+48-a*48,y=top+48-b*48;
            for(int j=0;j<64;j++)memcpy(mapbits+j*64,src+(y+j)*96+x,64);
        }
        u-=left;v-=top;
        for(int j=-22;j<=22;j++)for(int i=-22;i<=22;i++){
            if(i*i+j*j<=441){
                int col=int(u+i*cs-j*sn),row=int(v+i*sn+j*cs);
                screen[cy+j][cx+i]=swap(mapColors[mapbits[row*64+col]]);
            }
            auto c=icons.rim[(22-abs(j))*23+22-abs(i)];
            if(c!=0xf81f)screen[cy+j][cx+i]=swap(c);
        }
        sprite(cx-5-int(sn*19),cy-5-int(cs*19),icons.blip[1],10);
    }
    auto dot=[&](float gx,float gy,int icon,bool edge){
        float dx=full?gx/50:((gx-x)*cs-(gy-y)*sn)*.256f;
        float dy=full?-gy/50:((x-gx)*sn+(y-gy)*cs)*.256f;
        if(full&&zoomMap){
            dx=(gx+3000)*.32f-mapCol*60;dy=(3000-gy)*.32f-mapRow*60;
            if(fabsf(dx)>59||fabsf(dy)>59)return;
        }
        float d=dx*dx+dy*dy;
        if(!full&&d>324){
            if(!edge)return;
            float scale=18/sqrtf(d);dx*=scale;dy*=scale;
        }
        int u=cx+int(dx),v=cy+int(dy);
        if(icon<0){box(u,v,2,2,0xfbc1);return;}
        if(icon>16)return;
        const u16* pattern=icon>=9?extraBlips[icon-9]:icons.blip[icon];
        if(!edge&&(!full||!zoomMap)){
            if(u<3||u>237||v<3||v>132)return;
            for(int j=0;j<6;j++)for(int i=0;i<6;i++){
                u16 c=pattern[(j*10+5)/6*10+(i*10+5)/6];
                if(c!=0xf81f)screen[v+j-3][u+i-3]=swap(c);
            }
        }else{
            if(edge&&icon&&sq(gx-x)+sq(gy-y)<sq(full?(zoomMap?31.f:500.f):36.f)){
                if(full)u=clamp(u+(u>106?-10:10),10,120);
                else u=cx+(dx<0?-10:10);
            }
            sprite(u-5,v-5,pattern,10);
        }
    };
    if(!full&&routeAssist)for(unsigned i=0;i<path.n;i++){auto p=at(i);dot(p.x,p.y,-1,false);}
    for(int i=0;i<doorCount;i++){
        auto& d=doors[i];int icon=d.kind==17?11:d.kind;
        if(!icon||icon>16||(!full&&range(d.x,d.y)>sq(69)))continue;
        int category=icon==5?2:icon>=11&&icon<=14?icon-8:icon==2?0:1;
        if(full&&mapFilter&&mapFilter!=category)continue;
        if(!full&&stage!=FREE&&sq(d.x-goal.x)+sq(d.y-goal.y)<9)continue;
        dot(d.x,d.y,icon,false);
    }
    if(full?(!mapFilter||mapFilter==7):(driving&&active.kind!=2))for(auto g:logic.garage)dot(g[0],g[1],8,false);
    if(stage==SEVILLE&&!exchange)dot(emmetGun.x,emmetGun.y,7,false);
    if(stage!=FREE)dot(goal.x,goal.y,stage==HOME?2:stage==RYDER?3:stage==SWEET||stage==HOOD||stage==DRIVE_THRU||stage==NINES||stage==DRIVE_BY||stage==SWEETS_GIRL||stage==CESAR?4:
        stage==BARBER||stage==HAIR?5:stage==PIZZA||stage==MEAL?6:stage==OG_LOC||stage==RUNNING?15:7,true);
    dot(x,y,0,true);
}
const char* objective(){
    static const char* names[]={"GET THE BMX","CJ / ON FOOT","GET THE BMX","UNDERPASS","GROVE STREET",
        "RYDER / ON FOOT","GET IN PICADOR","BARBER SHOP","I BARBER / E CUT","PIZZA SHOP","I PIZZA / E EAT","RETURN PICADOR",
        "SWEET / ON FOOT","GET GREENWOOD","IDLEWOOD","HOLD E / TAG 1","HOLD E / TAG 2","EAST LS",
        "HOLD E / TAG 3","HOLD E / TAG 4","HOLD E / TAG 5","RETURN HOME","FREE ROAM",
        "SWEET / ON FOOT","VISIT B DUP","STOP THE DEALER","I ENTER THE DEN","CLEAR THE DEN","TAKE RYDER HOME",
        "SWEET / ON FOOT","CLUCKIN BELL","CHASE BALLAS","GROVE STREET","SMOKE'S HOUSE",
        "SWEET / ON FOOT","VISIT EMMET","SHOOT BOTTLE","SHOOT THREE","SHOOT FIVE","HIT GAS TANK",
        "GET IN GLENDALE","SMOKE'S HOUSE","GO TO BINCO","BUY SHIRT","LEAVE BINCO",
        "SWEET / ON FOOT","BALLAS TURF","BALLAS 1","BALLAS 2","BALLAS 3","BALLAS 4","PAY N SPRAY","GROVE STREET",
        "SWEET / ON FOOT","RESCUE SWEET","CLEAR SEVILLE","FOUR DOOR CAR","PICK UP SWEET","GROVE STREET",
        "SWEET / ON FOOT","WILLOWFIELD","GET IN SAVANNA","UNITY STATION","A D BET / E GO","LOWRIDER",
        "SMOKE / ON FOOT","POLICE STATION","FREDDY'S HOUSE","GET ON THE PCJ","CHASE FREDDY","CLEAR VAGOS","BURGER SHOT",
        "SMOKE / ON FOOT","JEFFERSON","STOP THE DEALER"};
    static_assert(sizeof names/sizeof *names==RUNNER+1);
    return names[stage];
}
void hud(){
    if(room<0&&options[2])radar(false);
    equip(spraying()?365:armed?weapon:0);
    sprite(167,5,gun.pic,22);
    auto bar=[](int y,int n,u16 c){
        box(191,y,40,5,0);box(192,y+1,38,3,blend(c,0,19));
        box(192,y+1,clamp(n,0,100)*38/100,3,c);
    };
    if(armor)bar(16,armor,0xefff);
    bar(22,health,rgb(185,52,48));
    for(int pass=0;pass<2;pass++){
        auto glyph=[&](int x,int y,int k,u16 c){
            auto p=k==12?icons.star:icons.digit[k];int w=k==12?11:7;
            for(int i=0;i<(k==12?121:70);i++)if(p[i]>20){
                if(!pass){if(p[i]>90)box(x+i%w-1,y+i/w-1,3,3,0);}
                else {
                    auto& dst=screen[y+i/w][x+i%w];
                    dst=swap(blend(swap(dst),c,min(32,(int(p[i])+5)/8)));
                }
            }
        };
        int t=int(minutes);
        int digits[]={t/600,(t/60)%10,11,(t%60)/10,t%10};
        for(int i=0;i<5;i++)glyph(192+i*8,4,digits[i],0xffff);
        int cash=max(0,money);u16 color=rgb(54,125,70);
        for(int i=0;i<8;i++,cash/=10)glyph(224-i*8,29,cash%10,color);
        glyph(160,29,10,color);
        if(stars)for(int i=0;i<6;i++)glyph(220-13*i,42,12,i<stars?0xff54:0x39c7);
    }
    if(armed&&!spraying()&&gun.clip){
        int mag=1+(ammo-1)%gun.clip,spare=ammo-mag;
        int a=spare>999?4:spare>99?3:spare>9?2:1,b=mag>99?3:mag>9?2:1;
        int x=164-(a+b+1)*6;
        number(x,13,spare,a);text(x+6*a,13,"-");number(x+6*(a+1),13,mag,b);
    }
    if(stage==TAIL){text(7,7,"BALLAS");box(7,17,62,5,0);box(8,18,clamp(enemyHP/50,0,60),3,0xe90a);}
    if(stage==SEVILLE||stage==SIEGE){
        text(7,7,"SWEET");box(7,17,62,5,0);box(8,18,enemyHP*60/100,3,green);
    }
    if(wave()||stage==RESPRAY){
        text(7,7,objective());box(7,17,62,5,0);box(8,18,vehicleHP*60/maxVehicleHP,3,green);
    }
    if(driving&&active.kind<2&&!wave()&&stage!=RESPRAY&&stage!=BOUNCE){
        box(7,77,43,5,0);
        box(8,78,vehicleHP*41/maxVehicleHP,3,vehicleHP<500?0xe90a:vehicleHP<1000?gold:green);
    }
    if(atRange())text(6,7,objective(),gold);
    if(stage>=CESAR)text(6,7,objective(),gold);
    if(stage==BET){text(6,18,"$");number(13,18,exchange,4,green);}
    if(stage==BOUNCE){
        number(6,18,enemyHP,3,green);text(25,18,"/160");
        box(59,102,172,18,black);box(87,102,2,18,gold);
        for(int i=targets;i<32;i++){
            int x=88+(int(cues[i].ms)-int(pursuit)/16)/10;
            if(x>224)break;
            text(x-3,108,cues[i].key==1?"W":cues[i].key==2?"D":cues[i].key==3?"S":"A",
                 abs(x-88)<=24?green:white);
        }
    }
    if(room>=0)text(6,7,stage==CLEAR_DEN?"E FIGHT / I EXIT":stage==CHANGE?"E GREEN SHIRT $30 / I EXIT":"I EXIT / E USE");
    else if(atSpray())text(130,120,stage==RESPRAY?"E FREE RESPRAY":"E PAY N SPRAY $100",gold);
    else if(nearDoor>=0)text(172,120,"I ENTER",gold);
    else if(!driving&&active.id&&range(carX,carY)<25)text(172,120,"F RIDE",green);
    if(spray>0){box(80,85,80,5,0);box(81,86,int(spray*60),3,green);}
    if(typing){box(5,5,153,13,0);text(9,8,typed?code:"CHEAT",white);}
    else if(stage!=BOUNCE&&msgTime>0&&message&&(talking<0||!options[0])){
        int w=int(strlen(tr(message)))*6;
        box(117-w/2,101,w+6,12,black);text(120-w/2,103,message,white);
    }
}
