// Convex quads, near-plane clipping, perspective-correct spans and a byte
// depth buffer. All colours in the framebuffer are already in LCD byte order.
constexpr float lens=113.f;
union RenderScratch {u8 depth[H][W];MenuArt menu;} scratch;
auto& depth=scratch.depth;
bool menuLoaded;
u16 shades[4][5][256];
u16 localShades[8][256];
Point lights[24];int lightCount;
void refreshLights(){
    static int lastX,lastY,lastZ;
    if(!lightDirty && lastX==originX && lastY==originY && lastZ==originZ)return;
    lightDirty=false;lastX=originX;lastY=originY;lastZ=originZ;lightCount=0;
    for(int i=int(p.edits)-1;i>=0 && lightCount<24;i--){
        u32 k=edits[i];if(!emits(k>>24))continue;
        int x=k&255,y=(k>>16)&255,z=(k>>8)&255;
        if(resident(x,y,z))lights[lightCount++]={x,y,z};
    }
}
inline u16 rgb(int r,int g,int b){return (r>>3)<<11|(g>>2)<<5|(b>>3);}
inline u16 blend(u16 a,u16 b,int t){
    unsigned x=(a|(unsigned(a)<<16))&0x07e0f81f;
    unsigned y=(b|(unsigned(b)<<16))&0x07e0f81f;
    unsigned c=(x+(((y-x)*t)>>5))&0x07e0f81f;
    return c|(c>>16);
}
void rect(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(y+h,H);j++)for(int i=max(x,0);i<min(x+w,W);i++)screen[j][i]=lcd(c);
}
inline void dot(int x,int y,u16 c){if(unsigned(x)<W && unsigned(y)<H)screen[y][x]=lcd(c);}
Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec operator*(Vec a,float k){return {a.x*k,a.y*k,a.z*k};}
float product(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec view(Vec v){v=v-eye;return {product(v,right),product(v,up),product(v,front)};}
Vec vx,vy,vz;
int sunLevel;
void sky(){
    sunLevel=int(daylight*32);
    int dusk=max(0,32-abs(sunLevel-16)*2);
    u16 horizon=blend(blend(0x10e5,0xd71f,sunLevel),0xfba9,dusk*3/4);
    u16 zenith=blend(0x0003,0x645f,sunLevel);
    if(under)horizon=zenith=0x1150;
    static int last=-1;
    int key=sunLevel+64*int(under);
    if(last!=key){
        last=key;
        const int brightness[]={32,26,21,14};
        for(int s=0;s<4;s++)for(int i=0;i<256;i++){
            u16 color=blend(black,art.palette[i],brightness[s]*(10+sunLevel*22/32)/32);
            for(int f=0;f<5;f++)shades[s][f][i]=lcd(blend(color,horizon,under?18+f*3:f*7));
        }
        for(int s=0;s<8;s++)for(int i=0;i<256;i++){
            u16 color=blend(0,art.palette[i],4+4*s);
            localShades[s][i]=lcd(blend(color,0xfcc0,s/2));
        }
    }
    for(int y=0;y<H;y++){
        float rise=front.y+up.y*(67-y)/lens;
        u16 c=lcd(blend(horizon,zenith,clamp(int(rise*42),0,32)));
        for(auto& px:screen[y])px=c;
        if(!quality || under || rise<.055f || sunLevel<7)continue;
        Vec d=front+up*((67-y)/lens)-right*(120/lens);
        float k=5/rise;
        int x0=int((eye.x*.12f+d.x*k+clockTime*.055f)*1024),z0=int((eye.z*.12f+d.z*k)*1024);
        int dx=int(right.x*k*1024/lens),dz=int(right.z*k*1024/lens);
        u16 cloud=lcd(blend(horizon,white,sunLevel*3/4));
        for(int x=0;x<W;x+=2,x0+=dx*2,z0+=dz*2)
            if((hash2(x0>>10,z0>>10,88)&15)<3)screen[y][x]=screen[y][x+1]=cloud;
    }
    if(under)return;
    if(sunLevel<15)for(int i=0;i<450;i++){
        auto k=scramble(i);Vec v={int(k&1023)-511.f,float(k>>20),int((k>>10)&1023)-511.f};
        v.y*=.15f;float d=product(v,front);if(d<=1)continue;
        dot(120+product(v,right)*lens/d,67-product(v,up)*lens/d,grey);
    }
    float time=p.time*2*pi;
    Vec sun={cosf(time),sinf(time),0};
    bool moon=sun.y<0;if(moon)sun=sun*-1;
    float d=product(sun,front);
    if(d>.4f)rect(111+product(sun,right)*lens/d,58-product(sun,up)*lens/d,18,18,moon?0xbdf7:0xfffa);
}
struct Vertex {Vec pos;float u,v;};
struct Edge {float x,w,u,v;};
Edge lo[H],hi[H];
Edge segment(Edge a,Edge b,float k){
    return {lerp(a.x,b.x,k),lerp(a.w,b.w,k),lerp(a.u,b.u,k),lerp(a.v,b.v,k)};
}
struct Surface {
    const u8* pixels;
    const u16* pal;
    int stride;
    const u8* crack=nullptr;
    bool selected=false;
    bool redHit=false;
};
inline int depthCode(int z){return z<10240?z>>7:80+((z-10240)*8/2560);}
void span(int y,Edge a,Edge b,const Surface& s){
    if(b.x<a.x)std::swap(a,b);
    int x=max(0,int(a.x+.5f)),end=min(W,int(b.x+.5f));
    if(x>=end)return;
    float scale=1/(b.x-a.x),du=(b.u-a.u)*scale,dv=(b.v-a.v)*scale,dw=(b.w-a.w)*scale;
    float start=x+.5f-a.x,u=a.u+start*du,v=a.v+start*dv,w=a.w+start*dw;
    float z=1/w;
    int U=int(u*z*4096),V=int(v*z*4096);
    while(x<end){
        int n=min(end-x,8);
        // The last sample is inside the polygon, even on a near-clipped face.
        int step=n-(x+n==end);
        float endZ=step?1/(w+dw*step):z;
        int u1=int((u+du*step)*endZ*4096),v1=int((v+dv*step)*endZ*4096);
        int iu=step?(u1-U)/step:0,iv=step?(v1-V)/step:0;
        int iz=step?int((endZ-z)*2560)/step:0,depth0=int(z*2560);
        for(int i=0;i<n;i++,x++,U+=iu,V+=iv,depth0+=iz){
            int D=depthCode(depth0);
            if(D>=depth[y][x])continue;
            int tx=U>>12,ty=V>>12;
            if(s.stride==16){tx=clamp(tx,0,15);ty=clamp(ty,0,15);}
            else {tx=clamp(tx,0,63);ty=clamp(ty,0,31);}
            int off=ty*s.stride+tx;
            int k=s.pixels[off];if(!k)continue;
            u16 color=s.pal[k];
            if(s.selected && (min(U,V)<95*8 || max(U,V)>65536-95*8))color=0;
            if(s.crack && s.crack[off])color=lcd(blend(lcd(color),0,23));
            if(s.redHit)color=lcd(blend(lcd(color),red,15));
            depth[y][x]=D;screen[y][x]=color;
        }
        z=endZ;U=u1;V=v1;u+=du*n;v+=dv*n;w+=dw*n;
    }
}
void quad(Vec a,Vec du,Vec dv,const Surface& s,float u=0,float v=0,float w=16,float h=16){
    constexpr float near=.065f;
    Vertex in[]={{a,u,v},{a+du,u+w,v},{a+du+dv,u+w,v+h},{a+dv,u,v+h}};
    Edge edge[6];int n=0;
    auto add=[&](Vertex pt){
        float iz=1/pt.pos.z;
        edge[n++]={120+pt.pos.x*(lens*iz),iz,pt.u*iz,pt.v*iz};
        // The screen Y is kept separately from perspective attributes.
    };
    float ys[6];
    for(int i=0;i<4;i++){
        auto A=in[i],B=in[(i+1)&3];
        if(A.pos.z>=near){ys[n]=67.5f-A.pos.y*lens/A.pos.z;add(A);}
        if((A.pos.z>=near)!=(B.pos.z>=near)){
            float t=(near-A.pos.z)/(B.pos.z-A.pos.z);
            Vec p0=A.pos+(B.pos-A.pos)*t;p0.z=near;
            ys[n]=67.5f-p0.y*lens/near;add({p0,lerp(A.u,B.u,t),lerp(A.v,B.v,t)});
        }
    }
    if(n<3)return;
    int top=H,bottom=0;
    for(int i=0;i<n;i++){
        int j=(i+1)%n;bool down=ys[j]>ys[i];
        int l=down?i:j,r=down?j:i;
        int y=max(0,int(ys[l]+.5f)),end=min(H,int(ys[r]+.5f));
        if(y>=end)continue;
        top=min(top,y);bottom=max(bottom,end);
        float dy=1/(ys[r]-ys[l]);
        auto out=down?lo:hi;
        for(;y<end;y++)out[y]=segment(edge[l],edge[r],(y+.5f-ys[l])*dy);
    }
    for(int y=top;y<bottom;y++)if(quality || !(y&1))span(y,lo[y],hi[y],s);
}
bool openFace(int x,int y,int z,int id){
    if(y>=128)return true;
    if(!inside(x,y,z) || !resident(x,y,z))return false;
    int a=address(x,y,z),k=raw(a);
    if(k==15)k=material(a,x,y,z);
    return !k || plant(k) || ((liquid(k)||k==Glass)&&k!=id);
}
void landscape(){
    menuLoaded=false;
    vx={right.x,up.x,front.x};vy={0,up.y,front.y};vz={right.z,up.z,front.z};
    memset(depth,255,sizeof depth);
    sky();refreshLights();int range=quality==0?min(12,distance):distance;
    if(under)range=min(range,10);
    for(int z=max(0,int(eye.z)-range);z<=min(255,int(eye.z)+range);z++){
        sound_pump();
        for(int x=max(0,int(eye.x)-range);x<=min(255,int(eye.x)+range);x++){
            float dx=x+.5f-eye.x,dz=z+.5f-eye.z,d2=dx*dx+dz*dz;
            if(d2>range*range)continue;
            if(!resident(x,int(eye.y),z))continue;
            int ymin=max(chunkAt(x,z).y,int(eye.y)-range);
            int c=column(x,z),ymax=min(int(eye.y)+range,int(skyHeight[c]));
            if(ymax<ymin)continue;
            Vec corner=view({float(x),float(ymax),float(z)});
            float side=fabsf(corner.x+(.5f*(vx.x+vz.x)));
            float farZ=corner.z+max(0.f,(ymin-ymax)*vy.z);
            if(farZ< -1.8f || side>farZ*1.07f+3)continue;
            int fog=clamp(int((d2/(range*range)-.27f)*6),0,4);
            for(int y=ymax;y>=ymin;y--,corner=corner-vy){
                if(corner.z< -1.8f || side>corner.z*1.07f+3 || fabsf(corner.y)>corner.z*.61f+2.6f)continue;
                int a=c*64+(y&63),b=raw(a);if(!b)continue;
                if(b==15)b=material(a,x,y,z);
                bool selected=target.b && lookingMob<0 && x==target.x && y==target.y && z==target.z;
                int glow=-1;
                auto face=[&](int side,int light){
                    if(y<ymax-1 && !plant(b) && !emits(b))light=min(3,light+1);
                    Surface s{art.tex[art.faces[b][side]],shades[light][fog],16};
                    if(glow<0){
                        glow=emits(b)?9:0;
                        for(int i=0;i<lightCount;i++){
                            auto l=lights[i];
                            int d=abs(l.x-x)+abs(l.y-y)+abs(l.z-z);
                            glow=max(glow,9-d);
                        }
                    }
                    bool cave=y<skyHeight[c]-5 && y<waterline;
                    if(!under && (cave || glow>2+sunLevel/6))
                        s.pal=localShades[clamp(glow-light/2,1,7)];
                    else if(quality==2 && !light && !plant(b) && !emits(b) &&
                            skyHeight[column(x-1,z)]>y+1)s.pal=shades[1][fog];
                    s.selected=selected;
                    if(selected && progressDig>0)s.crack=art.tex[cracks+min(9,int(progressDig*10))];
                    return s;
                };
                Vec top=corner+vy;
                if(plant(b)){
                    auto s=face(1,0);s.selected=false;
                    quad(top,vx+vz,vy*-1,s);quad(top+vx,vz-vx,vy*-1,s);continue;
                }
                if(eye.y>y+1 && openFace(x,y+1,z,b))quad(top+vz,vx,vz*-1,face(0,0));
                if(eye.y<y && openFace(x,y-1,z,b))quad(corner,vx,vz,face(2,3));
                if(eye.x<x && openFace(x-1,y,z,b))quad(top+vz,vz*-1,vy*-1,face(1,2));
                if(eye.x>x+1 && openFace(x+1,y,z,b))quad(top+vx,vz,vy*-1,face(1,2));
                if(eye.z<z && openFace(x,y,z-1,b))quad(top,vx,vy*-1,face(1,1));
                if(eye.z>z+1 && openFace(x,y,z+1,b))quad(top+vz+vx,vx*-1,vy*-1,face(1,1));
            }
        }
    }
}
void animal(const Mob& m){
    Vec pos={m.x,m.y,m.z};Vec a=view(pos);
    if(a.z< -1 || a.z>distance || fabsf(a.x)>a.z*1.07f+2)return;
    float sy=sinf(m.yaw),cy=cosf(m.yaw);
    Vec X=(vx*cy-vz*sy)*(1.f/16),Z=(vz*cy+vx*sy)*(1.f/16),Y=vy*(1.f/16);
    float ex=((eye.x-m.x)*cy-(eye.z-m.z)*sy)*16,ez=((eye.z-m.z)*cy+(eye.x-m.x)*sy)*16;
    int kind=m.kind,fog=clamp(int((a.z/distance-.5f)*8),0,4);
    float ey=(eye.y-m.y)*16;
    // Skin coordinates describe an upright box, including on four-legged
    // animals. Rotate the whole torso onto its side, not just its dimensions.
    auto box=[&](float x,float y,float z,int w,int h,int d,int u,int v,
                 float sn=0,float cs=1,float inflate=0.f){
        float bw=w+2*inflate,bh=h+2*inflate,bd=d+2*inflate;
        Vec A=X*bw,B=(Y*cs+Z*sn)*bh,C=(Z*cs-Y*sn)*bd;
        Vec top=a+X*x+Y*y+Z*z+(B-A-C)*.5f;
        float side=(ez-z)*cs-(ey-y)*sn,cap=(ey-y)*cs+(ez-z)*sn;
        Surface s{art.skin[kind],shades[sn>.9f?3:1][fog],64,nullptr,false,m.hit>0};
        if(side>bd*.5f)quad(top+C,A,B*-1,s,u+d+w,v+d,-w,h);
        if(sn>.9f)s.pal=shades[0][fog];
        if(side< -bd*.5f)quad(top,A,B*-1,s,u+d*2+w,v+d,w,h);
        s.pal=shades[2][fog];
        if(ex<x-bw*.5f)quad(top,C,B*-1,s,u,v+d,d,h);
        if(ex>x+bw*.5f)quad(top+A+C,C*-1,B*-1,s,u+d+w,v+d,d,h);
        s.pal=shades[sn>.9f?1:0][fog];
        if(cap>bh*.5f)quad(top,A,C,s,u+d,v,w,d);
        if(cap< -bh*.5f)quad(top-B,A,C,s,u+d+w,v,w,d);
    };
    float step=sinf(m.walk)*.32f,cosStep=sqrtf(1-step*step);
    auto leg=[&](int side,int end,int height,int spread,int length){
        float angle=step*side*end;
        int size=kind==3?1:4;
        box(side*spread,height-height*.5f*cosStep,end*length-height*.5f*angle,
            size,height,size,kind==3?40:0,kind==3?0:16,angle,cosStep);
    };
    if(kind==4){
        box(0,28,0,8,8,8,0,0);box(0,18,0,8,12,4,16,16);
        for(int k:{-1,1}){leg(k,1,12,2,0);box(k*6,22,4,4,12,4,40,16,-1,0);}
    }else if(kind==3){
        box(0,8,0,6,8,6,0,9,1,0);
        box(0,12,4,4,6,3,0,0);box(0,12,6.5f,4,2,2,14,0);box(0,10,6,2,2,2,14,4);
        for(int i:{-1,1}){
            leg(i,1,5,2,0);box(i*2,.5f,1-5*step*i,3,1,3,40,8);
            box(3.5f*i,8,0,1,4,6,24,13);
        }
    }else if(kind==0){
        box(0,10,0,10,16,8,28,8,1,0);
        box(0,12,10,8,8,8,0,0);box(0,10.5f,15,4,3,2,16,16);
        for(int i:{-1,1})for(int j:{-1,1})leg(i,j,6,3,5);
    }else if(kind==1){
        box(0,16,0,12,18,10,18,4,1,0);
        box(0,11,-5,4,6,1,52,0,1,0);
        box(0,20,10,8,8,6,0,0);
        for(int i:{-1,1}){
            box(4.5f*i,23.5f,10,1,3,1,22,0);
            for(int j:{-1,1})leg(i,j,12,4,6);
        }
    }else{
        box(0,15,0,8,16,6,28,8,1,0,1.65f);
        box(0,18,10,6,6,8,0,0,0,1,.45f);
        for(int i:{-1,1})for(int j:{-1,1})leg(i,j,12,3,5);
    }
}
// The hand has its own projection: the model is offset from the world
// vanishing point so its far face doesn't stretch at wide fields of view.
void heldModel(){
    float t=swing>0?sinf(swing*pi/.32f):0;
    float x0=.71f-.42f*t+.013f*cosf(walk*.5f),y0=-.39f+.18f*t+.019f*sinf(walk);
    auto shift=[&](Vec v){return Vec{v.x+x0*v.z,v.y+y0*v.z,v.z};};
    int id=held();
    if(id && id<Stick && !plant(id)){
        float yaw=.72f+.4f*t,tilt=.48f+.19f*t;
        float s=sinf(yaw),c=cosf(yaw),a=sinf(tilt),b=cosf(tilt);
        float size=.45f;
        Vec left=shift({-c,s*a,s*b})*size,right=shift({s,c*a,c*b})*size;
        Vec down=shift({0,-b,a})*size;
        Vec near=shift({0,.035f,.88f+t*.16f});
        auto face=[&](int side,int light){return Surface{art.tex[art.faces[id][side]],shades[light][0],16};};
        quad(near+left,right,left*-1,face(0,0));
        quad(near+left,left*-1,down,face(1,1));
        quad(near,right,down,face(1,2));
    }else if(!id){
        // 4 x 4 fist, 12 texels to the sleeve. The inner side faces the player.
        Vec wrist=shift({-.025f,.14f,1.08f+t*.28f});
        Vec l=shift({-.20f,-.11f,-.055f}),r=shift({.20f,-.10f,-.105f});
        Vec arm=shift({.18f+.3f*t,-.48f,-.40f});
        Surface skin{art.skin[5],shades[0][0],64};
        quad(wrist,l,r,skin,48,16,4,4);
        skin.pal=shades[1][0];quad(wrist+l,r,arm,skin,44,32,4,-12);
        skin.pal=shades[2][0];quad(wrist+r,l,arm,skin,48,32,4,-12);
    }else{
        // Extrude the exposed edges of the alpha mask by one texel. This
        // preserves notches in the blade and the gaps around a pick's handle.
        Vec origin=shift({-.365f+.03f*t,.47f,1.19f});
        Vec u=shift({.038f,.006f+.02f*t,-.017f});
        Vec v=shift({.009f+.012f*t,-.046f,-.002f});
        Vec thickness=shift({-.028f,.012f,.04f});
        auto tex=art.icons[id];
        Surface s{tex,shades[0][0],16};
        quad(origin,u*16,v*16,s);
        for(int y=0;y<16;y++)for(int x=0;x<16;x++){
            int i=y*16+x;if(!tex[i])continue;
            Vec a=origin+u*x+v*y;
            if(!x || !tex[i-1]){
                s.pal=shades[2][0];quad(a,thickness,v,s,x,y,1,1);
            }
            if(!y || !tex[i-16]){
                s.pal=shades[1][0];quad(a,u,thickness,s,x,y,1,1);
            }
        }
    }
}
void render(){
    landscape();
    for(auto& m:mobs)if(m.hp)animal(m);
    for(auto& f:debris)if(f.life>0){
        auto v=view(f.pos);if(v.z<.15f)continue;
        int x=120+v.x*lens/v.z,y=67-v.y*lens/v.z;
        if(unsigned(x)<W && unsigned(y)<H && depth[y][x]>=depthCode(int(v.z*2560))-1)
            rect(x,y,clamp(int(7/v.z),1,6),clamp(int(7/v.z),1,6),f.color);
    }
    memset(depth,255,sizeof depth);heldModel();
    if(!quality)for(int y=1;y<H;y+=2)memcpy(screen[y],screen[y-1],sizeof screen[y]);
}
