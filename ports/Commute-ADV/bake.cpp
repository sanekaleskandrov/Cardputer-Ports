// Offline orthographic texture baker for the vertex/triangle batches in .mesh
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace std;
constexpr int W=2240,H=960;
struct V {float x,y,z,nx,ny,nz,u,v,r,g,b,a;};
struct RGB {uint8_t c[3];};
RGB tex[1024][1024],im[H][W];
RGB floorTex[H][W];
float floorY[H][W],sun[H][W];
bool floorPass;
uint8_t sprites[512][512][4];
float heightMap[H][W],ground[H][W];
uint8_t material[H][W];
void triangle(V a,V b,V c,int batch,bool collision){
    auto prepare=[&](V& v){
        v.x=(v.x+48)*8;v.z=(v.z+60)*8;
        if(!collision&&!floorPass){v.z-=min(v.y,18.f)*1.12f;v.x-=min(v.y,18.f)*.35f;}
    };
    prepare(a);prepare(b);prepare(c);
    float dx=b.x-a.x,dy=b.z-a.z,ex=c.x-a.x,ey=c.z-a.z,det=dx*ey-dy*ex;
    if(fabs(det)<.001f)return;
    int l=max(0,int(min({a.x,b.x,c.x}))),r=min(W-1,int(max({a.x,b.x,c.x})));
    int t=max(0,int(min({a.z,b.z,c.z}))),d=min(H-1,int(max({a.z,b.z,c.z})));
    for(int y=t;y<=d;y++)for(int x=l;x<=r;x++){
        float u=((x+.5f-a.x)*ey-(y+.5f-a.z)*ex)/det;
        float v=((y+.5f-a.z)*dx-(x+.5f-a.x)*dy)/det,w=1-u-v;
        if(u<-.00001f||v<-.00001f||w<-.00001f)continue;
        #define ATTR(q) (a.q*w+b.q*u+c.q*v)
        float h=ATTR(y);
        if(collision){
            if(h>=ground[y][x]){ground[y][x]=h;material[y][x]=batch;}
            continue;
        }
        if(floorPass){
            sun[y][x]=max(sun[y][x],h);
            if(h>0.63f||h<floorY[y][x])continue;
        }else if(h<heightMap[y][x])continue;
        auto p=tex[clamp(int(1024*ATTR(v)),0,1023)][clamp(int(1024*ATTR(u)),0,1023)];
        float alpha=1;
        if(batch==1||batch==6){
            auto s=sprites[clamp(int(512*ATTR(v)),0,511)][clamp(int(512*ATTR(u)),0,511)];
            if(s[3]<24)continue;
            alpha=s[3]/255.f;
            for(int i=0;i<3;i++)p.c[i]=s[i];
        }
        if(floorPass)floorY[y][x]=h;else heightMap[y][x]=h;
        auto& dst=floorPass?floorTex[y][x]:im[y][x];
        float light=(.65f+.62f*max(0.f,.67f*ATTR(nx)+.68f*ATTR(ny)-.3f*ATTR(nz)))*min(1.05f,1.3f*ATTR(a));
        float tint[]={ATTR(r)*1.08f,ATTR(g)*1.04f,ATTR(b)*.98f};
        for(int i=0;i<3;i++)dst.c[i]=batch==4?int(44+i*38+6*sinf(x*.11f+y*.37f)):
            clamp(int(light*tint[i]*p.c[i]*alpha+dst.c[i]*(1-alpha)),0,255);
        #undef ATTR
    }
}
template<class T> void get(FILE* f,T* p,size_t n=1){if(fread(p,sizeof(T),n,f)!=n)exit(2);}
int main(){
    auto f=fopen("scene.dat","rb");get(f,&tex);get(f,&sprites);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)heightMap[y][x]=ground[y][x]=floorY[y][x]=-100;
    for(int i=0;i<=10;i++){
        int n,m;get(f,&n);vector<V> v(n);
        if(i==10){for(auto& a:v)get(f,&a.x,3);}
        else get(f,v.data(),n);
        get(f,&m);
        for(int j=0;j<m;j++){
            uint16_t q[4];get(f,q,i==10?4:3);
            if(i==5||i==8||i==9)continue;
            triangle(v.at(q[0]),v.at(q[1]),v.at(q[2]),i==10?q[3]:i,i==10);
            if(i<10){
                floorPass=true;
                triangle(v.at(q[0]),v.at(q[1]),v.at(q[2]),i,false);
                floorPass=false;
            }
        }
    }
    fclose(f);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float h=heightMap[y][x];
        if(floorY[y][x]<-90)floorTex[y][x]={114,126,79};
        for(int i=1;i<110&&x+i<W&&y>=i/2;i+=3){
            if(sun[y-i/2][x+i]>floorY[y][x]+.18f*i+.24f){
                auto& p=floorTex[y][x];p.c[0]*=.58f;p.c[1]*=.64f;p.c[2]*=.74f;break;
            }
        }
        for(int i=3;i<110&&x+i<W&&y>=i/2;i+=3){
            if(heightMap[y-i/2][x+i]>h+.19f*i+.28f){
                auto& p=im[y][x];p.c[0]*=.61f;p.c[1]*=.67f;p.c[2]*=.79f;break;
            }
        }
    }
    f=fopen("scene.rgb","wb");fwrite(im,1,sizeof im,f);fwrite(ground,1,sizeof ground,f);fwrite(material,1,sizeof material,f);fclose(f);
    f=fopen("floor.rgb","wb");fwrite(floorTex,1,sizeof floorTex,f);fclose(f);
}
