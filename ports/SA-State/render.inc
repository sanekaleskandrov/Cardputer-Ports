float sq(float x){return x*x;}
float range(float x,float y){return sq(px-x)+sq(py-y);}
u16 swap(u16 p){return (p>>8)|(p<<8);}
u16 rgb(int r,int g,int b){return ((r&248)<<8)|((g&252)<<3)|(b>>3);}
void box(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(y+h,135);j++)
        for(int i=max(x,0);i<min(x+w,240);i++)screen[j][i]=swap(c);
}
void label(int x,int y,const char* s,u16 c,int zoom=1){
    for(;*s;s++,x+=6*zoom){
        const char* p=strchr(alphabet,*s);
        if(!p)continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
            if(letters[p-alphabet][i]&(1<<j))box(x+i*zoom,y+j*zoom,zoom,zoom,c);
    }
}
constexpr u16 black=0x1084,white=0xfffd,gold=0xfda8,green=0x572e;
u8 smallFont[64][24];
bool fontReady;
u16 blend(u16,u16,unsigned);
void text(int x,int y,const char* s,u16 c=white,int z=1){
    if(fontReady&&z==1){
        s=tr(s);
        for(int pass=0;pass<2;pass++)for(int k=0;s[k];k++){
            int index=u8(s[k])-32;
            if(index>=96&&index<128){
                for(int i=0;i<5;i++)for(int j=0;j<7;j++)
                    if(cyrillic[index-96][i]&(1<<j))
                        box(x+6*k+i+pass-1,y+j+pass-1,pass?1:3,pass?1:3,pass?c:0);
                continue;
            }
            if(unsigned(index)>=64)continue;
            auto g=smallFont[index];
            for(int i=0;i<48;i++){
                int alpha=(g[i/2]>>(i%2?0:4))&15;
                if(alpha<2)continue;
                int u=x+6*k+i%6,v=y+i/6;
                if(!pass){if(alpha>=6)box(u-1,v-1,3,3,0);}
                else if(unsigned(u)<240&&unsigned(v)<135){
                    auto& dst=screen[v][u];
                    dst=swap(blend(swap(dst),c,min(32,alpha*2+3)));
                }
            }
        }
        return;
    }
    label(x+1,y+1,s,0,z);label(x,y,s,c,z);
}
void number(int x,int y,int n,int count,u16 c=white){
    char tmp[9]={};n=max(0,n);
    for(int i=count;i>0;i--){tmp[i-1]=char('0'+n%10);n/=10;}
    text(x,y,tmp,c);
}
bool readAt(FILE* f,int offset,void* dest,size_t n){
    return f && !fseek(f,offset,SEEK_SET) && fread(dest,1,n,f)==n;
}
FILE* openFile(const char* name){
#ifdef __XTENSA__
    char path[40]="/games/SA2/";
#else
    char path[40]="BinDeck/Games/SA2/";
#endif
    return fopen(strcat(path,name),"rb");
}
// Camera-space coordinates are clipped before projection, including the road
// under the player. Screen memory after the 160x90 world holds actor vertices.
struct Vertex {float x,y,z,u,v;};
struct Edge {
    float x,d,u,v;
    void add(Edge b){x+=b.x;d+=b.d;u+=b.u;v+=b.v;}
};
// The second traffic mesh lives past projected vertices until LCD expansion.
static_assert(1152*sizeof(Vertex)+W*H*2<=109*240*2);
static_assert(sizeof(Vehicle)<=(135-109)*240*2);
u16* pixels(){return reinterpret_cast<u16*>(screen);}
Vertex camera(float x,float y,float z,float u=0,float v=0){
    x-=viewX;y-=viewY;
    return {cs*x-sn*y,viewZ-z,sn*x+cs*y,u,v};
}
Vertex project(Vertex a){
    float k=focal/a.z;
    return {80+a.x*k,horizon+a.y*k,160*k,a.u*k,a.v*k};
}
Edge slope(Vertex a,Vertex b){
    float r=1.f/max(.0001f,b.y-a.y);
    return {(b.x-a.x)*r,(b.z-a.z)*r,(b.u-a.u)*r,(b.v-a.v)*r};
}
Edge edge(Vertex a,Edge d,float y){
    float t=y-a.y;
    return {a.x+t*d.x,a.z+t*d.d,a.u+t*d.u,a.v+t*d.v};
}
u16 blend(u16 a,u16 b,unsigned t){
    unsigned x=(a|(unsigned(a)<<16))&0x07e0f81f;
    unsigned y=(b|(unsigned(b)<<16))&0x07e0f81f;
    unsigned z=(x+(((y-x)*t)>>5))&0x07e0f81f;
    return u16(z|z>>16);
}
#include "lighting.inc"
void raster(Vertex a,Vertex b,Vertex c,int tex,u16 color){
    if(a.y>b.y)std::swap(a,b);
    if(b.y>c.y)std::swap(b,c);
    if(a.y>b.y)std::swap(a,b);
    if(c.y<=0||a.y>=H||c.y-a.y<.3f)return;
    Edge along=slope(a,c);
    for(int half=0;half<2;half++){
        Vertex p=half?b:a,q=half?c:b;
        int top=max(0,int(ceilf(p.y))),end=min(H,int(ceilf(q.y)));
        if(top>=end)continue;
        auto step=slope(p,q);
        Edge l=edge(a,along,float(top)),r=edge(p,step,float(top));
        for(int y=top;y<end;y++,l.add(along),r.add(step)){
            auto left=l,right=r;
            if(left.x>right.x)std::swap(left,right);
            int x=max(0,int(ceilf(left.x))),last=min(W,int(ceilf(right.x)));
            if(x>=last)continue;
            float inv=1.f/max(.001f,right.x-left.x);
            float dd=(right.d-left.d)*inv,du=(right.u-left.u)*inv,dv=(right.v-left.v)*inv;
            float d=left.d+dd*(x-left.x),u=left.u+du*(x-left.x),v=left.v+dv*(x-left.x);
            for(;x<last;x++,d+=dd,u+=du,v+=dv){
                if(d<=depth[y][x]||d<216)continue;
                u16 col=color;
                if(tex){
                    float k=160.f/d;
                    int at=(int(v*k+1024)&15)*16+(int(u*k+1024)&15);
                    int idx=(textures[tex-1].index[at>>1]>>((at&1)*4))&15;
                    if(!idx)continue;
                    col=lit[tex-1][idx];
                    if(color)col=blend(col,0,color);
                }
                if(d<fogDepth)col=blend(col,haze,min(32,int((fogDepth-d)*fogRate)));
                depth[y][x]=u16(d);
                pixels()[y*W+x]=col;
            }
        }
    }
}
void triangle(Vertex a,Vertex b,Vertex c,int texture,u16 color){
    constexpr float near=.40f;
    if((a.z<near&&b.z<near&&c.z<near)||
       (a.z>75&&b.z>75&&c.z>75)||
       (a.x>.8f*a.z&&b.x>.8f*b.z&&c.x>.8f*c.z)||
       (a.x<-.8f*a.z&&b.x<-.8f*b.z&&c.x<-.8f*c.z))return;
    if(a.z>=near&&b.z>=near&&c.z>=near){
        raster(project(a),project(b),project(c),texture,color);return;
    }
    Vertex out[4],prev=c;
    int n=0;
    for(auto v:{a,b,c}){
        if((v.z>=near)!=(prev.z>=near)){
            float k=(near-prev.z)/(v.z-prev.z);
            out[n++]=project({prev.x+(v.x-prev.x)*k,prev.y+(v.y-prev.y)*k,near,
                              prev.u+(v.u-prev.u)*k,prev.v+(v.v-prev.v)*k});
        }
        if(v.z>=near)out[n++]=project(v);
        prev=v;
    }
    for(int j=2;j<n;j++)raster(out[0],out[j-1],out[j],texture,color);
}
void buildings(float nearWall=0){
    for(const auto& block:cells){
        if(!block.n)continue;
        int id=int(block.id);
        float cx=X+S*(id%N)+24,cy=Y+S*(id/N)+24;
        auto center=camera(cx,cy,0);
        if(center.z< -46||fabsf(center.x)>.8f*center.z+59)continue;
        textures=block.atlas;
        for(int i=0;i<16;i++)for(int j=1;j<16;j++)
            lit[i][j]=lightColor(textures[i].palette[j],worldLight);
        for(unsigned j=0;j<block.n;j++){
            auto& f=block.face[j];
            int face=f.tex>>5,tex=f.tex&31;
            float scale=face==6?4.f:1.f;
            Vertex v[3];
            for(int k=0;k<3;k++){
                auto p=f.pos[k];
                v[k]=camera(cx+p[0]*.25f,cy+p[1]*.25f,block.base+(128+p[2])*block.step,p[3]*scale,p[4]*scale);
            }
            if(nearWall>0&&min({v[0].z,v[1].z,v[2].z})<nearWall){
                float high=max({v[0].y,v[1].y,v[2].y}),low=min({v[0].y,v[1].y,v[2].y});
                if(high-low>1.5f||high<viewZ-pz-4.8f)continue;
            }
            int shade=faceShade[face]+((dayShade[f.color&255]+nightShade[f.color>>8])>>5);
            triangle(v[0],v[1],v[2],tex,tex?clamp(shade,0,27):lightColor(f.color,flatLight));
        }
    }
}
void model(u8* data,int bytes,float x,float y,float z,float angle,float roll=0,float pitch=0,
           float mix=0,float seat=0,float height=0){
    auto buf=reinterpret_cast<const u16*>(data);
    int nv=buf[0],nf=buf[1];
    if(!nv||!nf||nv>1152||4+6*nv+8*nf>bytes){fault="MESH SIZE";return;}
    auto v=reinterpret_cast<Vertex*>(screen[60]);
    auto p=reinterpret_cast<const int16_t*>(buf+2);
    auto t=buf+2+3*nv;
    auto next=reinterpret_cast<const int16_t*>(t+4*nf);
    auto uv=reinterpret_cast<const u8*>(next);
    if(mix&&4+12*nv+8*nf>bytes){fault="POSE PAIR";return;}
    float unit=bytes==12208?buf[6103]:2048;
    if(unit<256||unit>2048){fault="UPDATE CARS.BIN";return;}
    float c=cosf(angle)/unit,s=sinf(angle)/unit;
    bool rotor=driving&&active.kind==3&&data==active.mesh;
    float spin=timeGame*(26+fabsf(speed)*.25f),rc=rotor?cosf(spin):0,rs=rotor?sinf(spin):0;
    float cr=cosf(roll),sr=sinf(roll),cp=cosf(pitch),sp=sinf(pitch);
    for(int i=0;i<nv;i++,p+=3){
        float u=p[0],w=p[1],h=p[2];
        if(mix){
            u+=(next[0]-u)*mix;w+=(next[1]-w)*mix;h+=(next[2]-h)*mix;next+=3;
        }
        if(rotor&&(data[12062+i/8]&(1<<(i%8)))){u=p[0]*rc-p[1]*rs;w=p[1]*rc+p[0]*rs;}
        w+=seat*unit;h+=height*unit;
        float right=u*cr-h*sr,up=h*cr+u*sr,forward=w*cp-up*sp;
        v[i]=camera(x+right*c+forward*s,y-right*s+forward*c,z+(up*cp+w*sp)/unit);
    }
    Gain gain=localLight(x,y,z);
    if(bytes==12208){
        textures=reinterpret_cast<Surface*>(data+11476);
        for(int i=0;i<3;i++)for(int j=1;j<16;j++)lit[i][j]=lightColor(textures[i].palette[j],gain);
    }
    for(int i=0;i<nf;i++,t+=4){
        int first=t[0]&16383,second=t[1]&2047,tex=t[0]>>14,tag=t[1]>>11;
        if(first>=nv||second>=nv||t[2]>=nv){fault="MESH INDEX";return;}
        if(bytes==12208&&(tag||loosePanel)){
            unsigned part=(tag&15)?1u<<((tag&15)-1):0;
            bool broken=tag&16;
            bool show=loosePanel?broken&&(part&loosePanel):
                broken?((shownPanels&part)&&!((shownPanels>>16)&part)):!(shownPanels&part);
            if(!show){if(tex)uv+=3;continue;}
        }
        if(tex){
            if(bytes!=12208||uv+3>data+10624){fault="CAR UV";return;}
            for(int j=0;j<3;j++){
                auto& a=v[j==1?second:j?t[j]:first];a.u=*uv&15;a.v=*uv++>>4;
            }
        }
        triangle(v[first],v[second],v[t[2]],tex,tex?0:bytes==2048?t[3]:lightColor(t[3],gain));
    }
}
void shadow(float x,float y,float z,float radius){
    x-=sunX*radius*shadowStretch;y-=sunY*radius*shadowStretch;
    auto p=camera(x,y,z+.09f);
    if(p.z<1)return;
    auto a=project(p);
    float r=focal*radius/p.z;
    for(int j=max(0,int(a.y-r*.35f));j<min(H,int(a.y+r*.35f)+1);j++)
        for(int i=max(0,int(a.x-r));i<min(W,int(a.x+r)+1);i++)
            if(sq(i-a.x)+sq((j-a.y)*3)<r*r&&depth[j][i]<a.z*1.35f)
                pixels()[j*W+i]=blend(pixels()[j*W+i],0,shadowAlpha);
}
