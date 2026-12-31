// One depth buffer doubles as texture storage while the library is open.
alignas(4) u16 depth[H][W];
struct V{float x,y,z;};
V points[vertexLimit];
float cx,cy,cz,ca,sa,focal,sky,light,centerX;
bool showroom;
int bright;
void camera(float x,float y,float z,float yaw,float horizon,float zoom,bool preview=false){
    cx=x;cy=y;cz=z;ca=cosf(yaw);sa=sinf(yaw);sky=horizon;focal=zoom;
    showroom=preview;centerX=preview?175:120;
    if(preview)for(int j=41;j<101;j++)std::fill(depth[j]+120,depth[j]+230,0);
    else{memset(depth,0,sizeof depth);menuFrame=-1;}
    bright=32;
}
V project(float x,float y,float z){
    x-=cx;z-=cz;float d=x*sa+z*ca,r=x*ca-z*sa;
    return d<.14f?V{r,cy-y,d-.14f}:V{centerX+focal*r/d,sky+focal*(cy-y)/d,8192/d};
}
inline u16 tint(u16 c,int k){
    return ((((c&0xf81f)*k)>>5)&0xf81f)|((((c&0x07e0)*k)>>5)&0x07e0);
}
u16 color(int r,int g,int b){return (clamp(r,0,255)>>3)<<11|(clamp(g,0,255)>>2)<<5|(clamp(b,0,255)>>3);}
void line(int x,int y,int x1,int y1,u16 c){
    int n=max(abs(x1-x),abs(y1-y));if(n>2000)return;
    for(int i=0;i<=n;i++){
        int u=x+(x1-x)*i/max(1,n),v=y+(y1-y)*i/max(1,n);
        if(unsigned(u)<W&&unsigned(v)<H)screen[v][u]=flip(c);
    }
}
void pic(int offset,int x,int y,int w,int h){
    auto a=(u16*)(art+offset);
    for(int j=max(-y,0);j<min(h,H-y);j++)for(int i=max(-x,0);i<min(w,W-x);i++)
        if(a[j*w+i])screen[y+j][x+i]=a[j*w+i];
}
void triangle(V a,V b,V c,u16 rgb){
    if(a.y>b.y)std::swap(a,b);
    if(b.y>c.y)std::swap(b,c);
    if(a.y>b.y)std::swap(a,b);
    int top=max(0,int(ceilf(a.y-.5f))),bottom=min(H,int(ceilf(c.y-.5f)));
    if(showroom){top=max(41,top);bottom=min(101,bottom);}
    if(top>=bottom||max(a.x,max(b.x,c.x))<0||min(a.x,min(b.x,c.x))>=W)return;
    float inv=1/(c.y-a.y),dx=(c.x-a.x)*inv,dz=(c.z-a.z)*inv;
    for(int pass=0;pass<2;pass++){
        V p=pass?b:a,q=pass?c:b;
        int lo=max(top,int(ceilf(p.y-.5f))),hi=min(bottom,int(ceilf(q.y-.5f)));
        if(hi<=lo)continue;
        float r=1/(q.y-p.y),du=(q.x-p.x)*r,dv=(q.z-p.z)*r;
        for(int y=lo;y<hi;y++){
            float x=a.x+dx*(y+.5f-a.y),z=a.z+dz*(y+.5f-a.y);
            float u=p.x+du*(y+.5f-p.y),v=p.z+dv*(y+.5f-p.y);
            if(x>u){std::swap(x,u);std::swap(z,v);}
            int l=max(0,int(ceilf(x-.5f))),end=min(W,int(ceilf(u-.5f)));
            if(showroom){l=max(120,l);end=min(230,end);}
            if(l>=end)continue;
            float step=(v-z)/(u-x);z+=step*(l+.5f-x);
            for(int j=l;j<end;j++,z+=step)if(z>depth[y][j]){depth[y][j]=u16(z);screen[y][j]=rgb;}
        }
    }
}
void face(V a,V b,V c,u16 rgb){
    if(a.z>0&&b.z>0&&c.z>0){triangle(a,b,c,rgb);return;}
    if(a.z<=0&&b.z<=0&&c.z<=0)return;
    V poly[4],in[]={a,b,c};int n=0;
    for(int j=0;j<3;j++){
        V p=in[j],q=in[(j+1)%3];
        if(p.z>0)poly[n++]=p;
        if((p.z>0)==(q.z>0))continue;
        if(p.z>0)std::swap(p,q);
        float d=8192/q.z,t=-p.z/(d-.14f-p.z);
        poly[n++]={centerX+(p.x*focal*(1-t)+(q.x-centerX)*d*t)/.14f,
                   sky+(p.y*focal*(1-t)+(q.y-sky)*d*t)/.14f,8192/.14f};
    }
    triangle(poly[0],poly[1],poly[2],rgb);if(n==4)triangle(poly[0],poly[2],poly[3],rgb);
}
struct Rig{
    struct Pivot{int kind;float x,y,z;} pivot[24];
    u8 joint[2176];
} rig;
static_assert(sizeof(Rig)==2560);
// Godot models look along -Z. Rotate hinges in their local space before yaw.
void mesh(const u8* blob,float x,float y,float z,float yaw,float scale=1,float roll=0,float py=0,float pz=0,bool steering=false){
    auto a=(const u16*)blob;int nv=a[0],nf=a[1];auto v=(const int16_t*)(a+2);
    if(nv>vertexLimit)return;
    float co=cosf(yaw),si=sinf(yaw),cr=cosf(roll),sr=sinf(roll),k=scale/512;
    bool moving=blob==vehicleCache.bytes&&page==Play;
    float cs[5],sn[5];
    if(moving){
        float turns[]={0,door*1.14f,hood*1.2f,trunk*1.18f,wheel};
        for(int j=1;j<=4;j++){cs[j]=cosf(turns[j]);sn[j]=sinf(turns[j]);}
    }
    for(int i=0;i<nv;i++,v+=3){
        float u=v[0]*k,h=v[1]*k-py,w=v[2]*k-pz;
        if(moving&&rig.joint[i]&&rig.joint[i]<24){
            auto& p=rig.pivot[rig.joint[i]];int j=p.kind;
            if(j==1){
                float a=u-p.x,b=w-p.z;
                u=p.x+a*cs[1]-b*sn[1];w=p.z+a*sn[1]+b*cs[1];
            }else if(j>=-3&&j<=4&&j!=0){
                float a=h-p.y,b=w-p.z,c=cs[abs(j)],r=j>0?sn[j]:-sn[-j];
                w=p.z+a*r+b*c;h=p.y+a*c-b*r;
            }
        }
        if(steering)points[i]=project(x+u*cr+h*sr,y+h*cr-u*sr,z-w);
        else{
            float b=h*sr+w*cr+pz;
            points[i]=project(x+co*u-si*b,y+py+cr*h-sr*w,z-si*u-co*b);
        }
    }
    auto f=(const u16*)v;
    for(int i=0;i<nf;i++,f+=4)if(f[0]<nv&&f[1]<nv&&f[2]<nv){
        if(moving&&rig.joint[f[0]]<24){
            auto& p=rig.pivot[rig.joint[f[0]]];
            if((p.kind==5&&!(s.installed&2))||(p.kind==6&&!(s.installed&8))||
               (p.kind==4&&p.x<=0&&p.z<0&&!(s.installed&1)))continue;
        }
        face(points[f[0]],points[f[1]],points[f[2]],flip(tint(f[3],bright)));
    }
}
void shadow(float x,float z,float w,float h,float yaw){
    float co=cosf(yaw),si=sinf(yaw);V mid=project(x,.031f,z),last={};
    for(int i=0;i<=12;i++){
        float a=i*PI/6,u=cosf(a)*w,v=sinf(a)*h;
        V p=project(x+co*u+si*v,.031f,z-si*u+co*v);
        if(i)face(mid,last,p,flip(tint(0x2946,bright)));
        last=p;
    }
}
float vehicleY,vehicleMid,vehicleLength,vehicleHeight;
void car(float x,float z,float yaw,int which,bool demo=false){
    float co=cosf(yaw),si=sinf(yaw);int bits=demo?15:s.installed;
    bool bus=which>=23&&which<=25;
    if(which){
        if(vehicleCache.key!=1+vehicles[which]){
            if(!fetch(vehicleCache,0,vehicles[which]))return;
            if(!readAt(rigs,vehicles[which]*sizeof rig,&rig,sizeof rig)){failed=true;return;}
            auto a=(int16_t*)vehicleCache.bytes;int low=0,high=0,front=32767,rear=-32768;
            for(int j=0;j<a[0];j++){
                int y=a[3+j*3],v=a[4+j*3];
                low=min(low,y);high=max(high,y);front=min(front,v);rear=max(rear,v);
            }
            vehicleY=-low/512.f;
            vehicleHeight=(high-low)/512.f;vehicleLength=(rear-front)/512.f;
            vehicleMid=(rear+front)/1024.f;
        }
    }
    float length=which?vehicleLength:4.04f,mid=which?vehicleMid:.22f;
    if(showroom){
        float height=which?vehicleHeight:1.5f;
        float distance=max(length*1.14f,height*2.5f);
        cy=height*.5f+.15f*distance;
        x=si*mid;z=distance+co*mid;
    }
    bool bike=which>=20&&which<=22;
    shadow(x-si*mid,z-co*mid,bus?1.48f:bike?.34f:1.04f,length*.51f,yaw);
    if(which){
        mesh(vehicleCache.bytes,x,vehicleY,z,yaw);return;
    }
    float y=.73f;
    mesh(art+bodyGeo,x,y,z,yaw);
    float a=demo?0:door*1.14f;
    float du=-.68f*(1-cosf(a))-.65f*sinf(a),dw=.65f*(1-cosf(a))-.68f*sinf(a);
    mesh(art+driverGeo,x+co*du+si*dw,y,z-si*du+co*dw,yaw+a);
    mesh(art+hoodGeo,x,y,z,yaw,1,demo?0:hood*1.2f,.25f,-.89f);
    mesh(art+lidGeo,x,y,z,yaw,1,demo?0:-trunk*1.18f,.22f,1.56f);
    if(bits&2)mesh(art+engineGeo,x,y,z,yaw);
    if(bits&4)mesh(art+batteryGeo,x,y,z,yaw);
    if(bits&8)mesh(art+car01_coolantGeo,x+si*1.37f,y,z+co*1.37f,yaw);
    for(int i=0;i<4;i++){
        if(!i&&!(bits&1))continue;
        float u=(i&1?.68f:-.68f),w=i<2?1.063f:-1.352f;
        mesh(art+wheelGeo,x+co*u+si*w,.3f,z-si*u+co*w,yaw+(i<2&&!demo?steer*.42f:0),1,wheel);
    }
    for(int i=-1;i<=1;i+=2){
        V q=project(x+i*.53f*co-2.17f*si,y+.04f,z-i*.53f*si-2.17f*co);
        if(q.z<=0||q.z>6600||showroom)continue;
        int w=clamp(int(q.z*focal/46000),1,15);
        if((x-cx)*si+(z-cz)*co>0)fill(int(q.x)-w/2,int(q.y),w,max(1,w/2),s.brake||s.light?0xfa24:0xa882);
    }
}
void horizon(float time,float yaw){
    float sun=sinf((time-6)*PI/12);
    light=clamp(sun*3+.38f,0.f,1.f);bright=9+int(23*light);
    float dusk=clamp(1.05f-fabsf(sun)*3,0.f,1.f);
    int sy=int(sky);int sx=120+int(sinf((time-18)*.27f-yaw+.47f)*152);
    for(int y=0;y<sy+1;y++){
        float t=clamp(y/float(max(1,sy)),0.f,1.f);t*=t;
        u16 c=color(14+light*(56+140*t)+dusk*(66+138*t),20+light*(128+67*t)+dusk*48*t,
                    42+light*(157-34*t)+dusk*19);
        std::fill(screen[y],screen[y]+W,flip(c));
    }
    if(light<.25f)for(int j=0;j<66;j++){u32 h=mix(j);fill((h+int(yaw*80))%240,(h>>10)%max(1,sy),1,1,paper);}
    int alt=int(sky-9-36*abs(sun));
    for(int y=-8;y<=8;y++){
        int w=int(sqrtf(64-y*y));fill(sx-w,alt+y,w*2+1,1,light>.1f?0xff94:0xdf5e);
    }
    for(int j=0;j<2;j++)for(int x=0;x<W;x++){
        int k=(x+int(yaw*134)+16384)&1023;
        int u=k/(j?13:24);float f=k%(j?13:24)/float(j?13:24);
        int h=int(((mix(u+91*j)%14)*(1-f)+(mix(u+1+91*j)%14)*f)*(j?.48f:1))+2;
        fill(x,sy-h,1,h+1,tint(j?0xad0f:0xc579,bright));
    }
}
void landscape(float time,float yaw,bool demo){
    horizon(time,yaw);
    float beam=demo?0:yaw-s.angle,co=cosf(beam),si=sinf(beam);
    auto asphalt=(u16*)(art+roadMap);auto sand=(u16*)(art+((s.base/1000)%5==3?redSandMap:sandMap));
    int sy=int(sky);
    for(int y=sy+1;y<H;y++){
        float d=cy*focal/(y+.5f-sky),step=d/focal;
        std::fill(depth[y],depth[y]+W,u16(8192/d));
        float x0=cx+d*sa-120*step*ca,z0=cz+d*ca+120*step*sa;
        int du=int(step*ca*65536),dv=int(-step*sa*65536);
        int u=int(x0*65536),v=int(z0*65536);
        float a=demo?0:road(z0);
        for(int block=0;block<W;block+=24){
            float b=demo?0:road(z0-(block+24)*step*sa);
            int r=int(a*65536),dr=int((b-a)*65536/24);a=b;
            for(int x=block;x<block+24;x++,u+=du,v+=dv,r+=dr){
                int off=abs(u-r);
                u16 c=sand[((u>>13)&63)+((v>>7)&4032)];
                if(off<274000){
                    c=asphalt[(((v>>14)&63)<<6)+(((u-r+274000)>>13)&63)];
                    if(off>254000&&off<262000)c=flip(0xe6d6);
                    if(off<5000&&((v>>16)&15)<9)c=flip(0xff32);
                }
                int k=bright;
                if(s.light&&s.inside&&!demo&&d<48){
                    float u=(x-120)*step;
                    float fwd=d*co-u*si;
                    float across=u*co+d*si;
                    if(s.cam){float back=s.cam==1?6.6f:5.7f;fwd-=back*co;across-=back*si;}
                    if(fwd>0)k+=int((32-k)*clamp(2-fabsf(across)/(1.6f+fwd*.24f),0.f,1.f)*min(1.f,(48-d)*.055f));
                }
                screen[y][x]=k==32?c:flip(tint(flip(c),k));
            }
        }
    }
    pump();
    for(int j=-7;j<=7;j++){
        int i=int(cz/40)+j;float z=i*40+12,x=(demo?0:road(z))-6;
        V p=project(x,9.5f,z);if(p.z<=0)continue;
        mesh(art+villanyoszlopGeo,x,0,z,0);
        if(j<7){
            float x1=(demo?0:road(z+40))-6;
            for(int side=-1;side<=1;side+=2){
                V a=project(x+side*1.1f,10,z),b=project(x1+side*1.1f,10,z+40);
                if(a.z>0&&b.z>0)line(a.x,a.y,b.x,b.y,0x52aa);
            }
        }
    }
    for(int j=-16;j<=16;j++){
        int i=int(cz/13)+s.base/13+j;u32 h=mix(i+u32(s.seed));
        float z=i*13-s.base+int(h%12),x=(demo?0:road(z))+(h&1024?1:-1)*(8+int((h>>6)%32));
        V p=project(x,1,z);if(p.z<=0||p.x<-40||p.x>280||(!demo&&fabsf(z-siteZ)<12&&x*side>0))continue;
        if(p.z>200)shadow(x,z,.85f,.36f,.25f);
        mesh(art+(h%5==1?halott_faGeo:h%5==0?ko01Geo:cactiGeo),x,0,z,h%6,.8f+(h%14)*.06f);
    }
    for(int j=-4;j<=4;j++){
        int i=int(cz/85)+s.base/85+j;u32 h=mix(i+99);
        float z=i*85-s.base,x=(demo?0:road(z))+(i%2?1:-1)*(93+h%72);
        if(project(x,5,z).z>0)mesh(art+(j%2?big_rockGeo:big_rock_2Geo),x,-1,z,h%7,52+h%50);
    }
}
void motion(int id,float x,float y,float z,float yaw,float size){
    static int loaded=-1;static Row row;
    if(id!=loaded){if(!record(3,id,row))return;loaded=id;}
    int i=int(anim*1000/max(1,int(row.ms)))%row.frames;
    if(lastMotion!=id*1000+i){
        if(!frame(3,row,i,creature,sizeof creature))return;
        lastMotion=id*1000+i;
    }
    mesh(creature,x,y,z,yaw,size);
}
void objectMesh(int id,float x,float y,float z,float yaw,float roll,float scale,Prop& cache){
    if(id<firstSupply){
        if(cache.get(id))mesh(cache.bytes,x,y,z,yaw,scale,roll);
        return;
    }
    // Engine and battery coordinates are authored relative to the chassis.
    // Move the pivot to the centre before letting them tumble independently.
    int item=liquid(id);
    const auto blob=art+objects[item];
    auto v=(const int16_t*)blob;
    float center[3];
    for(int i=0;i<3;i++){
        int lo=32767,hi=-32768;
        for(int j=0;j<v[0];j++){
            int p=v[2+3*j+i];lo=min(lo,p);hi=max(hi,p);
        }
        center[i]=(lo+hi)/1024.f;
    }
    if(item==Loaf)scale*=2;
    float a=center[0]*scale,b=center[1]*scale,c=center[2]*scale;
    mesh(blob,x-cosf(yaw)*a+sinf(yaw)*c,y-b,z+sinf(yaw)*a+cosf(yaw)*c,yaw,scale,roll,b,c);
}
void world(){
    bool cab=s.inside&&s.cam==0,bus=s.vehicle>=23&&s.vehicle<=25;
    float yaw=s.inside?s.angle+orbit+(s.cam==2?1.02f:0):s.look;
    if(cab)camera(s.x-.31f*cosf(s.angle),bus?2.16f:1.32f,s.z+.31f*sinf(s.angle),yaw,61,126);
    else if(s.inside){
        float r=bus?15:s.cam==1?6.6f:5.7f;
        camera(s.x-r*sinf(yaw),bus?5.8f:2.75f,s.z-r*cosf(yaw),yaw,41,128);
    }else camera(s.px,1.62f+(.1f*stepClock)-tilt*.011f,s.pz,yaw,53-tilt,123);
    landscape(s.clock,yaw,false);
    if(fabsf(siteZ-cz)<230&&fetch(building,0,siteKind)){
        mesh(building.bytes,siteX,0,siteZ,side>0?PI/2:-PI/2);
        mesh(art+postGeo,road(siteZ)+4.6f*side,0,siteZ+5,0);
        if(fabsf(siteZ-cz)<45){
            for(int i=0;i<10;i++)if(!(site->taken&(1<<i))){
                int kind=itemAt(i);float x=lootX(i),z=lootZ(i);
                shadow(x,z,.33f,.24f,0);
                objectMesh(firstSupply+kind,x,supplies[kind].height*.01f,z,1.1f,0,1,found);
            }
            if(int id=loose())objectMesh(id,looseX(),hull(id).height*.01f,siteZ+5,1.2f,0,1,found);
            if(siteID&&!site->dead)motion(s.inside||(rules&Peaceful)?16:attackDelay>1?11:19,bunnyX,.68f,bunnyZ,
                atan2f(X()-bunnyX,Z()-bunnyZ),1.6f);
        }
    }
    if(s.clock>20||s.clock<5)motion(1,cx+sa*10+ca*sinf(anim)*6,3+sinf(3*anim),cz+ca*10-sa*sinf(anim)*6,anim,1.1f);
    if(!cab&&dist2(s.x,s.z)<40000)car(s.x,s.z,s.angle,s.vehicle);
    for(auto& b:bodies)if(b.id&&dist2(b.x,b.localZ())<2500){
        float z=b.localZ(),r=radius(b.id);
        if((b.x-cx)*sa+(z-cz)*ca<-r)continue;
        shadow(b.x,z,r,r*.86f,b.yaw);
        objectMesh(b.id,b.x,b.y,z,b.yaw,b.roll,1,extra[b.id&1]);
    }
    if(!s.inside&&s.held){
        float h=cy-(89-sky)/focal;
        float scale=min(1.f,.23f/max(radius(s.held),hull(s.held).height*.01f));
        float pourAngle=bottle(s.held)&&nearCar()&&s.engine==0?-.3f:0;
        objectMesh(s.held,cx+sa+.48f*ca,h,cz+ca-.48f*sa,s.look+s.turn,pourAngle,scale,handheld);
    }
    pump();
}
