// Offline visibility and texture baking. Output is world-space triangles, not views.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cassert>
#include <vector>
using namespace std;
struct V{float x,y,z;
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator*(float s)const{return {x*s,y*s,z*s};}
    float len()const{return sqrtf(x*x+y*y+z*z);}
};
struct Vertex{V p;float u,v,s,t;};
struct Tri{Vertex a[3];float tex,door,light;};
uint8_t lookup[32768];
struct Patch{int16_t p[9];uint8_t w,h,door,shade;};
static_assert(sizeof(Patch)==22);
struct Tex{
    unsigned w,h;
    vector<uint8_t> rgb;
    const uint8_t* at(float u,float v)const{
        int x=clamp(int((u-floorf(u))*w),0,int(w-1)),y=clamp(int((v-floorf(v))*h),0,int(h-1));
        return &rgb[(x+y*w)*3];
    }
};
vector<Tri> scene;
vector<Tex> textures;
constexpr int N=72,limit=164000;
int start(int w,int h,int y){return (w+1)*y-w*y*(y-1)/(2*h);}
int bytes(int w,int h){return (start(w,h,h)+1)&~1;}
struct Pixel{float z;int id;} pix[6][N*N];
void triangle(int side,int id,V a,V b,V c){
    auto proj=[](V v){return V{N*.5f+v.x*(N*.5f)/v.z,N*.5f+v.y*(N*.5f)/v.z,1.f/v.z};};
    a=proj(a);b=proj(b);c=proj(c);
    if(a.y>b.y)swap(a,b);if(a.y>c.y)swap(a,c);if(b.y>c.y)swap(b,c);
    int lo=max(0,(int)ceilf(a.y)),hi=min(N,(int)ceilf(c.y));
    for(int y=lo;y<hi;y++){
        V v=y<b.y?a:b,w=y<b.y?b:c;
        if(w.y<=v.y)continue;
        V l=a+(c-a)*((y-a.y)/(c.y-a.y)),r=v+(w-v)*((y-v.y)/(w.y-v.y));
        if(l.x>r.x)swap(l,r);
        int x=max(0,(int)ceilf(l.x)),end=min(N,(int)ceilf(r.x));
        if(x>=end)continue;
        float dz=(r.z-l.z)/(r.x-l.x),z=l.z+dz*(x-l.x);
        for(;x<end;x++,z+=dz){
            auto& p=pix[side][y*N+x];
            if(p.z<z)p={z,id};
        }
    }
}
void project(int side,int id,V a,V b,V c){
    if(max({a.z,b.z,c.z})<.12f)return;
    auto mask=[](V v){return (v.x>v.z)|((v.x< -v.z)<<1)|((v.y>v.z)<<2)|((v.y< -v.z)<<3);};
    if(mask(a)&mask(b)&mask(c))return;
    V last=c,points[4];int n=0;
    for(auto v:{a,b,c}){
        if((v.z>=.12f)!=(last.z>=.12f))points[n++]=last+(v-last)*((.12f-last.z)/(v.z-last.z));
        if(v.z>=.12f)points[n++]=v;last=v;
    }
    for(int j=2;j<n;j++)triangle(side,id,points[0],points[j-1],points[j]);
}
void draw(int i,V eye){
    const auto& t=scene[i];
    V a=t.a[0].p-eye,b=t.a[1].p-eye,c=t.a[2].p-eye;
    for(int d=0;d<3;d++){
        project(2*d,i,a,b,c);project(2*d+1,i,a*-1,b*-1,c*-1);
        a={a.y,a.z,a.x};b={b.y,b.z,b.x};c={c.y,c.z,c.x};
    }
}
struct Face{int id;float score,x,y;int w,h;};
int main(){
    auto f=fopen("scene.dat","rb");assert(f);Tri tri;
    while(fread(&tri,sizeof tri,1,f)){
        float longest=0;int k=0;
        for(int j=0;j<3;j++){
            float l=(tri.a[(j+1)%3].p-tri.a[(j+2)%3].p).len();
            if(l>longest){k=j;longest=l;}
        }
        rotate(tri.a,tri.a+k,tri.a+3);scene.push_back(tri);
    }
    fclose(f);f=fopen("tex.dat","rb");unsigned w,h;
    while(fread(&w,4,1,f)){
        fread(&h,4,1,f);Tex tex{w,h};tex.rgb.resize(w*h*3);fread(tex.rgb.data(),1,w*h*3,f);
        textures.push_back(std::move(tex));
    }
    fclose(f);f=fopen("palette.dat","rb");if(!f||fread(lookup,1,32768,f)!=32768)return 2;
    fclose(f);f=fopen("eyes.dat","rb");auto out=fopen("world.bin","wb");
    vector<int> table;fseek(out,8192,SEEK_SET);
    int eyes,page=0,maximum=0;
    while(fread(&eyes,4,1,f)){
        V eye[10];assert(eyes<=10);fread(eye,sizeof(V),eyes,f);
        vector<int> ids;vector<float> hits(scene.size(),0);
        for(int i=0;i<int(scene.size());i++){
            auto a=scene[i].a;
            V mid=(a[0].p+a[1].p+a[2].p)*(1.f/3);
            float d=(mid-eye[0]).len(),r=max({(mid-a[0].p).len(),(mid-a[1].p).len(),(mid-a[2].p).len()});
            if(d-r>29)continue;
            if(scene[i].door){if(d-r<(scene[i].door<=17?15:10))hits[i]=.35f;continue;}
            if((r>2&&d-r<14)||(d-r<3.8&&r>.18f))hits[i]=.12f;
            ids.push_back(i);
        }
        for(int j=0;j<eyes;j++){
            for(auto& side:pix)for(auto& p:side)p={0,-1};
            for(int i:ids)draw(i,eye[j]);
            for(auto& side:pix)for(auto p:side)if(p.id>=0)hits[p.id]+=min(.7f,p.z+.05f)*(j==0?2:1);
        }
        vector<Face> faces;
        for(int i=0;i<int(scene.size());i++)if(hits[i]>0){
            auto a=scene[i].a;float x=(a[1].p-a[0].p).len(),y=(a[2].p-a[0].p).len();
            float score=hits[i]+min(1.7f,x*y*.24f)+(scene[i].door?min(300.f,x*y*(scene[i].door<=17?23:11)):0);
            float amount=sqrtf(score);
            faces.push_back({i,score,amount*sqrtf(x/y),amount*sqrtf(y/x)});
        }
        sort(faces.begin(),faces.end(),[](auto a,auto b){return a.score>b.score;});
        maximum=max(maximum,int(faces.size()));
        if(faces.size()>2350)faces.resize(2350);
        auto size=[&](float k){
            int bytes=4;
            for(auto& a:faces){
                a.w=clamp(int(.6f+a.x*k),1,240);a.h=clamp(int(.6f+a.y*k),1,240);
                bytes+=sizeof(Patch)+::bytes(a.w,a.h);
            }
            return bytes;
        };
        float l=0,r=4;
        for(int i=0;i<14;i++){float m=(l+r)/2;if(size(m)>limit)r=m;else l=m;}
        int n=size(l);table.push_back(ftell(out));table.push_back(n);
        int count=faces.size();fwrite(&count,4,1,out);
        for(auto g:faces){
            auto t=scene[g.id];Patch p{};
            for(int j=0;j<3;j++){
                V v=t.a[j].p;
                p.p[3*j]=roundf(v.x*256);p.p[3*j+1]=roundf(v.y*256);p.p[3*j+2]=roundf(v.z*256);
            }
            p.w=g.w;p.h=g.h;p.door=t.door;fwrite(&p,sizeof p,1,out);
            auto& tex=textures.at(int(t.tex));auto a=t.a;uint8_t row[244];
            for(int y=0;y<g.h;y++){
                int n=start(g.w,g.h,y+1)-start(g.w,g.h,y);
                for(int x=0;x<n;x++){
                    float s=(x+.5f)/g.w,u=(y+.5f)/g.h;
                    if(s+u>1){float f=1/(u+s);s*=f;u*=f;}
                    float tu=a[0].u*(1-s-u)+s*a[1].u+u*a[2].u,tv=a[0].v*(1-s-u)+s*a[1].v+u*a[2].v;
                    float du=(a[1].u-a[0].u)*.23f/g.w,dv=(a[1].v-a[0].v)*.23f/g.w;
                    float eu=(a[2].u-a[0].u)*.23f/g.h,ev=(a[2].v-a[0].v)*.23f/g.h;
                    auto p=tex.at(tu,tv),p1=tex.at(tu+du,tv+dv),p2=tex.at(tu+eu,tv+ev),p3=tex.at(tu-du-eu,tv-dv-ev);
                    float l=.56f;
                    if(t.light>=0){
                        auto q=textures.at(int(t.light)).at(a[0].s*(1-s-u)+s*a[1].s+u*a[2].s,a[0].t*(1-s-u)+s*a[1].t+u*a[2].t);
                        l=clamp(.17f+(2*q[0]+q[1]+q[2])*.0027f,.15f,.88f);
                    }
                    auto tone=[&](int c){return min(31,int((p[c]+p1[c]+p2[c]+p3[c])*.25f*l+4)>>3);};
                    row[x]=lookup[tone(0)*1024+tone(1)*32+tone(2)];
                }
                fwrite(row,1,n,out);
            }
            if(start(g.w,g.h,g.h)&1)fputc(0,out);
        }
        assert(ftell(out)==table[table.size()-2]+n);
        page++;
    }
    printf("%d pages, max %d candidates, %ld bytes\n",page,maximum,ftell(out));
    rewind(out);fwrite(table.data(),4,table.size(),out);fclose(out);
}
