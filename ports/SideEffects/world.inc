// One set resident at a time. Depth is reciprocal camera distance for both
// scenery and skinned patients. Held objects use their own foreground layer.
constexpr float depthScale=6000,nearPlane=.16f;
struct Camera {
    float height,z,sp,cp,f,x=0,sy=0,cy=1;
    Point local(float wx,float y,float wz)const{
        float u=wx-x,d=height-y,w=(wz-z)*cy+u*sy;
        return {u*cy-(wz-z)*sy,d*cp-w*sp,w*cp+d*sp};
    }
    Point project(float wx,float y,float wz)const{
        Point p=local(wx,y,wz);
        float scale=f/max(nearPlane,p.z);
        return {120+p.x*scale,67.5f+p.y*scale,scale};
    }
};
Camera lens(float x,float y,float z,float pitch,float yaw,float f){
    return {y,z,sinf(pitch),cosf(pitch),f,x,sinf(yaw),cosf(yaw)};
}
constexpr Camera tableCam{5.78f,-2.37f,.8251f,.565f,130};
constexpr Camera enemyCam{4.42f,-3.1f,.196f,.981f,166};
Camera view;
struct Set {u32 offset;u16 n,count,moving,frames,split,first;};
Set sets[4];
enum Location {TrialRoom,Reception,Theatre,Corridor};
alignas(4) u8 scenery[33056];
FILE* rooms;
int currentSet=-1,roomFrame;
u16 doorStart;
float scroll;
bool loadRooms(){
    rooms=fopen(BASE "rooms.bin","rb");
    if(!readAt(rooms,0,sets,sizeof sets)||!readAt(rooms,64,&doorStart,2)||
       !doorStart||doorStart>=sets[Corridor].n)return false;
    for(auto s:sets){
        if(!s.n||!s.frames||s.moving>s.n||s.split>s.n||s.first>s.count||
           max(int(s.split),s.n-s.split)>vertexLimit||s.offset>16000000||
           6*s.n+8*s.count>int(sizeof scenery))return false;
    }
    return true;
}
// Reconstruct Unity coordinates at span endpoints, then step in fixed point.
// The grout, tile grain and metal stay fixed to the geometry during a pan.
void worldSpan(int y,int x,int end,float z,float dx,u16 material){
    while(x<end&&z<=depth[y][x]){z+=dx;x++;}
    while(x<end&&z+(end-x-1)*dx<=depth[y][end-1])end--;
    if(end<=x)return;
    const auto& c=view;
    float v=(y-67.f)/c.f,forward=c.cp-v*c.sp,down=c.sp+v*c.cp;
    auto uv=[&](int i,float d,int& u,int& w){
        float dist=depthScale/max(d,1.f),r=(i-119.5f)/c.f;
        float wx=c.x+(r*c.cy+forward*c.sy)*dist;
        float wz=c.z+(forward*c.cy-r*c.sy)*dist;
        float wy=c.height-down*dist;
        if(material==4){u=int(256*(40+wx*13.4f));w=int(256*(30-wz*14));}
        else{
            if(currentSet==Corridor)wx+=scroll;
            u=int(14336*(material==2?wz:wx));
            w=int(14336*(material==3||material==6?wz:wy));
        }
    };
    int a,b;uv(x,z,a,b);
    for(;x<end;){
        int n=min(8,end-x),aa,bb;
        uv(x+n,z+dx*n,aa,bb);
        int du=(aa-a)/n,dv=(bb-b)/n;
        for(int k=0;k<n;k++,x++,z+=dx,a+=du,b+=dv){
            if(z<=depth[y][x])continue;
            int u=a>>8,vv=b>>8;
            u16 color;
            if(material==4){
                int du=u-40,dv=vv-32;
                int l=max(0,1350-du*du-dv*dv)/155;
                l=max(0,l+((int(art.metal[clamp(vv,0,63)][clamp(u,0,79)])-8)>>1));
                if(abs(du)>23||(abs(du)<14&&abs(dv)>15))l=l*2/3;
                if(abs(abs(du)-16)<4&&abs(dv)>4)l/=2;
                color=((1+l/3)<<11)|((2+l)<<5)|(2+l/2);
            }else{
                int l=art.tile[(vv>>2)&63][(u>>2)&63];
                int sx=x-120,sy=y-41;
                l=max(2,3+((l-168)>>3)+max(0,14000-sx*sx-sy*sy)/2200);
                if(material==2||material==3)l=l*3/4;
                if(material==5)l+=6;
                if(material==6)l/=2;
                if((u&63)<4||(vv&63)<4)l=l/2;
                color=((l/3)<<11)|((1+l)<<5)|(1+l*2/5);
            }
            depth[y][x]=u16(z);screen[y][x]=flip(color);
#ifndef __XTENSA__
            shaded++;
#endif
        }
        a=aa;b=bb;
    }
}
Point projectRoom(Point p){
    float inv=1.f/p.z;
    return {120+p.x*view.f*inv,67.5f+p.y*view.f*inv,depthScale*inv};
}
Point localRoom(int i){
    auto v=reinterpret_cast<Vertex*>(scenery)[i];
    float x=v.x/1024.f;
    if(currentSet==Corridor&&i>=doorStart)x+=50-scroll;
    return view.local(x,v.y/1024.f,v.z/1024.f);
}
void clipped(const Tri& t){
    Point out[4],a=localRoom(t.c);
    int count=0;
    for(int id:{t.a,t.b,t.c}){
        auto b=localRoom(id);
        if((a.z>=nearPlane)!=(b.z>=nearPlane)){
            float s=(nearPlane-a.z)/(b.z-a.z);
            out[count++]=projectRoom({a.x+s*(b.x-a.x),a.y+s*(b.y-a.y),nearPlane});
        }
        if(b.z>=nearPlane)out[count++]=projectRoom(b);
        a=b;
    }
    for(int i=2;i<count;i++)triangle(out[0],out[i-1],out[i],t.color,0);
}
void room(const Camera& cam=enemyCam,Location id=TrialRoom,int key=0){
    view=cam;
    memset(depth,0,sizeof depth);fill(0,0,W,H,0x0842);
    auto s=sets[id];
    int bytes=6*s.n+8*s.count;
    auto tri=reinterpret_cast<const Tri*>(scenery+6*s.n);
    if(currentSet!=id){
        if(!readAt(rooms,s.offset,scenery,bytes)){ioError=true;return;}
        for(int i=0;i<s.count;i++){
            auto t=tri[i];
            if(min(t.a,min(t.b,t.c))<(i<s.first?0:s.split)||
               max(t.a,max(t.b,t.c))>=(i<s.first?s.split:s.n)){ioError=true;return;}
        }
        currentSet=id;roomFrame=0;streamBytes+=bytes;
    }
    key%=s.frames;
    if(key!=roomFrame){
        int size=6*s.moving;
        if(!readAt(rooms,s.offset+(key?bytes+(key-1)*size:0),scenery,size)){ioError=true;return;}
        roomFrame=key;streamBytes+=size;
    }
    for(int pass=0;pass<2;pass++){
        int base=pass?s.split:0;
        for(int i=base;i<(pass?s.n:s.split);i++){
            auto p=localRoom(i);
            points[i-base]=p.z<nearPlane?Point{0,0,-1}:projectRoom(p);
        }
        for(int i=pass?s.first:0;i<(pass?s.count:s.first);i++){
            auto& t=tri[i];
            auto &a=points[t.a-base],&b=points[t.b-base],&c=points[t.c-base];
            if(a.z<0||b.z<0||c.z<0){
                if(a.z>0||b.z>0||c.z>0){clipped(t);numTris++;}
                continue;
            }
            if(max(a.x,max(b.x,c.x))<0||min(a.x,min(b.x,c.x))>=W||
               max(a.y,max(b.y,c.y))<0||min(a.y,min(b.y,c.y))>=H)continue;
            triangle(a,b,c,t.color,0);numTris++;
        }
    }
}
