// Model-space animation. Scene cameras and a separate projection for held objects.
struct Vertex {int16_t x,y,z;};
struct Tri {u16 a,b,c,color;};
struct Mesh {u32 offset;u16 n,count,frames,pad;};
struct Point {float x,y,z;};
struct Artwork {
    u16 icons[8][9][9];
    u8 tile[64][64];
    u16 cursor[14][11];
    Vertex capsules[31];
    u8 metal[64][80];
    int16_t tracks[6][17];
} art;
float curve(int id,float t){
    float k=16*clamp(t,0.f,1.f);int j=min(int(k),15);
    auto v=art.tracks[id];
    return .001f*(v[j]+(k-j)*(v[j+1]-v[j]));
}
constexpr int modelsCount=37;
Mesh bank[modelsCount];
FILE* models;
constexpr int vertexLimit=1320;
alignas(4) u8 pool[92864];
struct SkinAtlas {u16 palette[256];u8 texel[96][128],uv[2426][6];} skin;
Vertex mutation[2][vertexLimit];
// Morph readback only runs between frames.
static union {Point points[vertexLimit];int8_t change[vertexLimit][3];};
u8 region[2460];
struct Changes{
    u32 missing;
    int eye,pupil;
    u8 weight[54],material[21],increases[21];
} changes[2];
FILE* morphs;
bool ioError;
int showMutation=-1;
void mutate(int who,int shape,int percent=47){
    int n=bank[0].n;
    if(!readAt(morphs,shape*n*3,change,n*3)){ioError=true;return;}
    for(int i=0;i<n;i++){
        auto& m=mutation[who][i];
        m.x=clamp(m.x+change[i][0]*percent*64/1000,-510,510);
        m.y=clamp(m.y+change[i][1]*percent*64/1000,-510,510);
        m.z=clamp(m.z+change[i][2]*percent*64/1000,-510,510);
    }
}
u16 anatomy(int who,int i,u16 c){
    auto& p=changes[who];int tag=region[i];
    if(tag>=4&&((p.missing>>(tag-4))&1))return 0;
    if(tag==2||tag==3){
        if(p.eye==tag)return 0;
        if(p.pupil&&c<0x8000){
            constexpr u16 iris[]={0,0x3104,0x6a22,0x2135,0x13c7,0xb22a,0x9ba4};
            return iris[p.pupil];
        }
    }
    if(tag==1){
        int r=c>>11,g=(c>>5)&63,b=c&31;
        int flare=p.material[3]/8,pale=p.material[2]/8;
        if((i*37)%120<p.material[4])return 0x8966;
        r=clamp(r+flare-p.material[1]/8,0,31);g=clamp(g+pale-flare,0,63);
        b=clamp(b+pale+p.material[1]/10,0,31);c=(r<<11)|(g<<5)|b;
    }
    return c?c:1;
}
Vertex* rest[modelsCount];
Tri* faces[modelsCount];
Tri faceAt(int id,int i){
    if(bank[id].n>=256)return faces[id][i];
    const u8* p=reinterpret_cast<const u8*>(faces[id])+5*i;
    return {p[0],p[1],p[2],u16(p[3]|p[4]<<8)};
}
u16 depth[H][W];
int numTris,shaded,streamBytes;
constexpr int propLimit=240; // Largest animated prop in this bank has 230 vertices.
struct Poses {
    Vertex body[2][vertexLimit],prop[2][propLimit];
};
// The dispenser uses a static pose; its CRT and skinned keyframes never coexist.
static union {Poses cache;u16 crt[68][128],logo[48][92];};
int keys[2][2];
int crtID=-1;
void dispenseScreen(int id){
    if(crtID!=id){
        auto f=fopen(BASE "clinic.bin","rb");
        if(id==6){
            if(!readAt(f,0,logo,sizeof logo))ioError=true;
        }else if(!readAt(f,sizeof logo+sizeof art+id*sizeof crt,crt,sizeof crt))ioError=true;
        if(f)fclose(f);
        crtID=id;
    }
}
Vertex* frame(int id,int key){
    if(key==0)return rest[id];
    if(crtID>=0){
        memset(keys,0,sizeof keys);
        crtID=-1;
    }
    auto& tag=keys[id!=0][key%2];
    Vertex* slot=id?cache.prop[key%2]:cache.body[key%2];
    if(tag!=id*65536+key){
        auto& m=bank[id];
        int size=m.n*sizeof(Vertex);
        if(!readAt(models,m.offset+8*m.count+key*size,slot,size)){
            ioError=true;return rest[id];
        }
        streamBytes+=size;tag=id*65536+key;
    }
    return slot;
}
bool loadMeshes(){
    models=fopen(BASE "models.bin","rb");
    if(!readAt(models,0,bank,sizeof bank))return false;
    unsigned used=0;
    for(int id=0;id<modelsCount;id++){
        auto m=bank[id];
        if(!m.n||m.n>vertexLimit||!m.frames||!m.count||m.count>2700||m.offset>16000000)return false;
        // These props now come from the scene with their full world transform.
        if(id==20||id==23||(id>=26&&id<=28)||(id>=30&&id<=33))continue;
        if(id&&m.frames>1&&m.n>propLimit)return false;
        unsigned indices=m.n<256?(5*m.count+1)&~1:8*m.count;
        unsigned size=indices+sizeof(Vertex)*m.n;
        if(used+size>sizeof pool)return false;
        faces[id]=reinterpret_cast<Tri*>(pool+used);
        rest[id]=reinterpret_cast<Vertex*>(pool+used+indices);
        if(m.n>=256){
            if(!readAt(models,m.offset,pool+used,size))return false;
        }else{
            // Compact small props to three byte indices plus RGB565 at load.
            if(8*m.count>sizeof cache||!readAt(models,m.offset,&cache,8*m.count)||
               !readAt(models,m.offset+8*m.count,rest[id],6*m.n))return false;
            auto src=reinterpret_cast<Tri*>(&cache);
            auto dst=pool+used;
            for(int i=0;i<m.count;i++){
                auto f=src[i];
                if(max(f.a,max(f.b,f.c))>=m.n)return false;
                *dst++=f.a;*dst++=f.b;*dst++=f.c;*dst++=f.color;*dst++=f.color>>8;
            }
        }
        used+=size;
        for(int i=0;i<m.count;i++){
            auto t=faceAt(id,i);if(max(t.a,max(t.b,t.c))>=m.n)return false;
        }
    }
    morphs=fopen(BASE "morph.bin","rb");
    return bank[0].frames==525&&bank[0].count==2426&&readAt(morphs,162*bank[0].n,region,bank[0].count);
}
void sprite(int x,int y,const u16* pixels,int w,int h){
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        auto pixel=pixels[j*w+i];
        if(pixel&&unsigned(y+j)<H&&unsigned(x+i)<W)screen[y+j][x+i]=pixel;
    }
}
void icon(int x,int y,int i){
    if(i>1){sprite(x,y,art.icons[i][0],9,9);return;}
    constexpr u16 palette[]={0x56ed,0xba9f};
    for(int j=0;j<9;j++)for(int k=0;k<9;k++)
        if(unsigned(y+j)<H&&unsigned(x+k)<W&&art.icons[i][j][k])screen[y+j][x+k]=flip(palette[i]);
}
u16 tint(u16 color,float l,float rim=0){
    int r=min(31,int((color>>11)*l+rim*3));
    int g=min(63,int(((color>>5)&63)*l+rim*20));
    int b=min(31,int((color&31)*l+rim*11));
    return flip((r<<11)|(g<<5)|b);
}
void worldSpan(int y,int x,int end,float z,float dx,u16 material);
void triangle(const Point& a,const Point& b,const Point& c,u16 color,float light,float slope=1,int faceID=-1,int who=-1){
    float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
    float nz=ux*vy-uy*vx;
    if(fabsf(nz)<.08f)return;
    int left=max(0,int(min(a.x,min(b.x,c.x)))),right=min(W-1,int(max(a.x,max(b.x,c.x))));
    int top=max(0,int(min(a.y,min(b.y,c.y)))),bottom=min(H-1,int(max(a.y,max(b.y,c.y))));
    if(top>bottom||left>right)return;
    float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz;
    float dx=-nx/nz,dy=-ny/nz;
    float brightness=0,edgeLight=0;
    int u0=0,v0=0,dudx=0,dvdx=0,dudy=0,dvdy=0;
    u16 rgb=flip(color);
    if(light){
        nx*=slope;ny*=slope;
        float inv=(nz>0?1.f:-1.f)/sqrtf(nx*nx+ny*ny+nz*nz);
        float key=max(0.f,(-.48f*nx-.73f*ny+.49f*nz)*inv);
        float rim=max(0.f,(nx*.92f-ny*.39f-nz*.32f)*inv);
        brightness=(.21f+key*1.01f)*light;edgeLight=rim*.52f;
        rgb=tint(color,brightness,edgeLight);
    }
    if(faceID>=0){
        const auto uv=skin.uv[faceID];
        float s=256/nz;
        u0=uv[0]*256+128;v0=uv[1]*256+128;
        dudx=int(((uv[2]-uv[0])*vy-(uv[4]-uv[0])*uy)*s);
        dvdx=int(((uv[3]-uv[1])*vy-(uv[5]-uv[1])*uy)*s);
        dudy=int(((uv[4]-uv[0])*ux-(uv[2]-uv[0])*vx)*s);
        dvdy=int(((uv[5]-uv[1])*ux-(uv[3]-uv[1])*vx)*s);
    }
    for(int y=top;y<=bottom;y++){
        float py=y+.5f,l=9999,r=-9999;
        auto edge=[&](const Point& p,const Point& q){
            if((p.y<=py)==(q.y<=py))return;
            float x=p.x+(q.x-p.x)*((py-p.y)/(q.y-p.y));
            l=min(x,l);r=max(r,x);
        };
        edge(a,b);edge(b,c);edge(c,a);
        int x=max(left,int(l+.5f)),end=min(right+1,int(r+.5f));
        float z=a.z+(x+.5f-a.x)*dx+(py-a.y)*dy;
        if(!light&&color<=6){worldSpan(y,x,end,z,dx,color);continue;}
        if(faceID>=0&&x<end){
            int u=u0+int((x+.5f-a.x)*dudx+(py-a.y)*dudy);
            int v=v0+int((x+.5f-a.x)*dvdx+(py-a.y)*dvdy);
            for(;x<end;x++,z+=dx,u+=dudx,v+=dvdx)if(z>depth[y][x]){
                auto tex=skin.palette[skin.texel[clamp(v>>8,0,95)][clamp(u>>8,0,127)]];
                if(who>=0)tex=anatomy(who,faceID,tex);
                depth[y][x]=u16(z);screen[y][x]=tint(tex,brightness,edgeLight);
#ifndef __XTENSA__
                shaded++;
#endif
            }
            continue;
        }
        for(;x<end;x++,z+=dx)if(z>depth[y][x]){
            depth[y][x]=u16(min(z,65535.f));screen[y][x]=rgb;
#ifndef __XTENSA__
            shaded++;
#endif
        }
    }
}
void draw(int id,float pose,float x,float y,float zoom,float yaw,float pitch,int layer,float light=1,float roll=0){
    auto m=bank[id];
    pose=clamp(pose,0.f,float(m.frames-1));
    int k=int(pose);float t=pose-k;
    auto a=frame(id,k),b=t?frame(id,k+1):a;
    float sy=sinf(yaw),cy=cosf(yaw),sp=sinf(pitch),cp=cosf(pitch);
    float unit=zoom/4096.f,cr=cosf(roll),sr=sinf(roll);
    for(int i=0;i<m.n;i++){
        float u=a[i].x+t*(b[i].x-a[i].x),v=a[i].y+t*(b[i].y-a[i].y),w=a[i].z+t*(b[i].z-a[i].z);
        if(!id){
            w-=1.1f*4096;
            if(showMutation>=0){
                auto& d=mutation[showMutation][i];
                u+=d.x;v+=d.y;w+=d.z;
            }
        }
        float z=w*cy-u*sy;
        float sx=unit*(u*cy+w*sy),sy1=unit*(v*cp-z*sp);
        points[i]={x+sx*cr+sy1*sr,y+sx*sr-sy1*cr,layer+.65f*(v*sp+z*cp)};
    }
    numTris+=m.count;
    for(int i=0;i<m.count;i++){
        auto f=faceAt(id,i);
        u16 c=!id&&showMutation>=0?anatomy(showMutation,i,f.color):f.color;
        if(c||id)triangle(points[f.a],points[f.b],points[f.c],c,light,1,id?-1:i,showMutation);
    }
}
#include "world.inc"
void seated(const Camera& camera,int who,float pose,bool arms=false){
    auto& m=bank[0];int key=int(pose);
    float k=pose-key;
    auto a=frame(0,key),b=k?frame(0,key+1):a;
    float sign=who?-1.f:1.f;
    for(int i=0;i<m.n;i++){
        auto& d=mutation[who][i];
        float x=(a[i].x+k*(b[i].x-a[i].x)+d.x)/4096;
        float y=(a[i].y+k*(b[i].y-a[i].y)+d.y)/4096;
        float z=(a[i].z+k*(b[i].z-a[i].z)+d.z)/4096;
        if(arms&&(z<.92f||fabsf(x)<.75f)){points[i].z=-1;continue;}
        auto p=camera.project(sign*x,3.42f+y,(who?2.6f:-3.f)+sign*z);
        points[i]={p.x,p.y,depthScale*p.z/camera.f};
    }
    for(int i=0;i<m.count;i++){
        auto& t=faces[0][i];
        auto &p=points[t.a],&q=points[t.b],&r=points[t.c];
        if(arms&&min(p.z,min(q.z,r.z))<0)continue;
        if(max(p.y,max(q.y,r.y))<0||min(p.y,min(q.y,r.y))>=H)continue;
        auto color=anatomy(who,i,t.color);if(!color)continue;
        numTris++;
        triangle(p,q,r,color,who?.94f:1.01f,camera.f*8/depthScale,i,who);
    }
}
void tool(int id,int x,int y,int scale,float angle,float time=0){
    float pitch=.58f;
    if(id==6||id==9||id==8||id==7||id==14)pitch=1.18f;
    if(id==6)angle+=.9f;
    if(id==5||id==11)angle+=.7f;
    draw(id+4,time*(bank[id+4].frames-1),x,y,scale,angle,pitch,41000,1.45f);
}
