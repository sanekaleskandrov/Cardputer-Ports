// Convex face scan conversion. Clip in view space and interpolate u/z, v/z, 1/z.
struct Point {float x,y,z,u,v;};
struct Span {float x,q,u,v;};
Span leftEdge[H],rightEdge[H];
Point camera(float x,float y,float z,float u=0,float v=0){
    x-=p.x;y-=p.y;
    return {x*dy-y*dx,eye-z,x*dx+y*dy,u,v};
}
void polygon(Point* in,int count,const u8* tile,const u16* pal,u16 solid){
    constexpr float near=4;
    unsigned mask=31;bool clip=false;
    for(int i=0;i<count;i++){
        auto& a=in[i];
        mask&=(a.z<near)|((a.x>a.z)<<1)|((a.x< -a.z)<<2)|((a.y*focal< -horizon*a.z)<<3)|((a.y*focal>(H-horizon)*a.z)<<4);
        clip|=a.z<near;
    }
    if(mask)return;
    Point clipped[28];
    if(clip){
        int n=0;
        for(int i=0,j=count-1;i<count;j=i++){
            Point a=in[j],b=in[i];
            if((a.z<near)!=(b.z<near)){
                float t=(near-a.z)/(b.z-a.z);
                clipped[n++]={a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,near,a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t};
            }
            if(b.z>=near)clipped[n++]=b;
        }
        in=clipped;count=n;
    }
    if(count<3)return;
    float top=H,bot=0;
    for(int i=0;i<count;i++){
        auto& a=in[i];a.z=1/a.z;
        a.x=79.5f+a.x*(focal*a.z);a.y=horizon-.5f+a.y*(focal*a.z);
        a.u*=a.z;a.v*=a.z;top=min(top,a.y);bot=max(bot,a.y);
    }
    int lo=max(0,int(ceilf(top))),hi=min(H,int(ceilf(bot)));
    if(lo>=hi)return;
    for(int y=lo;y<hi;y++){leftEdge[y].x=1.e7f;rightEdge[y].x=-1.e7f;}
    for(int i=0,j=count-1;i<count;j=i++){
        Point a=in[j],b=in[i];if(a.y>b.y)std::swap(a,b);
        int y=max(lo,int(ceilf(a.y))),end=min(hi,int(ceilf(b.y)));
        if(y>=end)continue;
        float s=1/(b.y-a.y);
        Span step={(b.x-a.x)*s,(b.z-a.z)*s,(b.u-a.u)*s,(b.v-a.v)*s};
        float off=y-a.y;
        Span v={a.x+off*step.x,a.z+off*step.q,a.u+off*step.u,a.v+off*step.v};
        for(;y<end;y++){
            if(v.x<leftEdge[y].x)leftEdge[y]=v;
            if(v.x>rightEdge[y].x)rightEdge[y]=v;
            v.x+=step.x;v.q+=step.q;v.u+=step.u;v.v+=step.v;
        }
    }
    for(int y=lo;y<hi;y++){
        auto a=leftEdge[y],b=rightEdge[y];
        int x=max(0,int(ceilf(a.x))),end=min(W,int(ceilf(b.x)));
        if(x>=end)continue;
        float s=1/(b.x-a.x),dq=(b.q-a.q)*s,du=(b.u-a.u)*s,dv=(b.v-a.v)*s;
        float q=a.q+(x-a.x)*dq,u=a.u+(x-a.x)*du,v=a.v+(x-a.x)*dv;
        for(int k=y*W+x;x<end;x++,k++,q+=dq,u+=du,v+=dv){
            int z=int(q*250000.f);if(z<=depth[k])continue;
            depth[k]=z;
            if(tile){
                float inv=.0625f/q;
                int idx=(int(u*inv)&31)+((int(v*inv)&31)<<5);
                pixels()[k]=pal[tile[idx]];
            }else pixels()[k]=solid;
        }
    }
}
void actor(const Actor& a,int prop=-1,bool preview=false){
    auto origin=camera(a.x,a.y,a.z);
    if(origin.z<8||fabsf(origin.x)>origin.z+64||origin.z>1750)return;
    auto model=prop>=0?props[prop]:models[modelSlot[a.kind]];int n=model[0]+256*model[1],faces=model[2]+256*model[3];
    int stride=prop>=0?3:CS&&(a.kind!=8||vip())?18:15;
    if(n>255||faces>390||4+stride*n+5*faces>(prop>=0?1280:modelSize))return;
    int pose=prop>=0?0:stride==18&&a.hp<=0?5:preview||a.attack>0?4:(int(a.walk)&3);
    auto v=(int8_t*)model+4+3*n*pose;auto tri=model+4+stride*n;auto rgb=tri+3*faces;
    // At 160x90 the color and depth planes end at LCD row 120. Reuse
    // the remaining rows for vertices before the final upscale.
    static_assert(256*sizeof(Point)<=sizeof screen-2*W*H*sizeof(u16));
    auto transformed=reinterpret_cast<Point*>(&screen[120][0]);
    float scale=a.kind==12?4.f:a.kind==10||a.kind==11?2.f:(2.f/3);
    float c=cosf(a.angle)*scale,s=sinf(a.angle)*scale,z=a.z-36+leap(a);
    for(int i=0;i<n;i++,v+=3)
        transformed[i]=camera(a.x+c*v[0]-s*v[1],a.y+s*v[0]+c*v[1],z+v[2]*scale);
    for(int i=0;i<faces;i++,tri+=3,rgb+=2){
        Point pt[3]={transformed[tri[0]],transformed[tri[1]],transformed[tri[2]]};
        polygon(pt,3,nullptr,nullptr,a.hit>0&&pose!=5?0xfba8:u16(rgb[0]+256*rgb[1]));
    }
    if(CS&&a.kind!=8&&a.hp>0&&a.attack>0&&origin.z>18){
        // A short world-space tracer at the shooter's hands.
        Point q[]={camera(a.x-4,a.y,a.z+15),camera(a.x+4,a.y,a.z+15),camera(a.x,a.y,a.z+22)};
        polygon(q,3,nullptr,nullptr,0xff65);
    }
}
void item(int id,int prop){
    Actor a={};a.x=nx(id);a.y=ny(id);a.z=nav[id].z+3;
    a.angle=atan2f(p.y-a.y,p.x-a.x);
    actor(a,prop);
}
void pickup(int id,u16 col){
    float x=nx(id),y=ny(id),z=nav[id].z-26;
    auto a=camera(x,y,z);
    if(a.z<12||a.z>740)return;
    for(int j=0;j<2;j++){
        float w=j?2:8,h=j?8:2;
        Point pts[]={{a.x-w,a.y-h,a.z},{a.x+w,a.y-h,a.z},{a.x+w,a.y+h,a.z},{a.x-w,a.y+h,a.z}};
        polygon(pts,4,nullptr,nullptr,col);
    }
}
void drawGun(){
    int pose=0;
    if(p.reload>0)pose=4+clamp(int(6*(1-p.reload/guns[p.gun].reload)),0,5);
    else if(p.last<.21f&&p.burst)pose=1+int(p.last/.071f);
    int bank=p.gun;
    if(silenced())bank=slots+p.gun-2;
    else if(secondShot&&pose>0&&pose<4){
        if(CS&&p.gun==24)bank=slots+2;
        if(!CS&&(p.gun==2||p.gun==3))bank=slots+p.gun-2;
    }
    int id=bank*10+pose;
    if(view!=id){
        if(!readAt(gunFile,id*15360,&weapon,sizeof weapon)){fail("GUN READ");return;}
        view=id;
    }
    int bob=int(2*sinf(p.walk)),offset=int(1.7f*cosf(p.walk));
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int a=x-offset,b=min(H-1,y-bob);if(unsigned(a)>=W||b<0)continue;
        u8 ix=weapon.pixels[b*W+a];if(ix)pixels()[y*W+x]=weapon.pal[ix];
    }
    if(flash>0&&!silenced()&&!meleeWeapon()&&p.gun<(CS?25:9)){
        int x=CS?101:94,y=CS?58:56;
        for(int j=-7;j<=7;j++)for(int i=-7;i<=7;i++){
            int r=i*i+j*j;
            if(r<8||((!i||!j||i==j||i==-j)&&r<43))pixels()[(y+j)*W+x+i]=r<9?white:0xfd02;
        }
    }
}
void scenery(const u8* data,unsigned size,int transform=0,float offset=0){
    float angle=transform==1?railYaw:transform==3&&stage>=2?clockSec*5.236f:0;
    float c=cosf(angle),s=sinf(angle);
    Point pts[24];unsigned nfaces=0;
    for(unsigned at=0;at+4<=size;){
        int ix=data[at],n=data[at+1],light=data[at+2],tag=data[at+3];
        auto v=(const Vertex*)(data+at+4);
        at+=4+10*n;
        if(n<3||n>24||ix>=64||light>=16||at>size){fail("BAD FACE");return;}
        if(broken[tag])continue;
        for(int j=0;j<n;j++){
            float x=v[j].x,y=v[j].y,z=v[j].z;
            if(transform==1){float d=-85-x;x=p.x+d*c+y*s;y=p.y+d*s-y*c;z+=eye-66;}
            if(transform==2){x+=1302+offset;y+=620;z-=342;}
            if(transform==3){float t=x;x=1664+c*t-s*y;y=624+s*t+c*y;z+=148;}
            pts[j]=camera(x,y,z,v[j].u,v[j].v);
        }
        polygon(pts,n,atlas[ix],colors[light],0);
        if(!(++nfaces&511))pump();
    }
}
void spectrometer(){
    auto mesh=reinterpret_cast<u8*>(nav+nodes);
    scenery(mesh+ent[0].type,ent[1].angle,3);
    if(stage<2)return;
    float t=cutscene>0?clamp((7-cutscene)*.56f,0.f,1.f):0;
    scenery(mesh,ent[0].type,2,340*t);
    Actor crystal={};crystal.x=1298+340*t;crystal.y=620;crystal.z=-278;
    actor(crystal,1);
    // Endpoints are the zapper, portal, and three zap targets in c1a0e.
    constexpr int emitters[][3]={{1664,624,0},{1524,544,12},{1804,544,12},{1664,784,12}};
    for(int k=0;k<(t>.58f?4:1);k++){
        auto e=emitters[k];
        for(int j=0;j<20;j++){
            float l=j*.05f,h=l+.06f;
            float x=e[0]+(1663-e[0])*l,y=e[1]+(619-e[1])*l,z=e[2]-(368+e[2])*l;
            float x1=e[0]+(1663-e[0])*h,y1=e[1]+(619-e[1])*h,z1=e[2]-(368+e[2])*h;
            float spread=t*(int(random16()%39)-19);
            Point q[]={camera(x,y-5+spread,z),camera(x,y+5+spread,z),camera(x1,y1+4,z1),camera(x1,y1-4,z1)};
            polygon(q,4,nullptr,nullptr,k?0x9fff:0x7706);
        }
    }
}
void cloud(float x,float y,float z,float radius,u16 color){
    auto a=camera(x,y,z);
    if(a.z<3)return;
    float r=radius*focal/a.z,cx=80+focal*a.x/a.z,cy=horizon+focal*a.y/a.z;
    for(int j=max(0,int(cy-r));j<=min(H-1,int(cy+r));j++)
        for(int i=max(0,int(cx-r));i<=min(W-1,int(cx+r));i++)
            if(sq(i-cx)+sq(j-cy)<r*r&&depth[j*W+i]<250000.f/a.z+5)pixels()[j*W+i]=color;
}
void upscale(){
    for(int y=134;y>=0;y--)for(int x=239;x>=0;x--)screen[y][x]=swap(pixels()[y*2/3*W+x*2/3]);
}
void render(){
    dx=cosf(p.yaw);dy=sinf(p.yaw);
    if(!clockSec)eye=p.z+28;
    focal=scoped?196:80;
    horizon=45+focal*(p.pitch+p.kick);
    memset(depth,0,sizeof depth);
    if(CS&&mode==Paused){
        focal=72;horizon=39;
        std::fill_n(pixels(),W*H,u16(0x18e3));
        Actor own={};
        own.x=p.x+dx*82+dy*44;own.y=p.y+dy*82-dx*44;
        own.z=eye;own.angle=p.yaw+2.02f;own.hp=100;own.kind=playerSkin;
        actor(own,-1,true);upscale();return;
    }
    int shift=int(p.yaw*40);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)pixels()[y*W+x]=sky[clamp(16+int((y-horizon)*.36f),0,31)][((x*2/5-shift)&63)];
    scenery(geo,bytes);
    if(tram())scenery(reinterpret_cast<u8*>(nav+nodes),ent[0].id,1);
    if(story()){
        if(level==24)spectrometer();
        if(level==21&&!stage)item(taskNode(),0);
        else if(level==25&&!stage)item(taskNode(),2);
        else if(!cutscene)pickup(taskNode(),green);
    }
    if(combat())for(unsigned i=1;i<entities;i++)if(ent[i].type>=8&&ent[i].type<=13){
        int t=ent[i].type;
        item(ent[i].id,t==8?3:t==9?4:t==12?6:5);
    }
    if(combat())for(unsigned i=1;i<entities;i++)if((ent[i].type==33||ent[i].type==34)&&ent[i].angle)
        pickup(ent[i].id,ent[i].type==33?green:amber);
    if(bomb>=0)item(bomb,0);
    if(CS&&dropped>=0)item(dropped,0);
    if(CS&&!p.hp)actor(fallen);
    for(int i=0;i<botCount;i++)if(CS||bots[i].hp>0){
        auto& a=bots[i];actor(a);
        if(!CS&&a.attack>0&&a.kind>=2){
            float t=clamp(a.attack/.24f,.08f,1.f);
            if(a.kind==4){
                for(int j=0;j<20;j++)cloud(a.x+cosf(j*.31416f)*(1-t)*180,a.y+sinf(j*.31416f)*(1-t)*180,a.z-10,7,0x9fff);
            }else if(a.kind!=11){
                cloud(p.x+(a.x-p.x)*t,p.y+(a.y-p.y)*t,eye-8+(center(a)-eye)*t,
                      a.kind==12?18:a.kind>=5?5:3,a.kind==5?0x87e0:a.kind==2||a.kind==7||a.kind==12?0x8fff:amber);
            }
        }
    }
    for(int i=0;i<civilianCount;i++)if(civilians[i].hp)actor(civilians[i]);
    if(shot.t>0)cloud(shot.x,shot.y,shot.z,5,0xff64);
    if(blast>0)cloud(fxX,fxY,fxZ,24+blast*230,0xff0a);
    if(smoke>0)for(int i=-2;i<=2;i++)cloud(fxX+i*24,fxY-i*29,fxZ+48+i*14,94,0x7bcf+0x0821*(i&1));
    if(scoped){
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)
            if(sq(x-80)+sq(y-45)>44*44||x==80||y==45)pixels()[y*W+x]=0;
    }else if((CS&&p.hp&&shop<0)||combat()||(story()&&owns))drawGun();
    if(!CS&&level==24&&cutscene>0&&cutscene<5.4f){
        for(int i=0;i<W*H;i++)pixels()[i]=u16((pixels()[i]&0xf7de)|0x0320);
    }else if(blind>0)memset(pixels(),255,W*H*2);
    upscale();
}
