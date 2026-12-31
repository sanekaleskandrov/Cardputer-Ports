// 16x16 world chunks. The cache holds four by four chunks, each with four
// vertical sections. Value 15 refers to the edit table (extended materials).
alignas(4) u8 vox[64*64*32],skyHeight[64*64];
u16 editIndex[8192];
int originX,originZ,originY;
struct Chunk {int x,y,z;bool ready;};
Chunk chunks[16];
int pendingChunks,chunkLoads;
bool lightDirty=true;
inline Chunk& chunkAt(int x,int z){return chunks[((x&48)>>4)|(z&48)>>2];}
struct Point {int x,y,z;};
struct Vec {float x,y,z;};
inline bool inside(int x,int y,int z){return unsigned(x)<256 && unsigned(z)<256 && unsigned(y)<128;}
inline bool resident(int x,int y,int z){
    const auto& c=chunkAt(x,z);
    return c.ready && c.x==(x&~15) && c.z==(z&~15) && unsigned(y-c.y)<64;
}
inline unsigned keyOf(int x,int y,int z){return x|(z<<8)|(y<<16);}
inline int column(int x,int z){return ((z&63)<<6)|(x&63);}
inline int address(int x,int y,int z){return (column(x,z)<<6)|(y&63);}
inline unsigned raw(int a){return (vox[a>>1]>>((a&1)*4))&15;}
inline void put(int a,int block){
    int shift=(a&1)*4;
    vox[a>>1]=(vox[a>>1]&~(15<<shift))|(min(block,15)<<shift);
}
int bucket(unsigned key){
    int b=scramble(key)&8191;
    while(editIndex[b] && (edits[editIndex[b]-1]&0xffffff)!=key)b=(b+1)&8191;
    return b;
}
inline int material(int a,int x,int y,int z){
    int v=raw(a);
    if(v<15)return v;
    auto entry=editIndex[bucket(keyOf(x,y,z))];
    return entry?int(edits[entry-1]>>24):Air;
}
int block(int x,int y,int z){
    if(y>=128)return Air;
    if(!inside(x,y,z))return Bedrock;
    if(!resident(x,y,z))return Air;
    return material(address(x,y,z),x,y,z);
}
bool plant(int b){return b==BlueFlower || b==Flower || b==Torch || b==Reed;}
bool liquid(int b){return b==Water || b==Lava;}
bool solid(int b){return b!=Air && !liquid(b) && !plant(b);}
unsigned hash2(int x,int z,unsigned salt=0){
    return scramble((unsigned(x)*0x9e3779b9u+unsigned(z)*0x7f4a7c15u)^(p.seed+salt));
}
float noise(int x,int z,int size,unsigned salt){
    int ix=x/size,iz=z/size;
    float fx=(x%size)/float(size),fz=(z%size)/float(size);
    fx=fx*fx*(3-2*fx);fz=fz*fz*(3-2*fz);
    auto value=[&](int a,int b){return float(hash2(a,b,salt)&65535)*(2.f/65535)-1;};
    return lerp(lerp(value(ix,iz),value(ix+1,iz),fx),lerp(value(ix,iz+1),value(ix+1,iz+1),fx),fz);
}
int terrain(int x,int z){
    float broad=noise(x,z,48,1),hills=noise(x,z,17,12),small=noise(x,z,6,9);
    float h=32+broad*10+hills*5+small*1.6f+max(0.f,broad)*max(0.f,hills)*14;
    // A grassy start on the bank, with space to gather wood on every seed.
    float dx=x-128,dz=z-128,d2=dx*dx+dz*dz;
    float spawn=32+small*.72f+clamp((-dx-4)*.36f,0.f,6.f)+max(0.f,dz-9)*.26f;
    spawn-=clamp(7.f-(sq(dx-13)+sq((dz-7)*.67f))*.105f,0.f,7.f);
    if(d2<25)spawn=32;
    return clamp(int(lerp(spawn,h,clamp((d2-180)/480,0.f,1.f))+.45f),5,57);
}
void generateColumn(int x,int z,int low){
    int c=column(x,z);auto bytes=vox+c*32;
    memset(bytes,0,32);skyHeight[c]=0;
    if(!inside(x,0,z))return;
    int h=terrain(x,z),base=c*64;
    unsigned s=hash2(x,z,250);
    bool shore=h<=waterline+1;
    int tunnel=abs(noise(x,z,18,119))<.145f?12+int(noise(x,z,13,71)*7):-10;
    auto set=[&](int y,int b){if(unsigned(y-low)<64)put(base+(y&63),b);};
    for(int y=low;y<=max(waterline,h);y++){
        int b=Stone;
        if(y==0)b=Bedrock;
        else if(y>h)b=Water;
        else if(y>=h-3)b=shore?Sand:y==h?Grass:Dirt;
        else{
            auto k=scramble(s+y*127u);
            if((k&63)==0)b=CoalOre;
            else if(y<26 && k%111==0)b=IronOre;
            else if(y<13 && k%211==0)b=DiamondOre;
            // Connected, winding underground galleries.
            if(abs(y-tunnel)<3)b=Air;
        }
        set(y,b);
    }
    if(!shore && (s&15)==0 && sq(x-128)+sq(z-128)>9)set(h+1,(s&128)?Flower:BlueFlower);
    skyHeight[c]=max(h,waterline);
}
void foliage(int x,int z,int left,int top,int right,int bottom){
    bool first=x==128 && z==132;
    if(!first && (sq(x-128)+sq(z-128)<50 || hash2(x,z,501)%59))return;
    if(x<2 || x>253 || z<2 || z>253)return;
    int h=terrain(x,z);if(h<=waterline+1)return;
    int crown=h+(first?6:4+int(hash2(x,z,734)%3));
    auto add=[&](int xx,int y,int zz,int b){
        if(xx<left||xx>=right||zz<top||zz>=bottom||!resident(xx,y,zz))return;
        int a=address(xx,y,zz);int old=raw(a);
        if(old==Air || plant(old) || (old==Leaves && b==Log))put(a,b);
    };
    for(int y=h+1;y<=crown;y++)add(x,y,z,Log);
    for(int y=crown-2;y<=crown+1;y++){
        int r=y<crown?2:1;
        for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++){
            if(abs(i)==r && abs(j)==r && (y==crown+1 || (hash2(x+i,z+j,y)&1)))continue;
            add(x+i,y,z+j,Leaves);
        }
    }
}
void updateHeight(int x,int z){
    int c=column(x,z),base=chunkAt(x,z).y,y=base+63;
    while(y>base && !raw(c*64+(y&63)))y--;
    skyHeight[c]=y;
}
void loadChunk(int x0,int z0){
    chunkAt(x0,z0)={x0,originY,z0,true};
    int x1=x0+16,z1=z0+16;
    chunkLoads++;lightDirty=true;
    for(int z=z0;z<z1;z++){
        for(int x=x0;x<x1;x++)generateColumn(x,z,originY);
        sound_pump();
    }
    // Sample the neighbouring roots as well so canopies never depend on load order.
    for(int z=z0-2;z<z1+2;z++)for(int x=x0-2;x<x1+2;x++)foliage(x,z,x0,z0,x1,z1);
    for(unsigned i=0;i<p.edits;i++){
        auto e=edits[i];int x=e&255,z=(e>>8)&255,y=(e>>16)&255;
        if(x>=x0 && x<x1 && z>=z0 && z<z1 && resident(x,y,z))put(address(x,y,z),e>>24);
    }
    for(int z=z0;z<z1;z++)for(int x=x0;x<x1;x++)updateHeight(x,z);
}
void streamWorld(bool reload=false){
    // Prefetch at the midpoint, before reaching the next chunk boundary.
    int nx=clamp(((int(p.x)+8)&~15)-32,0,192);
    int nz=clamp(((int(p.z)+8)&~15)-32,0,192);
    int ny=clamp(((int(p.y)+8)&~15)-32,0,64);
    if(!reload && !pendingChunks && nx==originX && nz==originZ && ny==originY)return;
    bool jump=reload || abs(nx-originX)>16 || abs(nz-originZ)>16 || abs(ny-originY)>16;
    if(reload)for(auto& c:chunks)c.ready=false;
    originX=nx;originY=ny;originZ=nz;
    // Drain the nearest requests first. A normal crossing loads just one
    // chunk per simulation substep. Teleports need a full working set now.
    for(int budget=jump?16:1;budget>0;budget--){
        int best=100000,bx=0,bz=0;pendingChunks=0;
        for(int z=nz;z<nz+64;z+=16)for(int x=nx;x<nx+64;x+=16){
            auto& c=chunkAt(x,z);
            if(c.ready && c.x==x && c.z==z && c.y==ny)continue;
            pendingChunks++;
            int dx=x+8-int(p.x),dz=z+8-int(p.z),d=dx*dx+dz*dz;
            if(d<best){best=d;bx=x;bz=z;}
        }
        if(!pendingChunks)return;
        loadChunk(bx,bz);pendingChunks--;
    }
}
bool emits(int b){return b==Torch || b==Lava || b==Glow;}
bool change(int x,int y,int z,int b){
    if(!inside(x,y,z)||!resident(x,y,z)||y==0)return false;
    int old=block(x,y,z);
    if(old==b)return false;
    if(emits(old)||emits(b))lightDirty=true;
    auto key=keyOf(x,y,z);auto& i=editIndex[bucket(key)];
    if(!i){
        if(p.edits==editMax){notify("World edit limit reached");return false;}
        i=++p.edits;
    }
    edits[i-1]=key|(unsigned(b)<<24);
    put(address(x,y,z),b);updateHeight(x,z);
    return true;
}
int surface(int x,int z){
    int y=skyHeight[column(x,z)];
    while(y>chunkAt(x,z).y && !solid(block(x,y,z)))y--;
    return y+1;
}
bool fits(float x,float y,float z,float radius,float height){
    if(x<radius || x>256-radius || z<radius || z>256-radius || y<1 || y+height>=128)return false;
    for(int i=int(x-radius);i<=int(x+radius);i++)for(int j=int(z-radius);j<=int(z+radius);j++)
        for(int k=int(y);k<=int(y+height);k++)if(solid(block(i,k,j)))return false;
    return true;
}
struct Hit {int x,y,z,axis,step,b;float t;};
Vec eye,front,right,up;
void camera(){
    float sy=sinf(p.yaw),cy=cosf(p.yaw),sp=sinf(p.pitch),cp=cosf(p.pitch);
    front={sy*cp,sp,cy*cp};right={cy,0,-sy};up={-sy*sp,cp,-cy*sp};
    eye={p.x,p.y+1.62f,p.z};
}
Hit target;
Hit trace(Vec v,float limit,bool fluids=false){
    int x=int(eye.x),y=int(eye.y),z=int(eye.z);
    int sx=v.x<0?-1:1,sy=v.y<0?-1:1,sz=v.z<0?-1:1;
    float ax=1/max(.00001f,fabsf(v.x)),ay=1/max(.00001f,fabsf(v.y)),az=1/max(.00001f,fabsf(v.z));
    float tx=fabsf(x+(sx>0)-eye.x)*ax,ty=fabsf(y+(sy>0)-eye.y)*ay,tz=fabsf(z+(sz>0)-eye.z)*az;
    for(;;){
        float t;int axis,step;
        if(tx<ty && tx<tz){t=tx;tx+=ax;x+=sx;axis=0;step=sx;}
        else if(ty<tz){t=ty;ty+=ay;y+=sy;axis=1;step=sy;}
        else {t=tz;tz+=az;z+=sz;axis=2;step=sz;}
        if(t>limit||!inside(x,y,z))return {0,0,0,0,0,Air,limit};
        int b=block(x,y,z);
        if(b && (fluids||!liquid(b)))return {x,y,z,axis,step,b,t};
    }
}
