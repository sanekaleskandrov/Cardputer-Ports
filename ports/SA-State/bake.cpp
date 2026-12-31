// Native preprocessing only. Stream triangles in; select a bounded working set per cell.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <vector>
#include <cassert>
#include <fcntl.h>
#include <io.h>
using namespace std;
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
constexpr int N=128,S=48,B=N*S/2,K=576;
struct V{float x,y,z,u,v;};
struct Tri{V p[3];int mat,illum;};
struct Candidate{float score;Tri tri;int side;};
struct Surface{u8 index[128];u16 palette[16];};
struct Tile{Surface image;u16 color;float detail;};
struct Line{int16_t p[2][3],car;};
struct Level{int at;float z;int rank;};
struct Wall{int at;float bottom,top;};
struct Bin{
    vector<Candidate> tris;
    vector<Line> lines;
    vector<float> ground;
    vector<u8> rank;
    vector<Level> levels;
    vector<Wall> walls;
    void start(){
        if(ground.empty()){ground.resize(S*S);rank.resize(S*S);}
    }
};
static Bin bins[N*N];
vector<Tile> tiles;
static u8 radar[N*3][N*3];
static int pos(float x){return clamp(int((x+B)/S),0,N-1);}
static float mid(int i){return i*S-B+24;}
void classify(Tri a,int type,int level=0){
    auto [x,y,z,u,v]=a.p[0];auto b=a.p[1],c=a.p[2];
    float cx=(x+b.x+c.x)/3,cy=(y+b.y+c.y)/3,cz=(z+b.z+c.z)/3;
    if(abs(cx)>B+160||abs(cy)>B+160||cz< -90||cz>800)return;
    int ii=pos(cx),jj=pos(cy);
    float nx=(b.y-y)*(c.z-z)-(b.z-z)*(c.y-y);
    float ny=(b.z-z)*(c.x-x)-(b.x-x)*(c.z-z);
    float nz=(b.x-x)*(c.y-y)-(b.y-y)*(c.x-x);
    float area=sqrtf(nx*nx+ny*ny+nz*nz);
    if(area<(type>=2?.015f:.075f))return;
    if(!level&&type){
        int x0=max(0,int(floorf(min({x,b.x,c.x})+B))),x1=min(2*B,int(ceilf(max({x,b.x,c.x})+B)));
        int y0=max(0,int(floorf(min({y,b.y,c.y})+B))),y1=min(2*B,int(ceilf(max({y,b.y,c.y})+B)));
        if(nz>.44f*area){
            for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
                float dx=i+.5f-B-x,dy=j+.5f-B-y;
                float l=(dx*(c.y-y)-dy*(c.x-x))/nz,r=(dy*(b.x-x)-dx*(b.y-y))/nz;
                if(l<0||r<0||l+r>1)continue;
                auto& bin=bins[j/S*N+i/S];bin.start();int at=j%S*S+i%S;
                float h=z+l*(b.z-z)+r*(c.z-z);
#if INTERIOR
                // Entrances are normalized to 24 m. A basement (PDOMES)
                // must not replace the playable upper storey in this grid.
                if(h<19)continue;
#endif
                u8 pr=bin.rank[at]&7;
                bool replace=pr<type||(pr==type&&h<bin.ground[at]);
                if(!INTERIOR&&pr&&abs(h-bin.ground[at])>1.05f)
                    bin.levels.push_back(replace?Level{at,bin.ground[at],pr}:Level{at,h,type});
                if(pr<type||(pr==type&&h<bin.ground[at])){
                    bin.rank[at]=(bin.rank[at]&8)|type;bin.ground[at]=h;
                }
            }
        }else if(type==1&&fabsf(nz)<area*.12f&&area>1.3f&&max({z,b.z,c.z})-min({z,b.z,c.z})>.85f){
#if INTERIOR
            if(max({z,b.z,c.z})>=19)
#endif
            for(int k=0;k<3;k++){
                V p=a.p[k],q=a.p[(k+1)%3];int steps=1+int(2*max(abs(p.x-q.x),abs(p.y-q.y)));
                for(int s=0;s<steps;s++){
                    float t=float(s)/steps;
                    int i=int(B+p.x+t*(q.x-p.x)),j=int(B+p.y+t*(q.y-p.y));
                    if(unsigned(i)>=B*2||unsigned(j)>=B*2)continue;
                    auto& bin=bins[j/S*N+i/S];bin.start();int at=j%S*S+i%S;
                    bin.rank[at]|=8;
                    if(!INTERIOR)bin.walls.push_back({at,min({z,b.z,c.z}),max({z,b.z,c.z})});
                }
            }
        }
    }
    if(nz<-.65f*area&&type==1)return;
    float longest=-1;int edge=0;bool outside=false;
    for(int k=0;k<3;k++){
        auto p=a.p[k],q=a.p[(k+1)%3];
        outside|=max(abs(p.x-mid(ii)),abs(p.y-mid(jj)))>31.5f;
        float s=max(abs(p.x-q.x),abs(p.y-q.y));
        if(s>longest){longest=s;edge=k;}
    }
    if(outside){
        if(level>12||longest<1)return;
        auto p=a.p[edge],q=a.p[(edge+1)%3];
        for(int i:{edge,(edge+1)%3}){
            auto t=a;t.p[i]={(p.x+q.x)/2,(p.y+q.y)/2,(p.z+q.z)/2,(p.u+q.u)/2,(p.v+q.v)/2};
            classify(t,type,level+1);
        }
        return;
    }
    auto& bin=bins[jj*N+ii];
    int side=!type?0:abs(nz)>.72f*area?1:abs(nx)>abs(ny)?(nx>0?2:3):(ny>0?4:5);
    bin.tris.push_back({area*(type>=2?2.3f:type?1.f:.64f),a,side});
}
template<class T> T get(){
    T t{};if(fread(&t,sizeof(T),1,stdin)!=1)abort();return t;
}
struct Face{int8_t pos[3][5];u8 tex;u16 color;};
struct Cell{
    u32 id,n;float base,step;u32 lines,page[9];u8 pad[72];
    u8 ground[S*S];Surface atlas[16];u8 roads[64][8];Face faces[K];
};
static_assert(sizeof(Cell)==15872);
int main(){
    _setmode(_fileno(stdin),_O_BINARY);
    int count=get<int>();
    while(count--){
        auto l=get<Line>();
        float x=l.p[0][0]/8.f,y=l.p[0][1]/8.f;
        if(abs(x)>B||abs(y)>B)continue;
        float u=l.p[1][0]/8.f,v=l.p[1][1]/8.f;
        if(hypotf(x-u,y-v)>78)continue;
        for(int j=pos(min(y,v)-4);j<=pos(max(y,v)+4);j++)
            for(int i=pos(min(x,u)-4);i<=pos(max(x,u)+4);i++)
                bins[j*N+i].lines.push_back(l);
    }
    for(;;){
        int n=get<int>();if(n==0)break;
        if(n<0){
            Tile t{};int r=0,g=0,b=0,k=0;
            t.image=get<Surface>();int lo=64,hi=0;
            for(auto byte:t.image.index)for(int idx:{byte&15,byte>>4}){
                if(!idx)continue;
                u16 c=t.image.palette[idx];int green=c>>5&63;
                r+=c>>11;g+=green;b+=c&31;k++;
                lo=min(lo,green);hi=max(hi,green);
            }
            t.detail=k==0?0:k<248?2.5f:.1f+min(1.6f,(hi-lo)/18.f);
            t.color=k?((r/k)<<11)|((g/k)<<5)|b/k:0x42c7;
            tiles.push_back(t);continue;
        }
        int type=get<int>();
        for(int i=0;i<n;i++)classify(get<Tri>(),type);
    }
    FILE* fp=fopen("state.bin","wb");assert(fp);
    u32 offsets[N*N+1]={};int total=0,used=0;
    vector<array<u8,512>> pages;
    vector<pair<u32,u32>> patch;
    int stacked=0,clearance=0;
    fseek(fp,512+N*N*4,SEEK_SET);
    for(int id=0;id<N*N;id++){
        auto& bin=bins[id];int i=id%N,j=id/N;
        offsets[id]=ftell(fp);
        if(bin.tris.empty()&&bin.ground.empty())continue;
        bin.start();Cell b{};b.id=id;used++;
        auto& group=bin.tris;
        stable_sort(group.begin(),group.end(),[](auto& a,auto& b){return a.score>b.score;});
        b.n=min(K,int(group.size()));total+=b.n;
        float low=10000,high=-10000;
        for(int k=0;k<S*S;k++)if(bin.rank[k]&7){
            low=min(low,bin.ground[k]);high=max(high,bin.ground[k]);
        }
        for(auto l:bin.levels)if(l.rank>=2){low=min(low,l.z);high=max(high,l.z);}
        for(auto& line:bin.lines)for(auto& pt:line.p){low=min(low,pt[2]/8.f);high=max(high,pt[2]/8.f);}
        for(unsigned k=0;k<b.n;k++)for(auto p:group[k].tri.p){low=min(low,p.z);high=max(high,p.z);}
        b.base=low==10000?0:floorf(low);
        b.step=max(.125f,ceilf((high-b.base)*8/254)/8);
        auto quant=[&](float f){return clamp(int(roundf((f-b.base)/b.step)),0,254);};
        if(!INTERIOR){
            for(auto w:bin.walls)if(w.bottom<bin.ground[w.at]+1.8f&&w.top>bin.ground[w.at]+.42f)
                bin.rank[w.at]|=16;
            for(auto& r:bin.rank)if((r&8)&&!(r&16)){
                if((r&7)&&((r&7)!=3))clearance++;
                r&=~8;
            }
        }
        for(int k=0;k<S*S;k++){
            int r=bin.rank[k];
            if((r&7)&&(!(r&8)||(r&7)==3))b.ground[k]=1+quant(bin.ground[k]);
        }
        for(size_t k=0;k<bin.lines.size();k++){
            auto& line=bin.lines[k];auto p=line.p[0],q=line.p[1];
            auto enc=[](float v){return u8(clamp(int(roundf(v*2))+128,0,255));};
            if(b.lines<64 && pos(p[0]/8.f)==i && pos(p[1]/8.f)==j){
            auto l=b.roads[b.lines++];
            l[0]=enc(p[0]/8.f-mid(i));l[1]=enc(p[1]/8.f-mid(j));l[2]=quant(p[2]/8.f);
            l[3]=enc(q[0]/8.f-mid(i));l[4]=enc(q[1]/8.f-mid(j));l[5]=quant(q[2]/8.f);
            l[6]=line.car&1;l[7]=line.car>>8;
            }
            // Use the traversable layer in preference to bridge roofs and decals.
            for(int t=0;t<=48;t++){
                float a=t/48.f;
                int x=int((p[0]+(q[0]-p[0])*a)/8.f+B)-i*S;
                int y=int((p[1]+(q[1]-p[1])*a)/8.f+B)-j*S;
                float z=(p[2]+(q[2]-p[2])*a)/8.f;
                int w=line.car?4:1;
                for(int dy=-w;dy<=w;dy++)for(int dx=-w;dx<=w;dx++){
                    if(unsigned(x+dx)>=S||unsigned(y+dy)>=S)continue;
                    int at=(y+dy)*S+x+dx;
                    if(!INTERIOR&&b.ground[at]){
                        // Sample once per level at the perpendicular projection.
                        // The ends of a sloping link must not consume both
                        // spare slots, displacing a highway above the ramp.
                        float h=b.base+(b.ground[at]-1)*b.step;
                        if(h>z+1.25f&&(bin.rank[at]&7)>=2)bin.levels.push_back({at,h,3});
                        if(h<z-1.25f){
                            float u=(i*S+x+dx-B+.5f)*8-p[0],v=(j*S+y+dy-B+.5f)*8-p[1];
                            float ax=q[0]-p[0],ay=q[1]-p[1];
                            float f=clamp((ax*u+ay*v)/max(1.f,ax*ax+ay*ay),0.f,1.f);
                            if(abs(f-a)<=.011f)bin.levels.push_back({at,(p[2]+f*(q[2]-p[2]))/8.f,4});
                        }
                    }
                    if(!b.ground[at]||b.base+(b.ground[at]-1)*b.step>z+1.25f)
                        b.ground[at]=1+quant(z);
                    if(line.car)bin.rank[at]=3;
                }
            }
        }
        if(!INTERIOR){
            // Two optional extra heights per metre. Only occupied 16x16 pages
            // consume SD space. Prioritize roads over building roofs.
            array<u8,512> alt[9]{};
            stable_sort(bin.levels.begin(),bin.levels.end(),[](auto a,auto b){
                return a.rank!=b.rank?a.rank>b.rank:a.z>b.z;
            });
            for(auto l:bin.levels){
                int k=l.at,h=1+quant(l.z);
                if(!b.ground[k]||abs(h-b.ground[k])*b.step<1.05f||l.z<b.base||l.z>b.base+254*b.step)continue;
                int x=k%S,y=k/S,at=(y%16*16+x%16)*2;
                auto& tile=alt[y/16*3+x/16];
                if(!tile[at]){tile[at]=h;stacked++;}
                else if(!tile[at+1]&&abs(tile[at]-h)*b.step>1.05f)tile[at+1]=h;
            }
            for(int t=0;t<9;t++)if(any_of(alt[t].begin(),alt[t].end(),[](u8 v){return v!=0;})){
                patch.emplace_back(offsets[id]+20+4*t,pages.size());
                pages.push_back(alt[t]);
            }
        }
        for(int y=0;y<3;y++)for(int x=0;x<3;x++){
            int roads=0,land=0;
            for(int l=0;l<256;l++){
                int k=(y*16+l/16)*S+x*16+l%16;
                roads+=(bin.rank[k]&7)==3;land+=b.ground[k]>0;
            }
            radar[j*3+y][i*3+x]=roads>=40?3:land>=80?2:land?1:0;
        }
        // Prefer visible area AND detail over the first 16 distinct materials.
        vector<pair<float,int>> materials;
        for(unsigned k=0;k<b.n;k++){
            auto& a=group[k];int mat=a.tri.mat;
            auto it=find_if(materials.begin(),materials.end(),[&](auto& p){return p.second==mat;});
            float value=sqrtf(a.score)*tiles[mat].detail;
            if(it==materials.end())materials.push_back({value,mat});else it->first+=value;
        }
        sort(materials.rbegin(),materials.rend());
        int ids[16],nn=min(16,int(materials.size()));
        for(int k=0;k<nn;k++){
            ids[k]=materials[k].second;b.atlas[k]=tiles[ids[k]].image;
        }
        for(unsigned k=0;k<b.n;k++){
            auto& a=group[k];auto& f=b.faces[k];auto& t=tiles[a.tri.mat];
            int slot=find(ids,ids+nn,a.tri.mat)-ids;
            f.tex=slot==nn?0:((slot+1)|(a.side<<5));
            f.color=f.tex?a.tri.illum:t.color;
            auto p=a.tri.p;
            int u=roundf((p[0].u+p[1].u+p[2].u)/3),v=roundf((p[0].v+p[1].v+p[2].v)/3);
            bool wide=false;
            for(int h=0;h<3;h++)wide|=max(abs(p[h].u-u),abs(p[h].v-v))>7.9f;
            if(wide&&f.tex)f.tex=(slot+1)|192;
            int scale=wide?4:16;
            for(int h=0;h<3;h++){
                auto d=f.pos[h];d[0]=roundf(4*(p[h].x-mid(i)));d[1]=roundf(4*(p[h].y-mid(j)));
                d[2]=quant(p[h].z)-128;
                d[3]=clamp(int(roundf((p[h].u-u)*scale)),-128,127);
                d[4]=clamp(int(roundf((p[h].v-v)*scale)),-128,127);
            }
        }
        size_t bytes=((5504+18*b.n+511)/512)*512;
        if(fwrite(&b,1,bytes,fp)!=bytes)abort();
    }
    offsets[N*N]=ftell(fp);
    for(auto& p:pages)if(fwrite(p.data(),512,1,fp)!=1)abort();
    for(auto [at,index]:patch){
        u32 offset=offsets[N*N]+512*index;
        fseek(fp,at,SEEK_SET);fwrite(&offset,4,1,fp);
    }
    printf("%d stacked samples, %d overhead walls cleared, %zu extra pages\n",stacked,clearance,pages.size());
    rewind(fp);fwrite("SAN3",4,1,fp);fseek(fp,508,SEEK_SET);fwrite(offsets,sizeof offsets,1,fp);fclose(fp);
    fp=fopen("radar.bin","wb");fwrite(radar,sizeof radar,1,fp);fclose(fp);
    printf("%d sectors, %d faces, %u bytes\n",used,total,offsets[N*N]);
}
