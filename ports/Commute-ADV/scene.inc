// Steep perspective camera: rays still point down across the whole screen.
// Height divided by camera depth is linear in screen space, monotonic
// along a ray and gives fine resolution near the road with only 8 bits.
struct Vec {
    float x,y,z;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float f)const{return {x*f,y*f,z*f};}
    float dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
};
struct Vertex {float x,y,h;};
struct Camera {
    Vec eye,forward,right,down;
    float focal,cy,depthScale;
    Vertex project(float x,float y,float z)const{
        Vec v=Vec{x,y,z}-eye;
        float s=focal/max(1.f,forward.dot(v));
        return {120+right.dot(v)*s,cy+down.dot(v)*s,y*s*depthScale};
    }
    void set(Vec focus,Vec delta,float focalLength,float centerY){
        eye=focus+delta;focal=focalLength;cy=centerY;
        float distance=sqrtf(delta.dot(delta));
        forward=delta*(-1.f/distance);
        depthScale=distance/focal;
        // Shortest rotation from the negative Z axis, as in Level::updateCamera.
        auto d=forward;float t=1/(1-d.z);
        right={1-d.x*d.x*t,-d.x*d.y*t,d.x};
        down={d.x*d.y*t,-1+d.y*d.y*t,-d.y};
    }
} view;
inline int heightCode(float h){
    return clamp(int(h<=6?12+18*h:120+(h-6)*2.3f),1,255);
}
void polygon(Vertex a,Vertex b,Vertex c,u16 color){
    if(a.y>b.y)swap(a,b);
    if(b.y>c.y)swap(b,c);
    if(a.y>b.y)swap(a,b);
    int start=max(0,int(a.y+.5f)),end=min(135,int(c.y+.5f));
    if(start>=end)return;
    float area=(b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y);
    if(abs(area)<.05f)return;
    float dh=((b.h-a.h)*(c.y-a.y)-(c.h-a.h)*(b.y-a.y))/area;
    float dx=(c.x-a.x)/(c.y-a.y),dy=(c.h-a.h)/(c.y-a.y);
    for(int half=0;half<2;half++){
        Vertex l=half?b:a,r=half?c:b;
        int stop=half?end:min(end,int(b.y+.5f));
        if(stop<=start)continue;
        float slope=(r.x-l.x)/(r.y-l.y);
        for(;start<stop;start++){
            float t=start+.5f-a.y,edge=a.x+t*dx,other=l.x+(start+.5f-l.y)*slope;
            int x=max(0,int(min(edge,other)+.5f)),last=min(240,int(max(edge,other)+.5f));
            float h=a.h+dy*t+dh*(x+.5f-edge);
            for(;x<last;x++,h+=dh){
                int code=heightCode(h);
                if(code>=depth[start][x]){depth[start][x]=code;screen[start][x]=color;}
            }
        }
    }
}
void groundPlane(){
    auto& scene=bg.scene;
    memset(depth,0,sizeof depth);
    Vec inc=view.right*16;
    for(int y=0;y<135;y++){
        Vec ray=view.forward*view.focal+view.down*(y+.5f-view.cy)-view.right*119.5f;
        auto intersect=[&](){return view.eye-ray*(view.eye.y/ray.y);};
        auto p=intersect();
        for(int x=0;x<240;x+=16){
            ray=ray+inc;Vec q=intersect();
            int u=int((p.x+48)*6553.6f),v=int((p.z+60)*6553.6f);
            int du=int((q.x-p.x)*409.6f),dv=int((q.z-p.z)*409.6f);
            for(int j=x;j<x+16;j++,u+=du,v+=dv){
                int tx=u>>12,ty=v>>12;
                if(unsigned(tx)<448&&unsigned(ty)<192)
                    screen[y][j]=lcd(scene.palette[scene.floor[ty][tx]]);
                else{
                    int dx=tx-clamp(tx,0,447),dz=ty-clamp(ty,0,191);
                    int fade=min(32,2*(abs(dx)+abs(dz)));
                    screen[y][j]=lcd(mixColor(scene.palette[scene.floor[ty-dz][tx-dx]],0x2104,fade));
                }
            }
            p=q;
        }
    }
}
struct Packet {u8 vertices,faces;int16_t x0,x1,z0,z1;u16 high;};
static_assert(sizeof(Packet)==12);
bool packetVisible(Packet box){
    float dx=(box.x1-box.x0)*.5f,dy=box.high*.5f,dz=(box.z1-box.z0)*.5f;
    Vec v=Vec{box.x0+dx,dy,box.z0+dz}-view.eye;
    auto outside=[&](Vec n){return n.dot(v)>abs(n.x)*dx+abs(n.y)*(dy+5)+abs(n.z)*dz;};
    Vec w=view.forward*(120/view.focal);
    return !outside(view.right-w)&&!outside(view.right*(-1)-w)&&
           !outside(view.down-view.forward*((135-view.cy)/view.focal))&&
           !outside(view.down*(-1)-view.forward*(view.cy/view.focal));
}
void mesh(int id,Pose p,float altitude,float magnification){
    static Vertex points[160];
    auto& scene=bg.scene;
    auto ptr=scene.geometry+scene.offset[id],end=scene.geometry+scene.offset[id+1];
    float s=sinf(p.a)*magnification/21,c=cosf(p.a)*magnification/21;
#ifdef __XTENSA__
    int packets=0;
#endif
    while(end-ptr>=12){
        Packet b;memcpy(&b,ptr,12);ptr+=12;
        if(!b.vertices||b.vertices>160)return;
        int bytes=b.vertices*(id?3:4)+4*b.faces;
        if(end-ptr<bytes)return;
        if(!id&&!packetVisible(b)){ptr+=bytes;continue;}
#ifdef __XTENSA__
        // Service the one-shot I2S DMA during dense scenes as well as at vblank.
        if(!(++packets&15))mix();
#endif
        for(int i=0;i<b.vertices;i++){
            if(id){
                float x=int8_t(ptr[0]),y=int8_t(ptr[1]),z=int8_t(ptr[2]);ptr+=3;
                points[i]=view.project(p.x-x*c+z*s,altitude+y*magnification/21,p.z-x*s-z*c);
            }else{
                u32 v;memcpy(&v,ptr,4);ptr+=4;
                points[i]=view.project((v&4095)*(1.f/12)-64,((v>>12)&511)*.1f-5,(v>>21)*(1.f/12)-80);
            }
        }
        for(int i=0;i<b.faces;i++,ptr+=4){
            if(max({ptr[0],ptr[1],ptr[2]})>=b.vertices)continue;
            Vertex a=points[ptr[0]],b1=points[ptr[1]],c1=points[ptr[2]];
            if(max({a.x,b1.x,c1.x})<0||min({a.x,b1.x,c1.x})>240)continue;
            polygon(a,b1,c1,lcd(scene.colors[ptr[3]]));
        }
    }
}
int px(float x,float z){return int(view.project(x,0,z).x);}
int pz(float x,float z){return int(view.project(x,0,z).y);}
void scenery(bool overview,bool brief){
    if(brief){
        auto& c=cars[driver];float h=102-story(c.story,false);
        float x=(player.x+c.gx)*.5f,z=(player.z+c.gz)*.5f;
        float f=min({330.f,27000.f/max(1.f,abs(player.x-c.gx)),(h-16)*130/max(1.f,abs(player.z-c.gz))});
        view.set({x,0,z},{0,130,0},f,18+h*.5f);
    }else if(overview){
        view.set({92,0,0},{-12,210,50},166,67.5f);
    }else{
        // The APK uses horizontal FOV (40 degrees in play): 120/tan(20°).
        // Keep the road axes stable through turns; C lowers and zooms the camera.
        float margin=wide?32.f:44.f;
        Vec focus={clamp(player.x,-48+margin,232-margin),0,clamp(player.z,wide?-40.f:-33.f,wide?40.f:36.f)};
        view.set(focus,wide?Vec{-21,103,72}:Vec{-12,130,50},wide?432.f:329.7f,67.5f);
    }
    groundPlane();
    mesh(0,{},0,1);
}
void lens(){
    // Approximate the original shader's vertical focus mask in place.
    for(int k=0;k<2;k++)for(int j=0;j<21;j++){
        int y=k?134-j:j;
        int weight=14-j*2/3;
        u16 prev=lcd(screen[y][0]);
        for(int x=1;x<239;x++){
            u16 current=lcd(screen[y][x]);
            u16 side=mixColor(prev,lcd(screen[y][x+1]),16);
            u16 blurred=mixColor(side,lcd(screen[y+(k?-1:1)][x]),12);
            screen[y][x]=lcd(mixColor(current,blurred,weight));prev=current;
        }
    }
}
float altitude(Pose p,int id){
    if(cars[id].flags&1)return .12f;
    int x=clamp(int(p.x+48),0,279),z=clamp(int(p.z+60),0,119);
    return (road[z][x]>>3)*.4f+.16f;
}
void vehicle(Pose p,int id,bool main){
    float h=altitude(p,id);auto q=view.project(p.x,h,p.z);
    int x=int(q.x),y=int(q.y);
    if(x<-25||x>265||y<-25||y>160)return;
    bool brief=mode==Brief;
    float magnification=brief?clamp(315/view.focal,1.f,4.f):main?(wide?1.14f:1.26f):1.14f;
    int radius=int(cars[id].length*.5f*magnification*view.focal/140)+4;
    if(main&&brief)circle(x,y,7,teal);
    float sn=sinf(p.a),cs=cosf(p.a);
    auto ahead=view.project(p.x+5*sn,h,p.z-5*cs);
    float sx=ahead.x-q.x,sy=ahead.y-q.y;
    float inv=1.f/sqrtf(sx*sx+sy*sy);sx*=inv;sy*=inv;
    float length=max(2.f,(radius-4)*.96f);
    float width=max(1.5f,length*cars[id].width/cars[id].length);
    int shadow=heightCode(q.h);
    for(int j=-radius;j<=radius;j++)for(int i=-radius;i<=radius;i++){
        int u=x+i-1,v=y+j+1;
        if(abs(i*sx+j*sy)>length||abs(i*sy-j*sx)>width||unsigned(u)>=240||unsigned(v)>=135)continue;
        if(depth[v][u]<=shadow)screen[v][u]=lcd(mixColor(lcd(screen[v][u]),0,13));
    }
    mesh(id+1,p,h,magnification);
    if(main&&!brief){
        float a=atan2f(sx,-sy);
        int ax=x+int((radius+4)*sx),ay=y+int((radius+4)*sy);
        arrow(ax,ay+1,a,0x2104);arrow(ax,ay,a,shield?teal:white);
        if(depth[clamp(y,0,134)][clamp(x,0,239)]>heightCode(q.h+5))circle(x,y,6,teal);
        if(damage&&mode==Drive)for(int j=0;j<4;j++){
            int d=(step/2+j*4)%16;
            circle(x-int(sinf(a)*d)+(d%3)-1,y+int(cosf(a)*d)-d/2,d/6,0x528a,true);
        }
    }
}
