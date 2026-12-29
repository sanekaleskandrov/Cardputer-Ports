// Offline orthographic texture baking. Input: Unity world-space triangles with UV0.
// The vertical origin moves with the reference road so that even a tall mountain
// needs only a small ring of columns on the Cardputer.
#include <math.h>
#include <stdint.h>
typedef struct {float x,y,z,u,v;} Vertex;
static float fract(float x){return x-floorf(x);}
__declspec(dllexport) void bake(uint32_t *pixels,float *z,const float *ground,
    int width,int height,int above,float scale,const Vertex *tri,int count,
    const uint32_t *tex,int tw,int th,float light) {
    for(int k=0;k<count;k++,tri+=3){
        Vertex a=tri[0],b=tri[1],c=tri[2];
        float ux=b.x-a.x,uy=b.y-a.y,vx=c.x-a.x,vy=c.y-a.y,det=ux*vy-uy*vx;
        if(fabsf(det)<1.e-7f)continue;
        float inv=1.f/det;
        int left=fmaxf(0,floorf(fminf(a.x,fminf(b.x,c.x))*scale)),
            right=fminf(width,ceilf(fmaxf(a.x,fmaxf(b.x,c.x))*scale));
        float hi=fmaxf(a.y,fmaxf(b.y,c.y)),lo=fminf(a.y,fminf(b.y,c.y));
        for(int x=left;x<right;x++){
            float dx=(x+.5f)/scale-a.x,center=ground[x]*scale+above;
            int top=fmaxf(0,floorf(center-hi*scale)),bottom=fminf(height,ceilf(center-lo*scale));
            for(int y=top;y<bottom;y++){
                float dy=(center-y-.5f)/scale-a.y;
                float q=(dx*vy-dy*vx)*inv,r=(dy*ux-dx*uy)*inv,p=1.f-q-r;
                if(p<-.00001f||q<-.00001f||r<-.00001f)continue;
                float depth=a.z*p+b.z*q+c.z*r;
                int idx=x*height+y;
                if(z[idx]<depth)continue;
                int u=(int)(fract(a.u*p+b.u*q+c.u*r)*tw)%tw;
                int v=th-1-(int)(fract(a.v*p+b.v*q+c.v*r)*th)%th;
                uint32_t val=tex[v*tw+u];
                if((val>>24)<100)continue;
                if(light<1.f){
                    val=0xff000000u|((unsigned)((val&255)*light))|
                        ((unsigned)(((val>>8)&255)*light)<<8)|((unsigned)(((val>>16)&255)*light)<<16);
                }
                pixels[idx]=val;z[idx]=depth;
            }
        }
    }
}
