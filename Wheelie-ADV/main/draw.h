static inline void dot(int x,int y,Pixel c){
    if(unsigned(x)<W&&unsigned(y)<H)frame[y][x]=c;
}
static void rect(int x,int y,int w,int h,Pixel color){
    for(int j=limit(y,0,H);j<limit(y+h,0,H);++j)
        for(int i=limit(x,0,W);i<limit(x+w,0,W);++i)frame[j][i]=color;
}
static void border(int x,int y,int w,int h,Pixel color){
    rect(x,y,w,1,color);rect(x,y+h-1,w,1,color);
    rect(x,y,1,h,color);rect(x+w-1,y,1,h,color);
}
static Pixel shade(Pixel c,int n){
    return (((((unsigned)c&0xf81f)*n)>>5)&0xf81f)|((((c&0x07e0)*n)>>5)&0x07e0);
}
static void line(int x,int y,int xx,int yy,Pixel c){
    int dx=abs(xx-x),sx=x<xx?1:-1,dy=-abs(yy-y),sy=y<yy?1:-1,e=dx+dy;
    for(;;){
        dot(x,y,c);
        if(x==xx&&y==yy)break;
        int f=e*2;
        if(f>=dy){e+=dy;x+=sx;}
        if(f<=dx){e+=dx;y+=sy;}
    }
}
static void orb(int x,int y,int r,Pixel c){
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)dot(x+i,y+j,c);
}
template<class T> static void label(int x,int y,const char* s,Pixel color,int align,const T& font,int height){
    int len=0;
    for(const char* p=s;*p;++p)len+=font[limit(int(*p)-32,0,94)][0];
    if(!align)x-=len/2;
    if(align>0)x-=len;
    for(int pass=0;pass<2;++pass){
        int left=x;
        for(const char* p=s;*p;++p){
            auto glyph=font[limit(int(*p)-32,0,94)];
            for(int j=0;j<height;++j){
                for(int bits=glyph[j+1],i=left;bits;bits>>=2,i++)if(bits&3){
                    if(pass)dot(i,y+j,shade(color,(bits&3)*10+2));
                    else{
                        dot(i-1,y+j,black);dot(i+1,y+j,black);dot(i,y+j-1,black);dot(i,y+j+1,black);
                    }
                }
            }
            left+=glyph[0];
        }
    }
}
static void text(int x,int y,const char* s,Pixel color=white,int align=0){label(x,y,s,color,align,titan,12);}
static void tiny(int x,int y,const char* s,Pixel color=white,int align=0){label(x,y,s,color,align,mini,9);}
static Pixel sample(const uint8_t* palette,int n){return palette[n*2]|(palette[n*2+1]<<8);}
static void image(const uint8_t *atlas,Pic p,int cx,int cy,int w=0,int h=0,bool flip=false,int light=32){
    if(!w)w=p.w;
    if(!h)h=p.h;
    int x=cx-w/2,y=cy-h/2;
    const uint8_t *pixels=atlas+512+p.offset;
    for(int j=limit(-y,0,h);j<h&&y+j<H;++j){
        auto src=pixels+(j*p.h/h)*p.w;
        for(int i=limit(-x,0,w);i<w&&x+i<W;++i){
            int u=i*p.w/w;
            int k=src[flip?p.w-1-u:u];
            if(k)frame[y+j][x+i]=shade(sample(atlas,k),light);
        }
    }
}
static void gauge(int x,int y,int r,float v){
    float a=3.45f-3.74f*limit(v,0.f,1.f);
    line(x,y,x+rnd(r*cosf(a)),y-rnd(r*sinf(a)),0xf800);
    orb(x,y,2,0xd803);
}
static Pixel lut[256];
static void palette(int n,Pixel color){
    for(int i=0;i<8;i++)lut[n*8+i]=shade(color,(i*32+3)/7);
}
static void rotated(const uint8_t* src,int w,int h,float x,float y,float a,float scale){
    float cs=cosf(a),sn=sinf(a);
    int rx=int((fabsf(cs)*w+fabsf(sn)*h)*scale*.5f)+1;
    int ry=int((fabsf(cs)*h+fabsf(sn)*w)*scale*.5f)+1;
    int x0=limit(int(x)-rx,0,W),x1=limit(int(x)+rx+1,0,W);
    int y0=limit(int(y)-ry,0,H),y1=limit(int(y)+ry+1,0,H);
    int dx=rnd(cs*65536/scale),dy=rnd(sn*65536/scale);
    int u=rnd((x0+.5f-x)*dx-(y0+.5f-y)*dy)+w*32768;
    int v=rnd((x0+.5f-x)*dy+(y0+.5f-y)*dx)+h*32768;
    for(int j=y0;j<y1;++j,u-=dy,v+=dx){
        int tu=u,tv=v;
        for(int i=x0;i<x1;++i,tu+=dx,tv+=dy){
            if((unsigned(tu)>>16)>=unsigned(w)||(unsigned(tv)>>16)>=unsigned(h))continue;
            int n=src[(tv>>16)*w+(tu>>16)];
            if(n&&(n<160||n>183||!(tune().hide&(1<<((n>>3)-20)))))frame[j][i]=lut[n];
        }
    }
}
struct Transform {
    float x,y,a,scale,c,s;
    Transform(float x,float y,float a,float size):x(x),y(y),a(a),scale(size),c(cosf(a)*size),s(sinf(a)*size){}
    float X(float u,float v) const {return x+u*c-v*s;}
    float Y(float u,float v) const {return y-u*s-v*c;}
};
static void person(const Transform& t,int who,int pose,bool back){
    auto& a=profile.people[who];auto& s=suits[who];
    auto& bones=rig.poses[(who?10:0)+pose];
    for(int i=0;i<10;i++)palette(i+2,back?shade(a.palette[i],20):a.palette[i]);
    constexpr int limbs[]={0,1,3,4,5,6,7};
    for(int j=back?0:5;j<(back?5:12);++j){
        int l=j>6?j-7:j;
        auto& b=bones[j];
        float u=b.x*.001f,v=b.y*.001f,ang=b.rot*.001f;
        if(page>=Run){
            auto& body=bodies[who];
            u=body.joint[j].x;v=body.joint[j].y;
            ang+=rotation(body,j);
        }
        float roll=t.a+ang;
        if(l==1){u+=.44f*sinf(ang);v-=.44f*cosf(ang);}
        float x=t.X(u,v),y=t.Y(u,v);
        float size=t.scale*1.8f/28;
        float thick=(l==5||l==0)?1+.035f*(int(a.weight)-2):1;
        if(l!=4&&l!=6)orb(rnd(x),rnd(y),int(t.scale*.095f),lut[(l<=1?4:3)*8+6]);
        auto layer=[&](int i,float factor){
            auto cut=cuts[i];
            Transform box(x,y,roll,factor);
            float cx=cut.x+cut.w*.5f-14,cy=14-cut.y-cut.h*.5f;
            rotated(s.pixels+cut.offset,cut.w,cut.h,box.X(cx,cy),box.Y(cx,cy),roll,factor);
        };
        layer(limbs[l],size*thick);
        if(l==1)layer(2,size);
        if(l==6&&a.head>=19&&a.hat)layer(8,size);
        if(l==6&&a.head<19&&!profile.visor){
            float c=cosf(roll),sn=sinf(roll),f=t.scale;
            line(rnd(x+.06f*c*f),rnd(y-.06f*sn*f),rnd(x+.34f*c*f),rnd(y-.34f*sn*f),0x0950);
        }
    }
}
static void vehicle(float rearX,float rearY,float a,float size,float spin,int pose,int pillion){
    bool active=page>=Run;
    Hub hubs[2];
    for(int i=0;i<2;++i)hubs[i]=active?run.shock[i].hub:menuHub(i);
    if(!active)a=atanf((radius(1)-radius(0)-hubs[1].y+hubs[0].y)/(hubs[1].x-hubs[0].x));
    Transform anchor(rearX,rearY,a,size);
    Transform t(anchor.X(-hubs[0].x,-hubs[0].y),anchor.Y(-hubs[0].x,-hubs[0].y),a,size);
    Transform body=page==Failed&&run.fell?
        Transform(rearX+(run.fallX-run.x)*size,rearY+(run.y-run.fallY)*size,0,size):t;
    auto& cfg=tune();
    palette(1,white);
    if(profile.passenger)person(body,1,pillion,true);
    person(body,0,pose,true);
    for(int i=0;i<2;++i){
        float u=hubs[i].x,v=hubs[i].y;
        float x=t.X(u,v),y=t.Y(u,v),r=radius(i)*size;
        palette(25,cfg.rimColor[i]);
        float rotation=active&&i?run.frontSpin:spin;
        rotated(rimImage[i],28,28,x,y,rotation,1.55f*r/28);
        rotated(tireImage[i],32,32,x,y,rotation,2.1f*r/32);
    }
    for(int i=0;i<18;i++)palette(i+2,cfg.paint[i]);
    for(int i=20;i<=24;i++)palette(i,0xbdf7);
    if(cfg.glow)line(rnd(t.X(-.9f,-.79f)),rnd(t.Y(-.9f,-.79f)),rnd(t.X(.72f,-.79f)),rnd(t.Y(.72f,-.79f)),colors[cfg.glow-1]);
    // The exported rear arm turns about the hinge; the front slider translates
    // with its wheel, as in CarShockFront.Update. Both use the simulation hubs.
    for(int i=0;i<3;i++){
        int k=i==2?0:i+1;
        auto cut=rig.layers[k];
        float u=(cut.x+cut.w*.5f-60)*.05f,v=(36-cut.y-cut.h*.5f)*.05f;
        if(!k){
            rotated(rig.pixels+cut.offset,cut.w,cut.h,t.X(u,v),t.Y(u,v),a,size/20);
            continue;
        }
        auto h=hubs[i];
        float x=t.X(h.x,h.y),y=t.Y(h.x,h.y);
        if(cut.w){
            Transform moving(x,y,a+(i?0.f:armAngle(h)),size);
            u-=axle(3*i);v-=axle(3*i+1);
            rotated(rig.pixels+cut.offset,cut.w,cut.h,moving.X(u,v),moving.Y(u,v),moving.a,size/20);
        }else{
            // Four bicycles have the rear triangle painted on the frame.
            Hub p=i?Hub{axle(3),axle(4)}:pivot();
            line(rnd(x),rnd(y),rnd(t.X(p.x,p.y)),rnd(t.Y(p.x,p.y)),0x528a);
        }
        orb(rnd(x),rnd(y),int(size*.095f),0xb596);
    }
    if(cfg.pipe&&!rig.pedals){
        for(int i=26;i<31;++i)palette(i,(i&1)?white:cfg.exhaust);
        rotated(pipeImage,48,30,t.X(-.9f,0),t.Y(-.9f,0),a,size/15);
    }
    if(profile.lights&&!rig.pedals)orb(rnd(t.X(.97f,.61f)),rnd(t.Y(.97f,.61f)),1,0xfffa);
    if(page==Run&&(held&Down))orb(rnd(t.X(-1.75f,.45f)),rnd(t.Y(-1.75f,.45f)),2,red);
    if(profile.passenger)person(body,1,pillion,false);
    person(body,0,pose,false);
}

