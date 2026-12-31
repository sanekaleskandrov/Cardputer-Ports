// Offline CPU renderer for the PC camera and skeletal tracks.
#include <cmath>
#include <algorithm>
#include <cstdint>
using namespace std;
constexpr int W=200,H=88;
struct V {float x,y,z,u,v;};
struct T {int i,j,k,tex;};
static float depth[H][W];
static unsigned short *pixels;
static float camera[12],lens;
static float nearPlane=.055f;
extern "C" __declspec(dllexport) void setNear(float distance){nearPlane=distance;}
static V projected[100000];
static uint32_t *tiles;
extern "C" __declspec(dllexport) void begin(unsigned short *dst,float *view,float scale,uint32_t* images){
    tiles=images;pixels=dst;lens=scale;
    copy(view,view+12,camera);fill_n(&depth[0][0],W*H,0.f);
}
static V project(V a){
    float r=1.f/a.z;
    return {W*.5f+a.x*lens*r,H*.5f+a.y*lens*r,r,a.u*r,a.v*r};
}
static void draw(V a,V b,V c,int tex,float light){
    float dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y;
    float det=dx*ey-dy*ex;
    if(abs(det)<.01f)return;
    int lo=max(0,int(ceil(min({a.y,b.y,c.y})))),hi=min(H-1,int(floor(max({a.y,b.y,c.y}))));
    int left=max(0,int(ceil(min({a.x,b.x,c.x})))),right=min(W-1,int(floor(max({a.x,b.x,c.x}))));
    if(hi<lo||right<left)return;
    float r=1/det;dx*=r;dy*=r;ex*=r;ey*=r;
    for(int y=lo;y<=hi;y++){
        float s=(left-a.x)*ey-(y-a.y)*ex,t=(y-a.y)*dx-(left-a.x)*dy;
        for(int x=left;x<=right;x++,s+=ey,t-=dy){
            float w=1-s-t;if(w<-.00001f||s<-.00001f||t<-.00001f)continue;
            float z=w*a.z+s*b.z+t*c.z;if(z<depth[y][x])continue;
            float k=128.f/z;
            int u=int((w*a.u+s*b.u+t*c.u)*k+32768)&127;
            int v=int((w*a.v+s*b.v+t*c.v)*k+32768)&127;
            uint32_t col=tiles[tex*16384+v*128+u];
            if((col>>24)<90)continue;
            depth[y][x]=z;
            int red=min(255,int((col&255)*light)),green=min(255,int((col>>8&255)*light)),blue=min(255,int((col>>16&255)*light));
            pixels[y*W+x]=((red>>3)<<11)|((green>>2)<<5)|(blue>>3);
        }
    }
}
extern "C" __declspec(dllexport) void mesh(const float* verts,int nv,const T* faces,int nf,float gain){
    if(nv>100000)return;
    for(int i=0;i<nv;i++,verts+=5){
        float x=verts[0]-camera[9],y=verts[1]-camera[10],z=verts[2]-camera[11];
        auto dot=[&](int k){return x*camera[k]+y*camera[k+1]+z*camera[k+2];};
        projected[i]={dot(0),dot(3),dot(6),verts[3],verts[4]};
    }
    for(int i=0;i<nf;i++){
        auto f=faces[i];auto a=projected[f.i],b=projected[f.j],c=projected[f.k];
        const float near=nearPlane;
        if(max({a.z,b.z,c.z})<near||min({a.z,b.z,c.z})>144)continue;
        float side=101/lens;
        if((a.x>a.z*side&&b.x>b.z*side&&c.x>c.z*side)||(a.x<-a.z*side&&b.x<-b.z*side&&c.x<-c.z*side))continue;
        float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,u=c.x-a.x,v=c.y-a.y,w=c.z-a.z;
        float nx=y*w-z*v,ny=z*u-x*w,nz=x*v-y*u;
        float light=gain*(.77f+.31f*abs((nx*.28f-ny*.7f+nz*.65f)/sqrtf(nx*nx+ny*ny+nz*nz+1e-14f)));
        if(min({a.z,b.z,c.z})>=near){draw(project(a),project(b),project(c),f.tex,light);continue;}
        V out[4],p=c;int n=0;
        for(auto q:{a,b,c}){
            if((p.z>=near)!=(q.z>=near)){
                float t=(near-p.z)/(q.z-p.z);
                out[n++]=project({p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),near,p.u+t*(q.u-p.u),p.v+t*(q.v-p.v)});
            }
            if(q.z>=near)out[n++]=project(q);p=q;
        }
        for(int j=2;j<n;j++)draw(out[0],out[j-1],out[j],f.tex,light);
    }
}
