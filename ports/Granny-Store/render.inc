// Perspective-correct patch sampling, with near-plane clipping before projection.
struct Vertex{
    float x,y,z,u,v;
    Vertex mix(Vertex b,float f)const{
        return {x+(b.x-x)*f,y+(b.y-y)*f,z+(b.z-z)*f,u+(b.u-u)*f,v+(b.v-v)*f};
    }
};
struct Camera{
    V p;float cs,sn,up,tilt,focal,rc,rs;
    Vertex view(V q,float u=0,float v=0)const{
        V d=q-p;float z=d.x*sn+d.z*cs;
        float x=d.x*cs-d.z*sn,y=z*tilt-d.y*up;
        if(rs)return {x*rc-y*rs,y*rc+x*rs,z*up+d.y*tilt,u,v};
        return {x,y,z*up+d.y*tilt,u,v};
    }
} cam;
void camera(V eye,float yaw,float pitch,float f){
    cam={eye,cosf(yaw),sinf(yaw),cosf(pitch),sinf(pitch),f};
    memset(depth,0,sizeof depth);
}
struct Patch{s16 p[9];u8 w,h,door,shade;};
static_assert(sizeof(Patch)==22);
#include "palette.inc"
struct Skin{u16 colors[256];u8 tex[112*112];} fabric;
u8 seam[1730][6];
u32 skinFaces;
int skinTheme=-1;
FILE* clothing;
struct Surface{const u8* tex;int w,h;u16 color;};
int rowStart(int w,int h,int y){return (w+1)*y-w*y*(y-1)/(2*h);}
void scan(Vertex a,Vertex b,Vertex c,Surface t){
    if(a.y>b.y)std::swap(a,b);if(a.y>c.y)std::swap(a,c);if(b.y>c.y)std::swap(b,c);
    int lo=max(0,int(ceilf(a.y))),hi=min(H,int(ceilf(c.y)));
    if(lo>=hi||c.y-a.y<.01f)return;
    float inv=1/(c.y-a.y);
    for(int y=lo;y<hi;y++){
        Vertex u=y<b.y?a:b,v=y<b.y?b:c;
        if(v.y<=u.y)continue;
        Vertex l=a.mix(c,(y-a.y)*inv),r=u.mix(v,(y-u.y)/(v.y-u.y));
        if(l.x>r.x)std::swap(l,r);
        int x=max(0,int(ceilf(l.x))),end=min(W,int(ceilf(r.x)));
        if(x>=end)continue;
        float s=1/(r.x-l.x),dz=(r.z-l.z)*s,du=(r.u-l.u)*s,dv=(r.v-l.v)*s;
        float z=l.z+dz*(x-l.x),tu=l.u+du*(x-l.x),tv=l.v+dv*(x-l.x);
        for(;x<end;x++,z+=dz,tu+=du,tv+=dv){
            int iz=int(z);
            if(iz<=depth[y][x])continue;
            u16 color=t.color;
            if(t.w<0){
                // A contact shadow only darkens the surface at the projection plane.
                if(iz>depth[y][x]+max(6,iz/40))continue;
                color=(flip(screen[y][x])&0xf7de)>>1;
            }else if(t.tex){
                float invz=1/z;
                int ty=clamp(int(tv*invz),0,t.h-1),tx=clamp(int(tu*invz),0,t.w-1);
                if(t.tex==fabric.tex)color=fabric.colors[t.tex[ty*112+tx]];
                else{
                    int row=rowStart(t.w,t.h,ty);
                    color=palette[t.tex[min(row+tx,rowStart(t.w,t.h,ty+1)-1)]];
                }
            }
            depth[y][x]=min(65535,iz);screen[y][x]=flip(color);
        }
    }
}
void face(Vertex a,Vertex b,Vertex c,Surface t){
    constexpr float nearZ=.13f;
    auto flags=[](Vertex v){
        float w=v.z*120,h=v.z*68;
        return (v.z<.13f)|((v.x*cam.focal>w)<<1)|((v.x*cam.focal< -w)<<2)|
               ((v.y*cam.focal>h)<<3)|((v.y*cam.focal< -h)<<4);
    };
    if(flags(a)&flags(b)&flags(c))return;
    Vertex p[4],prev=c;int n=0;
    for(auto q:{a,b,c}){
        if((q.z>=nearZ)!=(prev.z>=nearZ))p[n++]=prev.mix(q,(nearZ-prev.z)/(q.z-prev.z));
        if(q.z>=nearZ)p[n++]=q;prev=q;
    }
    for(int i=0;i<n;i++){
        auto& v=p[i];float f=1/v.z;
        v.x=120+v.x*cam.focal*f;v.y=67+v.y*cam.focal*f;v.z=8000*f;
        v.u*=v.z;v.v*=v.z;
    }
    for(int i=2;i<n;i++)scan(p[0],p[i-1],p[i],t);
}
float turnCos[ND],turnSin[ND];
FILE *cuts,*views;
void house(int shot=-1){
    int id=shot<0?g.loc:NP+shot;
    if(page!=id){
        if(!block(shot<0?world:views,shot<0?g.loc:shot,memory,sizeof memory)){failed=true;return;}
        page=id;
    }
    fill(0,0,W,H,0x1082);
    for(int i=0;i<ND;i++)if(doorAngle[i]){
        float a=doors[i].angle*(doorAngle[i]/1.54f);
        turnCos[i]=cosf(a);turnSin[i]=sinf(a);
    }
    u32 count;memcpy(&count,memory,4);
    const u8* p=memory+4;
    if(count>3190){failed=true;return;}
    for(unsigned i=0;i<count;i++){
        if(memory+sizeof memory-p<22){failed=true;return;}
        auto& q=*reinterpret_cast<const Patch*>(p);p+=22;
        int w=q.w,h=q.h,id=q.door-1;
        if(!w||!h){failed=true;return;}
        int size=(rowStart(w,h,h)+1)&~1;
        if(memory+sizeof memory-p<size){failed=true;return;}
        auto tex=p;p+=size;
        if(q.door>=80){
            int lock=q.door-80;
            if(lock<6&&((g.done&(1u<<lock))||(lock>=4&&!g.opt.extra)))continue;
            if(lock==6&&(!g.opt.extra||(g.events&(1u<<16))))continue;
            if(lock>=7&&(g.done&64))continue;
            id=-1;
        }
        if(id>=ND){failed=true;return;}
        if(!(g.opt.quality&1)&&i>((g.opt.quality&4)?1980:1600)&&id<0)continue;
        auto v=[&](int a,float u,float v){
            V pt={q.p[a]/256.f,q.p[a+1]/256.f,q.p[a+2]/256.f};
            if(id>=0&&doorAngle[id]){
                auto d=doors[id];float x=pt.x-d.x,z=pt.z-d.z;
                pt.x=d.x+x*turnCos[id]+z*turnSin[id];pt.z=d.z+z*turnCos[id]-x*turnSin[id];
                pt=pt+d.slide*(doorAngle[id]/1.54f);
            }
            return cam.view(pt,u,v);
        };
        face(v(0,0,0),v(3,w,0),v(6,0,h),{tex,w,h,0});
    }
}
// For loose props the origin is the contact point, not the centre of the mesh.
void drawPose(FILE* file,int offset,unsigned size,V origin,float yaw,float scale,bool dressed=false,bool prop=false,float roll=0,float ground=0){
    struct Header{u32 n;V low,step;};
    Header h;
    if(size<28||size>32768){failed=true;return;}
    if(actorOff!=offset||file!=actors){
        if(!readAt(file,offset,pose,min(size,unsigned(sizeof pose)))){failed=true;return;}
        actorOff=file==actors&&size<=sizeof pose?offset:-1;
    }
    memcpy(&h,pose,28);
    if(h.n*11+28!=size||h.n>2976){failed=true;return;}
    u32 start=28,end=min(size,unsigned(sizeof pose));
    float cs=cosf(yaw)*scale,sn=sinf(yaw)*scale;
    int axis=1;float cr=1,sr=0;
    if(prop){
        if(h.step.x<min(h.step.y,h.step.z))axis=0;
        else if(h.step.z<h.step.y)axis=2;
        cr=cosf(roll);sr=sinf(roll);
        float low=axis==0?h.low.x:axis==2?h.low.z:h.low.y;
        origin.y+=scale*(-low*cr+fabsf(sr)*.5f);
    }
    for(u32 j=0;j<h.n;j++,start+=11){
        if(start+11>end){
            unsigned used=28+j*11;end=min(size-used,unsigned(sizeof pose));start=0;
            if(!readAt(file,offset+used,pose,end)){failed=true;return;}
        }
        auto bytes=pose+start;
        auto pointAt=[&](int i){
            float x=h.low.x+h.step.x*bytes[i],y=h.low.y+h.step.y*bytes[i+1],z=h.low.z+h.step.z*bytes[i+2];
            if(prop){
                if(axis==0){float a=x;x=-y;y=a;}
                if(axis==2){float a=z;z=-y;y=a;}
                float a=y;y=y*cr-z*sr;z=z*cr+a*sr;
            }
            return origin+V{x*cs+z*sn,y*scale,z*cs-x*sn};
        };
        auto p=pointAt(0),q=pointAt(3),r=pointAt(6);
        if(prop&&(origin-cam.p).dot(origin-cam.p)<64.f){
            auto shadow=[&](V v){
                float d=v.y-ground;
                return cam.view({v.x+.29f*d,ground+.006f,v.z-.22f*d});
            };
            face(shadow(p),shadow(q),shadow(r),{nullptr,-1,0,0});
        }
        auto a=cam.view(p),b=cam.view(q),c=cam.view(r);
        if(dressed&&j<skinFaces){
            auto uv=seam[j];
            a.u=uv[0];a.v=uv[1];b.u=uv[2];b.v=uv[3];c.u=uv[4];c.v=uv[5];
            face(a,b,c,{fabric.tex,112,112,0});
        }else face(a,b,c,{nullptr,0,0,u16(bytes[9]|(bytes[10]<<8))});
    }
}
void actor(int id,int frame,V at,float yaw,float scale=1){
    auto f=frames[id];int offset=f.off+(frame%f.n)*f.size;
    if(id<24&&skinTheme!=id/6){
        if(!readAt(clothing,4+skinFaces*6+(id/6)*sizeof fabric,&fabric,sizeof fabric)){failed=true;return;}
        skinTheme=id/6;
    }
    drawPose(actors,offset,f.size,at,yaw,scale,id<24);
}
void lighting(){
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        unsigned z=depth[y][x];
        u16 c=flip(screen[y][x]);
        int dist=(x-120)*(x-120)+(y-67)*(y-67);
        int factor=clamp(35-dist/1300-max(0,12-int(z/50))-(g.opt.dark?10:0),6,32);
        int r=(c>>11)*factor>>5,b=(c&31)*factor>>5,green=((c>>5)&63)*factor>>5;
        if(g.opt.theme==3){green=green*3/5;b=b*2/3;}
        else if(g.opt.theme==1){r=r*2/3;b=min(31,b+2);}
        screen[y][x]=flip((r<<11)|(green<<5)|b);
    }
}