static void icon(int i,int x,int y,bool on=false){
    auto p=hudPics[i];
    auto b=cache.race.icons;
    int k=p.offset;
    for(int j=0;j<p.h;j++)for(int u=0;u<p.w;u++,k++){
        int c=(b[32+(k>>1)]>>((k&1)*4))&15;
        if(c)dot(x-p.w/2+u,y-p.h/2+j,shade(sample(b,c),on?32:28));
    }
    if(on)border(x-p.w/2-1,y-p.h/2-1,p.w+2,p.h+2,gold);
}
static void clockText(char* b,unsigned cs){
    snprintf(b,20,"%u:%02u.%02u",cs/6000,(cs/100)%60,cs%100);
}
static void scenery(float scale,float rx,float ry){
    int shift=wrap(int(run.x*2.7f)+90,224);
    auto& scene=cache.race;
    int dy=rnd(limit((run.camY-10)*.72f,-9.f,22.f));
    int start=rnd((run.x+25.6f-rx/scale)*40960.f);
    int step=rnd(40960.f/scale);
    int first=start>>19,last=(start+step*(W-1))>>19;
    for(int i=first;i<=last;++i)if(!needTile(i)){bad=true;return;}
    for(int j=0;j<H;++j){
        auto src=scene.background+512+limit((j-dy)*84/110,0,83)*224;
        for(int i=0;i<W;++i)frame[j][i]=sample(scene.background,src[(i*224/240+shift)%224]);
    }
    auto X=[&](float x){return rnd(rx+(x-run.x)*scale);};
    auto Y=[&](float y){return rnd(ry-(y-run.camY)*scale);};
    for(int i=0;i<W;++i,start+=step){
        int col=start>>12;
        auto src=ring[(col>>7)%3].half[(col>>6)&1]+128*(col&63);
        int y=Y(height((col-255.5f)*.1f,true));
        int j=limit(y-int(scale*8.8f),0,H);
        int v=88*4096+(j-y)*step;
        for(;j<H;j++,v+=step){
            int n=src[limit(v>>12,0,127)];
            if(n)frame[j][i]=scene.palette[n];
        }
    }
    if(run.x<20)icon(2,X(3.7f),Y(height(3.7f))-17);
    if(run.x>finish()-27)icon(3,X(finish()),Y(height(finish()))-15);
    int post=int((run.x+25)/500)*500;
    if(post>0&&post<finish()&&post>run.x-15){
        int x=X(post),y=Y(height(post));char b[16];
        rect(x-1,y-20,2,20,0x52ab);snprintf(b,sizeof b,"%d",post);text(x,y-26,b);
    }
    if(profile.night){
        bool light=profile.lights&&!rig.pedals;
        for(int j=0;j<H;++j)for(int i=0;i<W;++i){
            int dx=i-int(rx)-20,dy=abs(j-int(ry)+9+int(run.pitch*dx));
            int n=light&&dx>0&&dx<120&&dy<dx/4+5?30-dx/7:10;
            frame[j][i]=shade(frame[j][i],n);
        }
    }
}
static void raceView(){
    auto& r=run;
    float altitude=limit(r.y-height(r.x)-radius(0),0.f,8.f);
    float scale=15.4f-limit(r.v*.105f+altitude*.6f,0.f,4.9f);
    float rx=65,ry=88-altitude*3.2f;
    if(r.fell)rx+=limit((r.x-r.fallX)*scale,0.f,80.f);
    scenery(scale,rx,ry);
    if(bad)return;
    float y=ry+(r.camY-r.y)*scale;
    // Narrow the contact shadow as each individual wheel lifts off the surface.
    for(int axleNo=0;axleNo<2;++axleNo){
        float u=axleNo?wheelBase():0.f;
        float x=r.x+u*cosf(r.pitch);
        float gap=r.y+u*sinf(r.pitch)-radius(axleNo)-height(x);
        int half=rnd(scale*limit(.85f-gap*.18f,.12f,.85f));
        int cx=rnd(rx+(x-r.x)*scale);
        for(int i=-half;i<=half;i++){
            int j=rnd(ry+(r.camY-height(x+i/scale))*scale);
            int intensity=limit(15+abs(i)*12/half+rnd(gap*4),10,32);
            if(unsigned(cx+i)>=W||unsigned(j)>=H-1)continue;
            auto& p=frame[j][cx+i];p=shade(p,intensity);
            auto& q=frame[j+1][cx+i];q=shade(q,(32+intensity)/2);
        }
    }
    if(r.skid||(r.rear&&r.v>5&&surfaces[profile.track]!=1)){
        for(int i=0;i<9;i++){
            int d=(ticks+i*7)%27;
            orb(int(rx)-d,rnd(y+radius(0)*scale)-(d*(i%4))/7,1+d/15,r.skid?0xbdf7:0xcd0e);
        }
    }
    if((held&Cut)&&r.ignition&&!rig.pedals&&ticks%3){
        line(56,rnd(y)-10,44,rnd(y)-9,0xfc40);line(56,rnd(y)-9,49,rnd(y)-9,gold);
    }
    vehicle(rx,y,chassisAngle(),scale,r.spin,r.pose,r.pillion);
    for(auto& p:r.sparks)if(p.life>0){
        int x=rnd(rx+(p.x-r.x)*scale),j=rnd(ry+(r.camY-p.y)*scale);
        int dx=rnd((r.v-p.vx)*scale*.018f),dy=rnd(p.vy*scale*.021f);
        line(x,j,x+dx,j+dy,p.life>.08f?0xff42:0xfc20);
        dot(x,j,p.life>.12f?white:0xff82);
    }
    if(r.contact&&r.v>.65f&&page!=Failed){
        int x=rnd(rx+(r.scrapeX-r.x)*scale),j=rnd(ry+(r.camY-r.scrapeY)*scale);
        orb(x,j-1,2,0xfcc0);orb(x,j-1,1,white);
    }
    char b[32],time[20];
    clockText(time,rnd(r.clock*100));
    tiny(3,1,"Race time:",white,-1);tiny(51,1,time,gold,-1);
    auto best=profile.bestTime[profile.track];
    clockText(time,best);tiny(3,11,"Best time:",white,-1);tiny(51,11,best?time:"-:--.--",white,-1);
    float distance=r.fell?r.fallX:r.x;
    snprintf(b,sizeof b,"%dm / %dm",int(distance>0?distance:0),rnd(finish()));
    tiny(237,1,b,white,1);
    snprintf(b,sizeof b,"Wheelie %dm",int(r.chain));tiny(237,11,b,r.armed?gold:white,1);
    icon(profile.mph,208,104);
    int speed=rnd(r.v*(profile.mph?2.237f:3.6f));
    gauge(208,106,24,r.v*3.6f/200);
    snprintf(b,sizeof b,"%d",speed);text(208,117,b);
    if(page==Run&&r.start){
        for(int i=0;i<2;++i){
            int x=62+i*49,w=i?58:45;
            bool active=profile.freeMode==i;
            for(int j=0;j<17;++j)rect(x,116+j,w,1,shade(active?0x259c:0x528b,32-abs(j-5)));
            border(x,116,w,17,active?gold:0x18a3);
            text(x+w/2,119,i?"Freeplay":"Race",active?gold:white);
        }
        tiny(116,104,r.ignition?(profile.freeMode?"W: Gas":"W + Space: Wheelie"):"E: Engine off",gold);
    }
    if(page!=Run&&(page!=Failed||!r.fell||elapsed>.95f)){
        rect(34,40,172,54,0x198c);border(34,40,172,54,white);
        text(120,43,page==Paused?"Paused":page==Failed?(r.fell?"Try again":"Front wheel down"):r.newTime?"New Record!":"Finish!",gold);
        snprintf(b,sizeof b,"Best wheelie: %dm",int(r.longest));text(120,56,b);
        text(120,68,page==Paused?"P: Resume   R: Restart":"Enter: Try again");
        text(120,80,"Back: Garage");
    }
}
