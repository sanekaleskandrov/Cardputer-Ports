// Software renderer. Every visible object is drawn from indexed 3D geometry.
namespace world {
constexpr int W=240,H=135;
constexpr float nearPlane=.28f, pi=3.14159265f;
struct Compressed { u8 x,y,z,u,v,light; };
struct Surface { u16 nv,nt,mat,glass; Vec lo,step; };
struct Group {u16 count,pad;};
struct Vertex {float x,y,z,u,v,l;};
static_assert(sizeof(Surface)==32 && sizeof(Compressed)==6);
const Group* models[43];
const u8* textures[64];
Vertex scratch[304];
Camera view,origin;
Vec right,up,forward;
int active=-1;
float motion=0;
const u8* texels;
int mask,bits;
int highlight,ambient;
int vignetteMask;
bool redShell,shellSurface;
unsigned faces;
#include "counter.inc"

const u8* next(const Surface* s){
    unsigned size=sizeof(Surface)+s->nv*6+s->nt*(s->nv>256?6:3);
    return reinterpret_cast<const u8*>(s)+((size+3)&~3u);
}
bool index(size_t length){
    if(length<=offsetof(Assets,bank)) return false;
    const u8* limit=art.bank+length-offsetof(Assets,bank);
    unsigned offset=0;
    int total=0;
    for(;total<64 && art.bits[total]!=255;total++){
        if(art.bits[total]>7 || offset>=sizeof art.bank) return false;
        textures[total]=art.bank+offset;
        offset+=1u<<(2*art.bits[total]);
    }
    if(offset>sizeof art.bank || offset>length- offsetof(Assets,bank)) return false;
    const u8* p=art.bank+((offset+3)&~3u);
    for(auto& model:models){
        if(p+4>limit) return false;
        model=reinterpret_cast<const Group*>(p);p+=4;
        for(int i=0;i<model->count;i++){
            if(p+sizeof(Surface)>limit) return false;
            auto s=reinterpret_cast<const Surface*>(p);
            if(!s->nv || s->nv>304 || s->mat>=total) return false;
            if(s->glass && (s->glass>2 || s->nv>64))return false;
            auto indices=p+sizeof(Surface)+6*s->nv;
            auto after=next(s);
            if(after>limit) return false;
            for(int k=0;k<3*s->nt;k++){
                int idx=s->nv>256?reinterpret_cast<const u16*>(indices)[k]:indices[k];
                if(idx>=s->nv) return false;
            }
            p=after;
        }
    }
    return p==limit;
}
float ease(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
struct Transform {
    Vec pos={0,0,0},x={1,0,0},y={0,1,0},z={0,0,1};
    Vec point(Vec v)const{return pos+x*v.x+y*v.y+z*v.z;}
};
struct Frame {Transform joint[10];float fov;u8 pad[28];};
static_assert(sizeof(Frame)==512);
struct Skin {u8 xyz[480][3];Transform hands[2];};
static_assert(sizeof(Skin)==1536);
FILE *anim,*actors;
Skin skin;
int currentBank=-1;
constexpr int graphicsAt=74000,labelsAt=138000;
static_assert(graphicsAt+ui::artSize<=labelsAt && labelsAt+24*1024<=sizeof art.bank);
unsigned bankChanges=0;
Frame pose,secondary;
const Transform identity{};
bool bank(int id){
    const char* paths[]={DATA_DIR "WORLD.BIN",DATA_DIR "CLUB.BIN",DATA_DIR "FRONT.BIN",DATA_DIR "SKY.BIN"};
    FILE* f=fopen(paths[id],"rb");
    size_t size=f?fread(&art,1,sizeof art,f):0;
    if(f)fclose(f);
    if(!size || memcmp(art.magic,"BRM2",4) || !index(size)){
        error="BAD MODEL BANK";return false;
    }
    if(id==2){
        f=fopen(DATA_DIR "UI.BIN","rb");
        bool ok=size<=offsetof(Assets,bank)+graphicsAt && f && fread(art.bank+graphicsAt,1,ui::artSize,f)==ui::artSize;
        if(f)fclose(f);
        if(!ok){error="BAD UI.BIN";return false;}
    }
    active=-1;currentBank=id;++bankChanges;
    return true;
}
bool readFrame(Frame& out,motion::Clip clip,float t){
    unsigned k=unsigned(std::clamp(t/clip.duration,0.f,1.f)*(clip.count-1)+.5f);
    unsigned sector=clip.first+k;
    if(!anim || !clip.count || fseek(anim,sector*512,SEEK_SET) || fread(&out,1,512,anim)!=512){
        error="BAD MOTION.BIN";return false;
    }
    return true;
}
void fromCamera(Transform m){
    view.eye=m.pos;right=m.x;up=m.y;forward=m.z*(-1);
    view.focal=art.sockets[0].focal;
    view.pitch=asinf(std::clamp(forward.y,-1.f,1.f));
    view.yaw=atan2f(forward.z,forward.x);
    active=-2;
}
int socket(){
    switch(state){
    case Human:return inspect?1:inspectHealth?6:0;
    case Deal:return 2;
    case Loading:return age<.35f?2:1;
    case Think:case Raise:case Aim:case RoundWon:case Lose:return 1;
    case Release:return isDealer()?0:1;
    case Defib:case Counter:return 6;
    case Supply:case Withdraw:return 8;
    case Result:return 1;
    case Bag:return slot<4?3:4;
    case Steal:return 5;
    case ShowItem:return isDealer() || shown==Cuffs?1:0;
    case DoubleOffer:case OfferPress:return 10;
    case Case:case Payout:case OpenLid:return 7;
    case Sign:case Signed:case BloodForm:case Continue:return 8;
    case Unhook:return 0;
    case Pass:case LocalWin:return 0;
    default:return 9;
    }
}
void camera(){
    int goal=socket();
    Camera dest=goal==10?Camera{{-1.78f,2.75f,6.11f},-.468f,1.565f,105}:art.sockets[goal];
    if(goal==1 && (isDealer() || inspect) && state!=RoundWon && state!=Lose){
        dest.focal=155;dest.pitch=-.173f;
    }
    if(goal==6)dest={{-2.36f,1.43f,6.70f},-.456f,1.326f,154};
    if(state==Bag && zoomItem){
        Item it=game.p[actor].bag[slot];
        Vec at=art.grid[slot];
        float yaw=it==Beer?2.45f:it==Saw || it==Smoke?-.22f:-1.38f;
        float pitch=it==Beer?-.48f:-1.24f;
        at.y+=it==Beer?1.48f:.46f;
        Vec dir={cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch)};
        dest={at-dir*4,pitch,yaw,it==Beer?103.f:it==Smoke?126.f:150.f};
        goal=11+slot;
    }
    if(state==Defib){
        dest={{-2.2f,2.88f,3.43f},-.338f,1.49f,128};
        float mix=ease(min(age-3.f,6.f-age)*2.1f);
        dest.eye=dest.eye+(Vec{-4.53f,.599f,9.35f}-dest.eye)*mix;
        dest.pitch+=.33f*mix;dest.yaw+=.081f*mix;dest.focal+=36*mix;
    }
    if(state==Loading && goal==1){dest.focal=162;dest.pitch=-.21f;}
    if(goal==7)dest.pitch=-.53f;
    if(active!=goal){
        motion=active==-1?1:0;
        origin=view;
        active=goal;
    }
    if(!paused)motion+=frameDt*(fast?5.f:2.6f);
    float k=ease(motion);
    view.eye=origin.eye+(dest.eye-origin.eye)*k;
    view.pitch=origin.pitch+(dest.pitch-origin.pitch)*k;
    view.yaw=origin.yaw+(dest.yaw-origin.yaw)*k;
    view.focal=origin.focal+(dest.focal-origin.focal)*k;
    float shake=state==Result && liveShot?max(0.f,.3f-age):0;
    float yaw=view.yaw+.005f*sinf(clockTime*1.6f)+shake*.13f*sinf(clockTime*120);
    float pitch=view.pitch+.005f*cosf(clockTime*1.9f)+shake*.17f*cosf(clockTime*90);
    float c=cosf(yaw),s=sinf(yaw),p=cosf(pitch),q=sinf(pitch);
    right={-s,0,c};up={-c*q,p,-s*q};forward={c*p,q,s*p};
}
Vec local(Vec p){return {right.dot(p),-up.dot(p),forward.dot(p)};}
Vertex project(Vertex a){
    float iz=1/a.z;
    return {120+a.x*(view.focal*iz),67.5f+a.y*(view.focal*iz),16000*iz,a.u*iz,a.v*iz,a.l};
}
struct Edge{
    float x,z,u,v,l;
    void add(Edge b){x+=b.x;z+=b.z;u+=b.u;v+=b.v;l+=b.l;}
};
Edge slope(Vertex a,Vertex b){
    float r=1/max(.00001f,b.y-a.y);
    return {(b.x-a.x)*r,(b.z-a.z)*r,(b.u-a.u)*r,(b.v-a.v)*r,(b.l-a.l)*r};
}
Edge at(Vertex a,Edge d,float y){
    float t=y-a.y;
    return {a.x+t*d.x,a.z+t*d.z,a.u+t*d.u,a.v+t*d.v,a.l+t*d.l};
}
inline int ceilInt(float x){int i=int(x);return i+(x>i);}
void raster(Vertex a,Vertex b,Vertex c){
    if((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)<.09f)return;
    if(a.y>b.y)std::swap(a,b);
    if(b.y>c.y)std::swap(b,c);
    if(a.y>b.y)std::swap(a,b);
    if(c.y<=0 || a.y>=H || c.y-a.y<.08f)return;
    faces++;
    Edge along=slope(a,c);
    for(int h=0;h<2;h++){
        Vertex p=h?b:a,q=h?c:b;
        int top=max(0,ceilInt(p.y)),end=min(H,ceilInt(q.y));
        if(top>=end)continue;
        Edge side=slope(p,q),l=at(a,along,top),r=at(p,side,top);
        for(int y=top;y<end;y++,l.add(along),r.add(side)){
            Edge left=l,rt=r;
            if(left.x>rt.x)std::swap(left,rt);
            int x=max(0,ceilInt(left.x)),endX=min(W,ceilInt(rt.x));
            if(x>=endX) continue;
            float inv=1/max(.00001f,rt.x-left.x);
            float dz=(rt.z-left.z)*inv,du=(rt.u-left.u)*inv,dv=(rt.v-left.v)*inv,dl=(rt.l-left.l)*inv;
            float off=x-left.x;
            float z=left.z+off*dz,u=left.u+off*du,v=left.v+off*dv,light=left.l+off*dl;
            // Elliptical falloff in palette space. Keep the centre lit and
            // dither shade transitions on the felt without another screen pass.
            int row=3*(y-64)*(y-64);
            for(;x<endX;x++,z+=dz,u+=du,v+=dv,light+=dl){
                if(int(z)<=depth[y][x])continue;
                float k=16000.f/z;
                if(glassSurface==2){
                    int row=std::clamp(int(v*k),0,49),col=std::clamp(int(u*k),0,199);
                    bool lit=row<consoleLines*10 && (dial::console[row*25+col/8]&(128>>(col&7)));
                    screen[y][x]=flip(phosphor[lit?3:0]);
                    depth[y][x]=u16(z);
                    continue;
                }
                int pixel=(int(u*k)&mask)+((int(v*k)&mask)<<bits);
                if(glassSurface){
                    screen[y][x]=flip(phosphor[texels[min(pixel,glassWidth*glassHeight-1)]]);
                    depth[y][x]=u16(z);
                    continue;
                }
                int shade=std::clamp(int(light)+highlight,0,31);
                int radius=(x-120)*(x-120)+row;
                int dither=(((x^y)&1)*2+(y&1))*8192;
                shade-=(shade*(radius&vignetteMask)+dither)>>15;
                u16 col=art.colors[shade][texels[pixel]];
                if(shellSurface && highContrast && (flip(col)&31)>(flip(col)>>11))
                    col=flip(redShell?0xffff:0x528a);
                else if(redShell){
                    u16 rgb=flip(col);
                    if((rgb&31)>(rgb>>11)) col=flip((rgb<<11)|((rgb&2016)>>1&2016)|(rgb>>11));
                }
                screen[y][x]=col;
                depth[y][x]=u16(z);
            }
        }
    }
}
void clip(Vertex a,Vertex b,Vertex c){
    Vertex out[4],prev=c;
    int n=0;
    for(Vertex p:{a,b,c}){
        if((p.z>=nearPlane)!=(prev.z>=nearPlane)){
            float k=(nearPlane-prev.z)/(p.z-prev.z);
            out[n++]=project({prev.x+(p.x-prev.x)*k,prev.y+(p.y-prev.y)*k,nearPlane,
                prev.u+(p.u-prev.u)*k,prev.v+(p.v-prev.v)*k,prev.l+(p.l-prev.l)*k});
        }
        if(p.z>=nearPlane)out[n++]=project(p);
        prev=p;
    }
    for(int i=2;i<n;i++)raster(out[0],out[i-1],out[i]);
}
template<class Index>
void drawFaces(const Index* ix,int count,bool clipped){
#ifdef __XTENSA__
    // Keep the queued I2S block moving during long frames as well as SD reads.
    sound_pump();
#endif
    for(int i=0;i<count;i++,ix+=3){
        Vertex a=scratch[ix[0]],b=scratch[ix[1]],c=scratch[ix[2]];
        if(clipped){
            if(a.z>=nearPlane || b.z>=nearPlane || c.z>=nearPlane) clip(a,b,c);
        }else if(!((a.x<0&&b.x<0&&c.x<0)||(a.x>=W&&b.x>=W&&c.x>=W))) raster(a,b,c);
    }
}
struct Pose {
    Vec pos={0,0,0};
    float yaw=0,roll=0,pitch=0,scale=1;
};
void mesh(int id,const Transform& m,int boost=0,int only=-1,bool skinned=false){
    shellSurface=currentBank==0 && id==8;
    const auto* model=models[id];
    const auto* p=reinterpret_cast<const u8*>(model+1);
    Vec base=local(m.pos-view.eye);
    Vec dx=local(m.x),dy=local(m.y),dz=local(m.z);
    float scale=sqrtf(max(dx.dot(dx),max(dy.dot(dy),dz.dot(dz))));
    highlight=boost+ambient;
    bool backroom=currentBank==0 && id==7;
    if(backroom){
        // Walls, floor and ceiling stay black except during a muzzle flash.
        highlight-=6;
    }else if(currentBank==0){
        if(id==11)highlight-=4;
        else if(id<=1)highlight-=2;
        else if(id==3 || id==4 || id==5 || id==27)highlight-=(state==Aim || state==Raise || state==Result)?2:3;
        else if(!shellSurface)highlight-=1;
    }else if(currentBank==1){
        highlight-=(id==0 || id==4)?3:1;
    }
    for(int j=0;j<model->count;j++){
        auto* surf=reinterpret_cast<const Surface*>(p);
        p=next(surf);
        // Subsequent room surfaces are cables, lamps and speakers.
        if(backroom && j==3)highlight+=3;
        if(only>=0 && j!=only)continue;
        Vec extent=surf->step*255;
        Vec start=base+dx*surf->lo.x+dy*surf->lo.y+dz*surf->lo.z;
        Vec mid=start+(dx*extent.x+dy*extent.y+dz*extent.z)*.5f;
        float radius=(extent.x+extent.y+extent.z)*scale*.5f;
        if(mid.z+radius<nearPlane || (fabsf(mid.x)-radius)*view.focal>(mid.z+radius)*120 ||
           (fabsf(mid.y)-radius)*view.focal>(mid.z+radius)*68)continue;
        Vec x=dx*surf->step.x,y=dy*surf->step.y,z=dz*surf->step.z;
        bits=art.bits[surf->mat];mask=(1<<bits)-1;
        texels=textures[surf->mat];
        glassSurface=surf->glass;
        if(glassSurface==1){display();bits=7;mask=127;}
        if(glassSurface==2)consoleLines=state==Defib?std::clamp(int((age-4.1f)*9),0,5):5;
        auto* v=reinterpret_cast<const Compressed*>(surf+1);
        bool clipped=mid.z-radius<nearPlane;
        float size=(mask+.999f)/255,height=glassSurface?(glassHeight-.001f)/255:size;
        if(glassSurface==2){size=199.999f/255;height=49.999f/255;}
        for(int i=0;i<surf->nv;i++,v++){
            Vec a;
            if(skinned){
                unsigned index=v->x+256u*v->y;
                if(index>=480){error="BAD SKIN INDEX";return;}
                auto xyz=skin.xyz[index];
                a=start+x*xyz[0]+y*xyz[1]+z*xyz[2];
            }else a=start+x*v->x+y*v->y+z*v->z;
            Vertex b={a.x,a.y,a.z,v->u*size,v->v*height,v->light*.125f};
            scratch[i]=clipped?b:project(b);
        }
        if(surf->nv<=256)drawFaces(reinterpret_cast<const u8*>(v),surf->nt,clipped);
        else drawFaces(reinterpret_cast<const u16*>(v),surf->nt,clipped);
    }
}
void character(bool revival){
    float time=clockTime-11.5f*int(clockTime/11.5f);
    int k=revival?346+min(105,int(105*age/3.47f)):min(345,int(time*30));
    if(fseek(actors,k*1536,SEEK_SET) || fread(&skin,1,sizeof skin,actors)!=sizeof skin){
        error="BAD ACTORS.BIN";return;
    }
    mesh(revival?8:6,identity,revival?0:3,-1,true);
    if(revival)for(int i=0;i<2;i++)mesh(9+i,skin.hands[i],5);
    else mesh(15,skin.hands[0],3);
}
void draw(int id,Pose pose={},int boost=0){
    float c=cosf(pose.yaw),s=sinf(pose.yaw),r=cosf(pose.roll),u=sinf(pose.roll);
    float t=cosf(pose.pitch),w=sinf(pose.pitch);
    mesh(id,{pose.pos,Vec{t*c,w,t*s}*pose.scale,Vec{-w*c*r-s*u,t*r,-w*s*r+c*u}*pose.scale,
        Vec{w*c*u-s*r,-t*u,w*s*u+c*r}*pose.scale},boost);
}
void marker(Vec pos,int radius,u16 color){
    Vec p=local(pos-view.eye);
    if(p.z<=nearPlane)return;
    int x=int(120+p.x*view.focal/p.z),y=int(67.5f+p.y*view.focal/p.z);
    for(int sign:{-1,1}){
        int i=x+sign*radius;
        rect(i,y-5,1,11,color);
        rect(i-(sign>0?3:0),y-5,4,1,color);
        rect(i-(sign>0?3:0),y+5,4,1,color);
    }
}
void props(){
    bool local=game.mode==Local;
    int owner=local?actor:0,enemy=local?other:1;
    float height=state==RoundWon?curve(motion::lower,age):state==Supply?curve(motion::lift,age):
                 state==Lose?curve(motion::clearItems,age):1;
    for(int i=0;i<16;i++){
        Item it=game.p[i<8?owner:enemy].bag[i&7];
        if(!it || (state==Supply && i<8 && (newItems&(1u<<i)))) continue;
        Vec pos=art.grid[i];
        bool focus=(i<8?state==Bag:state==Steal) && slot==(i&7);
        pos.y+=.04f+(focus?.23f:0)-4.14f*(1-height);
        draw(11+it,{pos,i<8?0.f:pi},focus?6:0);
    }
    if((state==Bag && !zoomItem) || state==Steal){
        Vec pos=art.grid[slot+(state==Steal?8:0)];
        marker(pos+Vec{0,.5f,0},15,glow(curve(motion::grid,age,true)));
    }
}
void gun(bool animated,bool grip){
    Transform body={{-1.74f,-.34f,-.04f}},pump=body;
    if(animated){body=pose.joint[4];pump=pose.joint[5];}
    if(state==Result && liveShot){
        float kick=max(0.f,1-age*4);
        body.pos.y+=kick*.55f;pump.pos.y+=kick*.55f;
    }
    bool cut=state==Raise||state==Result?cutBarrel:game.saw;
    if(state==ShowItem && shown==Saw && age<(isDealer()?2.f:1.9f))cut=false;
    int light=grip?6:1;
    mesh(3,body,light);mesh(27,pump,light,0);
    if(!cut)mesh(4,body,light);
    if(grip){
        bool inserting=state==Loading && age>.85f && timer>1.4f;
        mesh(5,inserting?pose.joint[8]:body,4);
        mesh(27,pump,4,1);
        if(inserting)mesh(8,pose.joint[6],4);
    }
}
void outside(){
    motion::Clip c=motion::bath;
    float t=age;
    if(state==Walk || state==Lobby){c=motion::exitBath;if(state==Lobby)t=c.duration;}
    else if(state==Door)c=motion::enterClub;
    else if(state==Drive)c=motion::car;
    else if(state==CRT)c=motion::crt;
    else if(state==CheckPills)c=motion::pills;
    else if(state==Revival)c=motion::revive;
    else t-=10*int(t/10);
    if(!readFrame(pose,c,t))return;
    fromCamera(pose.joint[0]);
    if(state==Drive){
        view.focal=117;
        draw(13,{{motion::streetStart+197.77f*curve(motion::street,age,true),0,0}},2);
        draw(3,{},max(0,8-int(2*fabsf(pose.joint[1].pos.x-view.eye.x))));return;
    }
    if(state==Revival)character(true);
    if((state==Walk && age>.85f && age<2.1f)||(state==Door && age>2.95f && age<4.2f))mesh(2,pose.joint[3]);
    if(view.eye.x<-118){
        mesh(4,pose.joint[1]);mesh(12,pose.joint[4],int(6*curve(motion::bottle,age,true)));
        Transform flesh={{-162.5f,3.1f,-15.5f}};
        flesh.y.y+=1.79f*curve(motion::flesh,clockTime,true);
        mesh(14,flesh);
        draw(11);draw(0);
    }
    if(view.eye.x>-145){
        mesh(5,pose.joint[2]);if(game.mode!=Double)character(false);draw(1);draw(7);
    }
}
void boxes(){
    if(!readFrame(pose,state==Supply?motion::supply:motion::closeBoxes,age))return;
    if(state==Supply && age<.68f)return;
    for(int i=0;i<2;i++){
        for(int part=0;part<9;part++)mesh(10,pose.joint[2*i+(part>=5)],2,part);
    }
    if(state==Supply && age>1.35f){
        Vec p=pose.joint[0].pos+Vec{0,1.36f+ease((age-1.35f)*2)*.75f,0};
        draw(11+game.p[0].bag[supplySlot],{p,pi*.5f+.18f*sinf(clockTime)},4);
    }
}
void cash(){
    bool open=state==OpenLid;
    if(!readFrame(pose,open?motion::openCase:motion::arrive,open?5.5f+age:age))return;
    for(int i=0;i<4;i++){
        if(!open && i>=2 && (caseBits&(1<<(i-2))) && age>=4){
            if(!readFrame(secondary,motion::openCase,4.5f+min(.4f,age-latchAge[i-2])))return;
            mesh(22+i,secondary.joint[i],5);
        }else mesh(22+i,pose.joint[i],i>=2?4:1);
    }
}
Transform matrix(const float* raw){Transform m;memcpy(&m,raw,sizeof m);return m;}
void waterfall(){
    if(state==Intro && age<6.5f)return;
    if(state==Credits)return;
    fromCamera(matrix(motion::menuMatrix0));view.focal=motion::menuFocal;
    float cycle=clockTime/motion::fallPeriod;
    float drop=(cycle-int(cycle))*motion::fallDistance;
    for(int layer=0;layer<2;layer++){
        Transform m=matrix(layer?motion::menuMatrix2:motion::menuMatrix1);
        m.pos.y+=drop;
        for(int i=0;i<3;i++)mesh(i,m,layer?-5:-2);
    }
}
void sky(){
    bool fly=state==Flight;
    float t=age;
    auto clip=fly?motion::skyFly:motion::skyPan;
    if(!fly && t>10.8f){
        clip=motion::skyIdle;t-=10.8f;t-=int(t/clip.duration)*clip.duration;
    }
    if(!readFrame(pose,clip,t))return;
    auto j=pose.joint;
    fromCamera(j[0]);
    rect(0,0,W,H,0xe6b8);
    mesh(0,j[1]);mesh(1,j[2]);draw(2);mesh(3,j[3]);mesh(3,j[4]);
    if(!fly && age<5.5f)for(int i=0;i<9;i++){
        Transform m=matrix(motion::birds[i]);
        m.pos=j[5].point(m.pos);
        m.x=m.x*.65f;m.z=m.z*.65f;m.y=m.y*.65f;
        mesh(4,m);
        m.y={0,.09f*sinf(age*6+i),.16f};
        mesh(5,m);m.y.y*=-1;mesh(6,m);
    }
}
void typewriter(){
    auto& j=pose.joint;
    const Transform& base=j[7];
    bool printing=state==Signed;
    float time=printing?age-printTime():age;
    mesh(26,j[6],1);
    if(printing && time>1.3f)return;
    mesh(39,base,3,0);
    mesh(39,base,0,1);
    bool open=printing?time<.25f:time>=2.12f;
    auto labelAt=[&](Vec world,const char* s,u16 color,int offset=0){
        Vec p=local(world-view.eye);
        if(p.z<=nearPlane)return;
        int x=int(120.5f+p.x*view.focal/p.z);
        int y=int(68+p.y*view.focal/p.z);
        text(x-int(strlen(s))*3,y-3+offset,s,color);
    };
    if(open){
        for(int k=0;k<31;k++){
            char symbol=keypad[k];
            if(k==3 || k==11)continue;
            bool wide=k==2 || k==10;
            bool active=symbol==keypad[machineKey];
            bool held=active && clockTime-keyTime<.14f;
            Transform key=base;
            key.pos=base.point({-6.18f+1.863f*(k/4),held?-.44f:active?.18f:0.f,
                                -9.64f-1.863f*((k%4)+(wide?.5f:0.f))});
            if(wide)key.z=key.z*2.15f;
            mesh(39,key,active?9:0,2);
            Vec center=key.point({0,1.53f,0});
            char glyph[]={symbol,0};
            if(active){
                Vec p=local(center-view.eye);
                if(p.z>nearPlane){
                    int x=int(120.5f+p.x*view.focal/p.z);
                    int y=int(68+p.y*view.focal/p.z);
                    int w=wide?12:5;
                    rect(x-w,y-5,2*w,10,held?red:amber);
                }
            }
            if(k==7){
                Vec p=local(center-view.eye);
                if(p.z>nearPlane){
                    int x=int(120.5f+p.x*view.focal/p.z),y=int(68+p.y*view.focal/p.z);
                    rect(x+2,y-3,1,5,0);rect(x-3,y+1,6,1,0);
                    for(int i=1;i<=2;i++){
                        rect(x-3+i,y+1-i,1,1,0);
                        rect(x-3+i,y+1+i,1,1,0);
                    }
                }
            }else labelAt(center,symbol=='<'?"DEL":k==10?"OK":glyph,held?paper:0,held?1:0);
        }
        int length=strlen(name);
        for(int i=0;i<6;i++){
            bool cursor=i==length && !printing && int(age/.3f)%2==1;
            char glyph[]={cursor?'_':name[i],0};
            if(i<length || cursor)labelAt(base.point({-8.94f,.22f,-10.07f-.96f*i}),glyph,0x37e5);
            Vec p=local(base.point({-7.9f,.22f,-10.07f-.96f*i})-view.eye);
            if(p.z>nearPlane)rect(int(119+p.x*view.focal/p.z),int(67+p.y*view.focal/p.z),
                                  4,1,i<punched?amber:i<length?0x37e5:0x2243);
        }
    }
    if(printing)for(int i=0;i<punched;i++){
        char glyph[]={name[i],0};
        labelAt(j[6].point({9.53f,.05f,-.33f-1.16f*i}),glyph,0x1020);
    }
    mesh(39,j[8],2,3);
    mesh(39,j[9],1,4);
}
void scene(){
    memset(screen,0,sizeof screen);
    memset(depth,0,sizeof depth);
    faces=0;
    ambient=0;
    if(state==Bath)ambient=int(-5*(1-curve(motion::startLight,age)));
    if(state==Revival)ambient=int(11*curve(motion::reviveLight,age));
    if(state==Drive)ambient=-int(6*curve(motion::endLight,age));
    if(state==OpenLid)ambient=-int(11*curve(motion::endFade,age));
    if(state==Door)ambient=-int(8*(1-curve(motion::roomOn,age-3.68f))+3*(1-curve(motion::revert,age)));
    if(state==RoundWon)ambient=-int(6*(1-curve(motion::roomOff,age)));
    if(state==Lose)ambient=-int(7*(1-curve(motion::darken,age)));
    if(state==ShowItem && shown==Adrenaline)ambient=int(7*curve(motion::boost,age));
    if(state==Result && liveShot){
        ambient=int(9*curve(motion::contrast,age)+6*curve(motion::impact,age));
        if(cutShot)ambient-=int(6*(1-curve(motion::cutLight,age)));
    }
    bool outdoors=(state>=Bath && state<=Lobby) || (state==Door && age<3.92f) || state==Drive ||
                  state==Revival || state==CheckPills || state==CRT;
    int desired=front()?2:state==Heaven || state==Flight?3:outdoors?1:0;
    if(currentBank!=desired && !bank(desired))return;
    vignetteMask=desired<2?-1:0;
    if(desired==2){waterfall();return;}
    if(desired==3){sky();return;}
    if(outdoors){outside();return;}
    bool playing=(state>=Deal && state<=LocalWin)||state==Loading||state==Aim||state==Counter||(state>=Supply && state<=OfferPress);
    bool shooting=state==Raise||state==Result||state==Aim;
    bool usingItem=state==ShowItem && shown!=Remote;
    bool offer=state==DoubleOffer || state==OfferPress;
    bool ending=state==Case || state==OpenLid || offer || state==Payout;
    bool reload=state==Loading && age>=.4f;
    bool tray=state==Deal || (state==Loading && !reload);
    auto j=pose.joint;
    if(state==Case || state==OpenLid){
        if(!readFrame(secondary,motion::pan,state==Case?age:10.7f))return;
        fromCamera(secondary.joint[0]);
        view.focal=67.5f/tanf(secondary.fov*pi/360);
    }else if(state==Signed){
        float t=age-printTime();
        if(!readFrame(pose,t<0?motion::waiver:motion::putAway,t<0?motion::waiver.duration:t))return;
        fromCamera(j[0]);
    }else if(state==Door || state==Sign || (usingItem && !isDealer() && shown!=Cuffs && shown!=Smoke)){
        if(!readFrame(pose,state==Door?motion::enterClub:state==Sign?motion::waiver:itemClip(),age))return;
        fromCamera(j[0]);
    }else{
        camera();
        if(state==Pass && age<1){
            if(!readFrame(secondary,motion::seat,age))return;
            fromCamera(secondary.joint[0]);
        }
        bool drop=state==Result && isDealer() && target==actor && liveShot && !game.p[1].hp;
        if(shooting && !readFrame(pose,drop?motion::selfDrop:shotClip(state==Result),state==Aim?min(.58f,age):age))return;
        if(reload && !readFrame(pose,motion::loads[game.count-1],age-.4f))return;
        if(state==Release && !readFrame(pose,isDealer()?motion::breakHuman:motion::breakAI,age))return;
        if(state==Pass && !readFrame(pose,actor%2?motion::spinOther:motion::spin,age))return;
        if(state==BloodForm && !readFrame(pose,motion::bloodForm,age))return;
        if(state==Unhook && !readFrame(pose,motion::removePads,age))return;
        if(usingItem){
            bool reset=shown==Smoke && !isDealer() && age>=itemClip().duration;
            if(!readFrame(pose,reset?motion::resetPack:itemClip(),age))return;
        }
    }
    bool dealerAction=(usingItem && (isDealer() || shown==Cuffs)) || (state==Raise && isDealer()) || (state==Release && !isDealer());
    bool hit=state==Result && liveShot && target==1;
    auto idle=state==Think?(game.batch%2?motion::lookRight:motion::lookLeft):motion::idle;
    if(state==Door)idle=motion::greeting;
    if(state==RoundWon)idle=motion::hideDealer;
    bool fruit=state==Human && inspect && !strcmp(name,"ORANGE") && !game.p[1].skip;
    if(fruit)idle=motion::orange;
    bool fall=usingItem && shown==Pills && isDealer() && !game.p[1].hp && age>itemClip().duration;
    bool tied=playing && game.p[1].skip && !dealerAction && !hit;
    if(fall){idle=motion::medicineDeath;dealerAction=false;}
    if(tied)idle=motion::cuffed;
    float t=fall?age-itemClip().duration:tied?2.7f:state==Door?age-3.92f:hit||state==Think?age:clockTime-2*int(clockTime*.5f);
    if(!ending && !readFrame(secondary,hit?motion::hit:idle,t))return;
    auto person=dealerAction?j:secondary.joint;
    Transform head=person[1];
    if(active==9){head.pos.x-=8;head.pos.y-=.8f;}
    if(!ending){
        if(!hit || game.p[1].hp || age<.23f)
            mesh(playing && game.p[1].hp*2<=game.limit?1:0,head);
        if(fruit)draw(42,{person[6].pos+Vec{-.3f,1.35f,0},0,0,0,.85f},4);
        if(!reload && !(state==RoundWon && motion::handsHidden) && !(shooting && isDealer() && (state==Raise?age>.38f:timer>.32f))){
            mesh(2,person[2],3,0);mesh(2,person[3],3,1);
        }
    }
    if(playing && !ending)props();
    if(tied)mesh(16,secondary.joint[6],4);
    if(offer){
        if(!readFrame(pose,state==DoubleOffer?motion::offer:cursor?motion::accept:motion::decline,age))return;
        for(int i=0;i<4;i++)mesh(33+i,j[i],i>=2?6:2);
    }else if(ending)cash();
    else if(state==Supply||state==Withdraw)boxes();
    else if(state==Sign || state==Signed)typewriter();
    else if(state==BloodForm)mesh(26,j[6],4);
    else if(!tray)gun(shooting||(usingItem && shown!=Smoke)||reload||state==Pass,reload || (shooting && isDealer() && (state==Raise?age>.34f:timer>.25f)));
    if(state==ShowItem){
        if(shown==Saw){mesh(37,j[6],5);mesh(38,j[8],5);}
        else if(usingItem){
            Transform item=j[6];
            if(shown==Glass){Vec tmp=item.x;item.x=item.z*(-1);item.z=tmp;}
            if(shown==Cuffs && !isDealer() && age>1)item=j[8];
            if(shown==Phone){
                // The use animation is keyed to the hinge, not the centre.
                item.pos=item.pos+item.x*.15f;
                item.x=item.x*(-1);item.y=item.y*(-1);
                mesh(18,item,4,0);mesh(18,item,4,1);
                float angle=2.78f*ease((age-.65f)*2)*ease((itemClip().duration-age)*2);
                Vec hinge={-.96f,.21f,0},pivot=item.point(hinge);
                Vec x=item.x,y=item.y;
                item.x=x*cosf(angle)+y*sinf(angle);
                item.y=y*cosf(angle)-x*sinf(angle);
                item.pos=item.pos+(pivot-item.point(hinge));
                mesh(18,item,4,2);
            }else mesh(11+shown,item,4);
            if(shown==Smoke && !isDealer() && age>1.15f && age<itemClip().duration)mesh(21,j[8],4);
        }
        else draw(11+shown,{view.eye+forward*5,age},3);
    }
    if(state==Release)mesh(16,j[6],4);
    if(state==Unhook){mesh(40,j[0]);mesh(41,j[1]);}
    if((state==Result && age>(target==actor&&!isDealer()?1.6f:1.06f)) ||
       (usingItem && shown==Beer && age>(isDealer()?1.45f:4.2f))){
        redShell=state==Result?liveShot:game.infoLive;
        float start=state==Result?(target==actor&&!isDealer()?1.6f:1.06f):(isDealer()?1.45f:4.2f);
        float alpha=1-curve(isDealer()?motion::fadeEnemy:motion::fadePlayer,age-start);
        if(alpha>0)mesh(8,j[7],int(12*alpha)-9);
        redShell=false;
    }
    if(tray){
        if(!readFrame(pose,state==Deal?motion::trayShow:motion::trayHide,age))return;
        mesh(28,j[7]);
        for(int i=0;i<game.count;i++){
            redShell=i<game.live;
            auto m=j[7];
            m.pos=m.point({-1.8f,-.31f,5.04f+(i-(game.count-1)*.5f)*.58f});
            Vec temp=m.x;m.x=m.y*(-1.22f);m.y=temp*1.22f;m.z=m.z*1.22f;
            mesh(8,m,4);
        }
        redShell=false;
    }
    if(!tray && state!=Loading)mesh(28,identity);
    if(playing && game.stage==2 && !ending && !needDefib){
        float time=state==Defib?age-std::clamp(age-3.f,0.f,3.f):5.3f;
        if(!readFrame(pose,motion::defib,time))return;
        for(int i=0;i<4;i++)mesh(29+i,j[i],3);
    }
    if(!offer)draw(9);
    draw(6);
    draw(7);
    if(view.pitch>-.5f)draw(11);
}
}
