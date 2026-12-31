// PC timecyc.dat: 8 unevenly spaced time keys per weather, 51 fields per key.
struct Gain {int r,g,b;};
Gain worldLight,objectLight,flatLight;
u16 lightColor(u16 c,Gain g){
    return (min(31,((c>>11)*g.r+128)>>8)<<11)|
           (min(63,(((c>>5)&63)*g.g+128)>>8)<<5)|min(31,((c&31)*g.b+128)>>8);
}
u16 lit[16][16],haze,waterTint;
int16_t dayShade[256],nightShade[256];
int faceShade[8],shadowAlpha,forcedWeather=-1;
float sunX,sunY,sunZ,shadowStretch,fogDepth,fogRate,night,groundLight;
float rain,sand;
u8 moon[16*16];
struct Lamp {int16_t x,y,z;u16 color;u8 size,radius;};
Lamp lamps[72];int lampCount;
void loadLights(int i,int j){
    lampCount=0;
    if(room>=0)return;
    for(int y=j-1;y<=j+1;y++){
        u32 row[4];
        if(!readAt(weatherFile,38400+(y*N+i-1)*4,row,sizeof row)){fault="LIGHT INDEX";return;}
        for(int k=0;k<3;k++){
            unsigned bytes=row[k+1]-row[k];
            if(!bytes)continue;
            if(bytes>240||bytes%10){fault="LIGHT DATA";return;}
            int n=min(72-lampCount,int(bytes/10));
            if(n&&!readAt(weatherFile,row[k],lamps+lampCount,n*sizeof(Lamp))){fault="LIGHT READ";return;}
            lampCount+=n;
        }
    }
}
int weatherAt(int hour){
    if(forcedWeather>=0)return forcedWeather;
    // Same regional boundaries as SA; shortened weather sequences on the handheld.
    static constexpr u8 schedule[][12]={
        {0,0,1,1,3,2,0,1,4,3,1,0},{9,7,5,6,6,5,7,8,7,5,6,5},
        {10,11,11,10,10,11,11,10,12,10,11,10},{13,13,14,15,16,15,14,13,14,14,13,13},
        {17,18,18,17,17,18,19,18,17,18,17,17}};
    int region=px>1000&&py>910?2:px> -850&&px<1000&&py>1280?4:
        px< -1430&&py> -580&&py<1430?1:px>250&&py< -850?0:3;
    return schedule[region][(hour/2)%12];
}
struct Sample {int index;float data[51];};
float* cycleSample(int slot,int row){
    static Sample cache[4];
    auto& p=cache[slot];
    if(p.index!=row+1){
        if(!readAt(weatherFile,row*204,p.data,204)){fault="TIMECYCLE";return p.data;}
        p.index=row+1;
    }
    return p.data;
}
void glow(int x,int y,int radius,u16 color,int strength){
    for(int j=max(0,y-radius);j<=min(H-1,y+radius);j++)
        for(int i=max(0,x-radius);i<=min(W-1,x+radius);i++){
            int d=(i-x)*(i-x)+(j-y)*(j-y),r=radius*radius;
            if(d>=r)continue;
            auto& c=pixels()[j*W+i];
            c=blend(c,color,strength*(r-d)/r);
        }
}
void sky(){
    constexpr int hours[]={0,5,6,7,12,19,20,22,24};
    float h=clamp(minutes/60,0.f,23.999f);int key=0;
    while(h>=hours[key+1])key++;
    float t=(h-hours[key])/(hours[key+1]-hours[key]);
    int a=weatherAt(int(h))*8,b=weatherAt(int(h)+1)*8;
    auto p=cycleSample(0,a+key),q=cycleSample(1,a+((key+1)&7));
    auto r=a==b?p:cycleSample(2,b+key),s=a==b?q:cycleSample(3,b+((key+1)&7));
    float v[51],w=h-int(h);
    auto amount=[&](int weather){return room>=0?0.f:(a==weather*8?1-w:0)+(b==weather*8?w:0);};
    rain=amount(8)+amount(16);sand=amount(19);
    for(int i=0;i<51;i++)v[i]=(p[i]+(q[i]-p[i])*t)*(1-w)+(r[i]+(s[i]-r[i])*t)*w;
    auto color=[&](int i){return rgb(clamp(int(v[i]),0,255),clamp(int(v[i+1]),0,255),clamp(int(v[i+2]),0,255));};
    float angle=minutes*pi/720;
    sunX=.7f+sinf(angle);sunY=-.7f;sunZ=.2f-cosf(angle);
    float inv=1/sqrtf(sq(sunX)+sq(sunY)+sq(sunZ));
    sunX*=inv;sunY*=inv;sunZ*=inv;
    night=room>=0?0:clamp(max((6.98f-h)/1.5f,(h-18.5f)/2.5f),0.f,1.f);
    groundLight=clamp(v[29],0.f,1.5f);
    shadowAlpha=clamp(int(v[24]/12),5,21);
    shadowStretch=room>=0?0:clamp((1-sunZ)*1.5f,0.f,1.5f)*(1-night);
    haze=blend(color(12),color(33),8);
    haze=blend(haze,0xe590,int(14*sand));
    float far=clamp(v[27]*.102f,34.f,74.f);
    float start=clamp(far*.38f+v[28]*.066f,15.f,far-5);
    fogDepth=16160/start;fogRate=32.f/(fogDepth-16160/far);
    auto tint=[&](int j){return int(239+v[j]*.55f+v[j+6]*.10f+(v[45+j]-96)*.16f-night*22);};
    worldLight={tint(0),tint(1),tint(2)};
    flatLight={int(worldLight.r*(.88f-.48f*night)),int(worldLight.g*(.88f-.48f*night)),int(worldLight.b*(.88f-.42f*night))};
    auto actor=[&](int j){return int((v[3+j]+v[6+j]*.49f)*(1-night*.37f)+v[j]*.7f);};
    objectLight={actor(0),actor(1),actor(2)};
    if(room>=0){worldLight={265,259,250};objectLight={310,300,280};fogDepth=0;}
    for(int i=0;i<256;i++){
        dayShade[i]=int((1-night)*clamp(10.f-i*.088f,0.f,9.f)*32);
        nightShade[i]=int(night*clamp(25.f-i*.19f,0.f,24.f)*32);
    }
    const float alignment[]={.5f,sunZ,sunX,-sunX,sunY,-sunY,sunZ,0};
    for(int i=0;i<8;i++)faceShade[i]=int((1-night)*clamp(3.2f-5*alignment[i],0.f,7.f));
    u16 top=color(9),base=color(12),water=color(36);
    waterTint=water;
    for(int y=0;y<H;y++){
        int f=clamp(int(32*y/horizon),0,32);
        u16 c=y<horizon?blend(top,base,f):blend(haze,water,clamp(int(y-horizon)*2,0,32));
        std::fill_n(pixels()+y*W,W,room>=0?0x3186:c);
    }
    if(room>=0)return;
    if(night>.4f){
        // World-fixed azimuths: stars scroll with the camera, not the LCD.
        float visibility=night*(1-rain)*(1-sand)*(1-amount(9));
        unsigned seed=151;
        for(int i=0;i<165;i++){
            seed=1664525*seed+1013904223;
            float dx=int(seed&255)-128,dy=int((seed>>8)&255)-128;
            float f=sn*dx+cs*dy;
            if(f<=1)continue;
            int x=int(80+focal*(cs*dx-sn*dy)/f),y=int(horizon)-3-int(seed>>16)%28;
            if(unsigned(x)<W&&unsigned(y)<H){
                auto& c=pixels()[y*W+x];
                c=blend(c,0xffff,int(visibility*(5+(seed>>28))));
            }
        }
    }
    float side=cs*sunX-sn*sunY,forward=sn*sunX+cs*sunY;
    if(forward>.25f&&sunZ>-.06f&&v[21]>.1f){
        int x=int(W*.5f+side*focal/forward),y=int(horizon-sunZ*focal/forward);
        int radius=clamp(int(v[21]*1.3f),2,8);
        glow(x,y,radius*4,color(18),10);glow(x,y,radius,color(15),32);
    }else if(night>.45f&&forward<-.35f){
        int x=int(W*.5f+side*focal/forward),y=int(horizon-17);
        for(int j=0;j<16;j++)for(int i=0;i<16;i++){
            int u=x+i-8,z=y+j-8;
            if(unsigned(u)<W&&unsigned(z)<H){
                auto& c=pixels()[z*W+u];c=blend(c,0xffff,min(32,int(moon[j*16+i]*night*.19f)));
            }
        }
    }
}
Gain localLight(float x,float y,float z){
    Gain g=objectLight;
    if(night<.05f)return g;
    for(int k=0;k<lampCount;k++){
        auto& l=lamps[k];
        if(l.radius<12)continue;
        float d=sq(l.x*.125f-x)+sq(l.y*.125f-y)+sq(l.z*.125f-z-1);
        if(d>110)continue;
        float f=night*groundLight*clamp(1-d/110,0.f,1.f);
        g.r+=int(f*(l.color>>11)*3);g.g+=int(f*((l.color>>5)&63)*1.5f);g.b+=int(f*(l.color&31)*3);
    }
    return {min(420,g.r),min(420,g.g),min(420,g.b)};
}
void precipitation(){
    if(rain+sand<.03f)return;
    unsigned seed=197;
    int drops=int(124*rain+220*sand),t=int(timeGame*98);
    for(int i=0;i<drops;i++){
        seed=1664525*seed+1013904223;
        int phase=(t*(2+(i&3)))>>1;
        bool dust=sand>rain;
        int x=int(((seed>>16)+(dust?phase:phase/5))%W);
        int y=int(((seed&65535)+(dust?phase/12:phase))%H);
        for(int k=0;k<(dust?2:3+(i&1));k++){
            int u=x+(dust?k:k/3),v=y+(dust?0:k);
            if(u>=W||v>=H)continue;
            auto& dst=pixels()[v*W+u];
            dst=blend(dst,dust?0xe5f2:0xbefe,4+int(seed>>30));
        }
    }
}
void lightEffects(){
    if(room>=0||night<.05f)return;
    for(int k=0;k<lampCount;k++){
        auto& l=lamps[k];
        float x=l.x*.125f,y=l.y*.125f,z=l.z*.125f;
        auto lamp=camera(x,y,z);
        if(lamp.z<1||lamp.z>58||fabsf(lamp.x)>lamp.z)continue;
        auto p=project(lamp);
        int a=int(p.x),b=int(p.y);
        if(unsigned(a)<W&&unsigned(b)<H&&depth[b][a]<p.z*1.12f){
            int rad=clamp(int(l.size*2.f/lamp.z),2,8);
            glow(a,b,rad,l.color,int(24*night));glow(a,b,1,0xffff,int(30*night));
        }
        if(l.radius<12||lamp.z>30)continue;
        auto foot=project(camera(x,y,pz));
        int cx=int(foot.x),cy=int(foot.y),rx=clamp(int(l.radius*6.f/lamp.z),3,29),ry=max(2,rx/3);
        for(int j=max(0,cy-ry);j<=min(H-1,cy+ry);j++)for(int i=max(0,cx-rx);i<=min(W-1,cx+rx);i++){
            if(fabsf(depth[j][i]-p.z)>.38f*p.z)continue;
            float d=1-sq(float(i-cx)/rx)-sq(float(j-cy)/ry);
            if(d>0){
                auto& c=pixels()[j*W+i];
                c=blend(c,l.color,clamp(int(12*groundLight*night*d),0,15));
            }
        }
    }
}
