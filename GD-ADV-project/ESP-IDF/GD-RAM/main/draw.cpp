#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace gd {
namespace {
using Pixel=uint16_t;
constexpr int W=Width, H=Height;
constexpr Pixel rgb(int r,int g,int b) {
    return ((r&248)<<8) | ((g&252)<<3) | (b>>3);
}
constexpr Pixel white=65535, ink=rgb(5,9,34), lime=rgb(156,255,36), gold=rgb(255,215,42);
constexpr Pixel aqua=rgb(100,253,255), dim=rgb(160,205,247);
constexpr Pixel color(uint32_t c) { return rgb(c>>16,(c>>8)&255,c&255); }
inline Pixel mix(Pixel a,Pixel b,unsigned n) {
    const uint32_t mask=0x07e0f81f;
    uint32_t l=(a|(uint32_t(a)<<16))&mask, r=(b|(uint32_t(b)<<16))&mask;
    uint32_t v=(l+(((r-l)*n)>>5))&mask;
    return v|(v>>16);
}
inline int px(float x) { return (int)(x*(11.f/30)+2048.5f)-2048; }
inline int lo(int a,int b) { return a<b?a:b; }
inline int hi(int a,int b) { return a>b?a:b; }
inline int mod(int a,int b) { int r=a%b; return r<0?r+b:r; }
inline int bounce(int t,int half) {
    int v=mod(t,half*2);
    return v<half ? v:2*half-v;
}
int colorChannel(uint32_t base,uint32_t goal,int k,int shift) {
    int a=(base>>shift)&255, b=(goal>>shift)&255;
    return a+(b-a)*k/256;
}
uint32_t sample(const Tint* colors, int size,float x) {
    uint32_t value=colors[0].rgb;
    for (int i=1;i<size && colors[i].x<=x;++i) {
        const auto& c=colors[i];
        int k=c.ticks ? lo(int((x-c.x)*256/(baseSpeed*.9f*.25f*c.ticks)),256):256;
        value=(colorChannel(value,c.rgb,k,16)<<16)|(colorChannel(value,c.rgb,k,8)<<8)|colorChannel(value,c.rgb,k,0);
    }
    return value;
}

// 5x7 pixel lettering for the hardware controls at native 240x135 resolution.
const uint8_t glyphs[][5]={
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
    {54,73,73,73,54},{38,73,73,73,62},{99,19,8,100,99},{64,32,16,8,4},
    {8,8,8,8,8},{8,8,62,8,8},{0,0,96,0,0},{0,0,54,0,0}
};
const char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789%/-+.:";
#include "badges.inc"

class Canvas {
    Pixel* p;
    Pixel tint[256];
    Pixel costume[256];
    uint8_t opacity[256];
    Pixel bodyColor,detailColor,glowColor;
    void setPaint(uint32_t c1,uint32_t c2,uint32_t light) {
        bodyColor=color(c1);
        detailColor=color(c2);
        glowColor=color(light);
        for (int i=0;i<256;++i) {
            uint32_t v=ui::masks[i];
            int f=v>>24,s=(v>>16)&255,w=(v>>8)&255;
            auto channel=[&](int bit) {
                return lo(255,w+((int((c1>>bit)&255)*f+int((c2>>bit)&255)*s+127)/255));
            };
            opacity[i]=((v&255)+4)/8;
            costume[i]=rgb(channel(16),channel(8),channel(0));
        }
    }
    void palette(uint32_t color, int ambient) {
        int r=color>>16, g=(color>>8)&255, b=color&255;
        for (int i=0;i<256;++i) {
            int br=ambient+i*(255-ambient)/255;
            tint[i]=rgb(lo(255,5+r*br/255),lo(255,6+g*br/255),lo(255,14+b*br/255));
        }
    }
    void dot(int x,int y,Pixel c,int alpha=32) {
        if (unsigned(x)>=W || unsigned(y)>=H) return;
        Pixel& d=p[x+y*W];
        d=alpha>=32 ? c:mix(d,c,alpha);
    }
    void badge(int index,int x,int y) {
        const auto& spec=badgeInfo[index];
        const auto* pixels=badgeArt+spec[0];
        x-=spec[1]/2;y-=spec[2]/2;
        for(int j=0;j<spec[2];++j)for(int i=0;i<spec[1];++i){
            int k=*pixels++;
            if(k)dot(x+i,y+j,badgeColors[k]);
        }
    }
    void box(int x,int y,int w,int h,Pixel color,int alpha=32) {
        int l=hi(0,x), r=lo(W,x+w), top=hi(0,y), bottom=lo(H,y+h);
        if (l>=r || top>=bottom) return;
        for (int j=top;j<bottom;++j) {
            Pixel* dst=p+j*W;
            if (alpha>=32) for (int i=l;i<r;++i) dst[i]=color;
            else for (int i=l;i<r;++i) dst[i]=mix(dst[i],color,alpha);
        }
    }
    void roundBox(int x,int y,int w,int h,Pixel color,int a=32) {
        box(x+3,y,w-6,1,color,a);
        box(x+1,y+1,w-2,2,color,a);
        box(x,y+3,w,h-6,color,a);
        box(x+1,y+h-3,w-2,2,color,a);
        box(x+3,y+h-1,w-6,1,color,a);
    }
    void halo(int x,int y,int radius,Pixel c,int strength) {
        if (x<-radius || x>W+radius || y<-radius || y>H+radius) return;
        int rr=radius*radius;
        for (int j=hi(0,y-radius);j<lo(H,y+radius+1);++j) {
            int h2=rr-(y-j)*(y-j);
            for (int i=hi(0,x-radius);i<lo(W,x+radius+1);++i) {
                int k=h2-(x-i)*(x-i);
                if (k>0) {
                    int amount=strength*k/rr;
                    dot(i,j,c,amount*amount/strength);
                }
            }
        }
    }
    static inline void composite(Pixel& dst,uint16_t src) {
        int a=src>>12;
        if (!a) return;
        int r=(src>>8)&15, g=(src>>4)&15, b=src&15;
        Pixel c=rgb(r*17,g*17,b*17);
        dst=a==15 ? c:mix(dst,c,2*a+1);
    }
    void image(const Sprite& s,int cx,int cy,int flags=0) {
        int w=s.w, h=s.h;
        int rw=flags&1?h:w, rh=flags&1?w:h;
        int x=cx-rw/2,y=cy-rh/2;
        int x0=hi(0,-x), y0=hi(0,-y), x1=lo(rw,W-x), y1=lo(rh,H-y);
        if (x0>=x1 || y0>=y1) return;
        const auto* pixels=spritePixels(s);
        if (!pixels) return;
        int dx=1,dy=w,origin=0;
        if (flags&4) { origin+=w-1; dx=-1; }
        if (flags&8) { origin+=(h-1)*w; dy=-w; }
        switch (flags&3) {
        case 1: { origin+=dy*(h-1); int t=dx; dx=-dy; dy=t; break; }
        case 2: origin+=dx*(w-1)+dy*(h-1); dx=-dx; dy=-dy; break;
        case 3: { origin+=dx*(w-1); int t=dx; dx=dy; dy=-t; break; }
        }
        for (int j=y0;j<y1;++j) {
            Pixel* dst=p+(y+j)*W+x+x0;
            int idx=origin+j*dy+x0*dx;
            for (int i=x0;i<x1;++i,idx+=dx) composite(*dst++,pixels[idx]);
        }
    }
    void spin(const Sprite& s,int x,int y,float angle,bool flip=false) {
        float rad=angle*.0174532925f;
        int sn=int(sinf(rad)*256), cs=int(cosf(rad)*256);
        const auto* pixels=spritePixels(s);
        if (!pixels) return;
        int r=(s.w+s.h)/2;
        for(int j=-r;j<=r;++j) {
            if (unsigned(y+j)>=H) continue;
            for (int i=-r;i<=r;++i) {
                int u=(i*cs+j*sn+s.w*128)>>8, v=(j*cs-i*sn+s.h*128)>>8;
                if (unsigned(u)>=unsigned(s.w) || unsigned(v)>=unsigned(s.h) || unsigned(x+i)>=W) continue;
                if (flip) v=s.h-1-v;
                composite(p[(y+j)*W+x+i],pixels[v*s.w+u]);
            }
        }
    }
    // Sample packed multi-colour masks directly from flash. Coordinates refer to pixel centres.
    void mask(const ui::Picture& pic,int x,int y,int size,float angle=0,bool flip=false,bool fixed=false) {
        int span=hi(pic.w,pic.h), step=(span<<9)/size;
        int sn=0,cs=step;
        if (angle!=0) {
            float rad=angle*.0174532925f;
            sn=int(sinf(rad)*step);
            cs=int(cosf(rad)*step);
        }
        int reach=angle!=0 ? (size*3+3)/4 : (size+1)/2;
        const uint8_t* src=ui::readMask(pic);
        if (!src) return;
        for (int j=hi(-reach,-y);j<=lo(reach,H-1-y);++j) {
            int i=hi(-reach,-x);
            int u=(2*i+1-size%2)*cs+(2*j+1-size%2)*sn+(pic.w<<9);
            int v=(2*j+1-size%2)*cs-(2*i+1-size%2)*sn+(pic.h<<9);
            for (;i<=lo(reach,W-x-1);++i,u+=2*cs,v-=2*sn) {
                int sx=u>>10,sy=v>>10;
                if (unsigned(sx)>=pic.w || unsigned(sy)>=pic.h) continue;
                int index=src[(flip ? pic.h-1-sy:sy)*pic.w+sx];
                int a=opacity[index];
                if (a) dot(x+i,y+j,fixed?color(ui::masks[index]>>8):costume[index],a);
            }
        }
    }
    void avatar(const Profile& profile,int form,int idx,int x,int y,int size,float angle=0,bool flip=false,bool lit=false) {
        if (lit && ((profile.settings&Glow) || profile.colors[0]==15))
            halo(x,y,size*9/10,glowColor,31);
        if (form==ui::ShipArt || form==ui::UFO) {
            int dy=form==ui::ShipArt?size/4:size/8;
            float rad=angle*.0174532925f;
            int sign=flip?-1:1;
            int dx=int(sign*dy*sinf(rad)),h=int(sign*dy*cosf(rad));
            mask(ui::pictures[profile.chosen[0]],x+dx-1,y-h,hi(5,size*9/20),angle,flip);
            if (form==ui::ShipArt) { x-=dx/2; y+=h/2; }
        }
        mask(ui::pictures[ui::starts[form]+idx],x,y,size,angle,flip,form>=ui::Trail);
    }
    void cursor(int x,int y,int w,int h,Pixel c=white) {
        for (int k=0;k<4;++k) {
            int sx=k&1?x+w/2:x-w/2, sy=k&2?y+h/2:y-h/2;
            int l=sx-(k&1?4:0),t=sy-(k&2?4:0);
            box(l-1,sy-1,7,3,ink,18);
            box(sx-1,t-1,3,7,ink,18);
            box(l,sy,5,1,c);
            box(sx,t,1,5,c);
        }
    }
    void frame(int x,int y,int w,int h,int art=0) {
        const auto& s=ui::panelArt[art];
        const auto* pixels=spritePixels(s);
        if (!pixels) return;
        for (int j=hi(0,-y);j<lo(H-y,h);++j) {
            int sy=j<8?j:j>=h-8?s.h+j-h:s.h/2;
            for (int i=hi(0,-x);i<lo(W-x,w);++i) {
                int sx=i<8?i:i>=w-8?s.w+i-w:s.w/2;
                composite(p[(j+y)*W+x+i],pixels[sy*s.w+sx]);
            }
        }
    }
    void text(const char* line,int x,int y,Pixel color,bool centered=true) {
        if (centered) x-=(int(strlen(line))*6-1)/2;
        for (;*line;++line,x+=6) {
            auto c=strchr(chars,*line);
            if (!c) continue;
            const auto& g=glyphs[c-chars];
            for (int pass=1;pass>=0;--pass) for (int i=0;i<5;++i)
                for(int j=0;j<7;++j) if (g[i]&(1<<j)) dot(x+i,y+j+pass,pass?ink:color);
        }
    }
    void goldLabel(const char* label,int x,int y) {
        int w=0;
        for (const char* q=label;*q;++q) {
            const char* c=strchr(chars,*q);
            w+=(c && c-chars<36)?ui::letter[c-chars].w-1:4;
        }
        x-=w/2;
        for (;*label;++label) {
            const char* c=strchr(chars,*label);
            if (!c || c-chars>=36) { x+=4; continue; }
            const auto& s=ui::letter[c-chars];
            image(s,x+s.w/2,y);
            x+=s.w-1;
        }
    }
    int digits(int n,int x,int y,bool percent=false) {
        char buf[12];
        snprintf(buf,sizeof buf,"%d",n);
        for (const char* q=buf; *q; ++q) {
            const Sprite& s=numbers[*q-'0'];
            image(s,x+s.w/2,y);
            x+=s.w-1;
        }
        if (percent) image(numbers[10],x+numbers[10].w/2,y);
        return x;
    }
    void sky(uint32_t color,int shift,int rise) {
        palette(color,72);
        int sx=mod(shift,192);
        for (int y=0;y<H;++y) {
            int row=mod(y+rise,192);
            const uint16_t* ids=skyIndex+(row>>2)*48;
            const uint8_t* src=skyPatterns+(row&3)*4;
            Pixel* d=p+y*W;
            int col=sx;
            for (int x=0;x<W;++x) {
                d[x]=tint[src[ids[col>>2]*16+(col&3)]];
                if (++col==192) col=0;
            }
        }
    }
    void floor(int y,int scroll,uint32_t color,bool upside=false) {
        if ((!upside && y>=H) || (upside && y<0)) return;
        palette(color,25);
        int sx=mod(scroll,48);
        for (int j=upside ? 0:hi(y,0); j<(upside ? lo(H,y+1):H); ++j) {
            int offset=upside?y-j:j-y;
            const uint8_t* from=groundTile+(offset%48)*48;
            int col=sx;
            for (int x=0;x<W;++x) {
                p[j*W+x]=tint[from[col]];
                if (++col==48) col=0;
            }
        }
        box(0,y,W,1,white);
        box(0,y+(upside?-1:1),W,1,white,10);
    }
    void medals(int mask,int x,int y) {
        for (int i=0;i<3;++i) image(mask&(1<<i)?coin:emptyCoin,x+(i-1)*15,y);
    }
    void bar(int x,int y,int w,int h,int percent,Pixel c) {
        box(x,y,w,h,ink);
        box(x+1,y+1,w-2,h-2,white,10);
        box(x+1,y+1,(w-2)*percent/100,h-2,c);
        box(x+1,y+1,(w-2)*percent/100,1,white,14);
    }
    void menuBackground(const Game& g,uint32_t scene,int ground);
    void mainMenu(const Game& g);
    void selectLevel(const Game& g);
    void garage(const Game& g);
    void paints(const Game& g);
    void hub(const Game& g);
    void settings(const Game& g);
    void panel(const Game& g);
    void editor(const Game& g);
    void trail(const Game& g,int x,int y,int cam);

    void world(const Game& g) {
        const Level& l=g.level();
        const Player& v=g.player;
        int t=v.tick, x=62;
        int playerPixel=px(v.x), scroll=playerPixel-x, cam=H+px(g.camera);
        int y=cam-px(v.y);
        const uint32_t bg=sample(l.sky,l.skySize,v.x), ground=sample(l.ground,l.groundSize,v.x);
        const auto& profile=g.profile;
        const int flags=profile.settings;
        if (flags&Background) sky(bg,scroll/5,-px(g.camera)/7);
        else box(0,0,W,H,mix(ink,color(bg),17));
        int a=v.near, b=v.near;
        while (a>0 && l.objects[a-1].x>v.x-254) --a;
        while (b<l.size && l.objects[b].x<v.x+555) ++b;
        for (int layer=0;layer<=2;++layer) {
            for (int i=a;i<b;++i) {
                const Object& o=l.objects[i];
                int id=o.id;
                int order=(isPortal(id)||isPad(id)||isOrb(id)||id==142) ? 2:
                          (isSolid(id)||id==8||id==39||id==103) ? 1:0;
                if (order!=layer) continue;
                int cx=px(o.x)-scroll,cy=cam-px(o.y);
                if (cx < -30 || cx>=W+30 || cy < -30 || cy>=H+30) continue;
                if (id==142) {
                    if ((v.coins>>(o.flags>>4))&1) continue;
                    if (!g.custom && ((g.profile.coins[g.profile.selected]>>(o.flags>>4))&1)) {
                        image(emptyCoin,cx,cy);
                        continue;
                    }
                    cy+=bounce(t/20,2)-1;
                    halo(cx,cy,14,gold,16);
                } else if (isOrb(id) || isPad(id)) {
                    Pixel c=(id==67||id==84)?aqua:id>=140?rgb(255,48,185):gold;
                    halo(cx,cy,12+bounce(t/14,3),c,17);
                    if (flags&Particles) for(int k=0;k<5;++k) {
                        int py=mod(t/4+5*k,16);
                        dot(cx+mod(k*11,16)-8,cy+(isOrb(id)?7:0)-py,c,26-py);
                    }
                } else if (isPortal(id)) {
                    halo(cx,cy,19,id==11?gold:id==13?rgb(255,81,234):aqua,12);
                }
                image(scenery[id],cx,cy,o.flags);
            }
        }
        int end=px(l.finish)-scroll;
        if (end<W+18) {
            box(end-7,0,15,H,lime,6);
            box(end-3,0,7,H,lime,10);
            box(end,0,2,H,white);
        }
        floor(cam-px(v.bottom),scroll,ground);
        if (!freeRun(v.mode)) floor(cam-px(v.ceiling()),scroll,ground,true);
        if (g.training && g.markCount) {
            const auto& mark=g.marks[g.markCount-1];
            image(checkpoint,px(mark.x)-scroll,cam-px(mark.y)-14);
        }
        if (g.screen==Broken) {
            int fx=profile.chosen[ui::Explosion];
            if (fx && g.age<120 && (flags&Particles)) {
                halo(x,y,30,detailColor,hi(1,28-g.age/4));
                mask(ui::bursts[fx-1][g.age/20],x,y,22+g.age/3);
            }
            if (g.age<150 && (flags&Particles)) for (int k=0;k<(fx?14:36);++k) {
                int dx=(k*43%61)-30, dy=(k*59%67)-36;
                int n=hi(1,4-g.age/45);
                box(x+dx*g.age/52,y+dy*g.age/54+g.age*g.age/900,n,n,(k%3)?bodyColor:detailColor,hi(1,32-g.age/5));
            }
            if (g.age<55) halo(x,y,24,white,hi(1,28-g.age/2));
        } else {
            if ((flags&Trace) || v.mode==Wave) trail(g,x,y,cam);
            if (flags&Particles) for (int i=0;i<9;++i) {
                int d=mod(t/2+i*11,29);
                int rise=mod(t/5+i*19,7)-3;
                int tailY=v.grounded && v.mode!=Ship ? 4-(i%3) : int(v.vy*d*.13f);
                box(x-6-d,y+tailY+rise,2,2,(i&1)?detailColor:bodyColor,29-d);
            }
            if (g.flash>0) halo(x,y,17,gold,g.flash);
            if (flying(v.mode) && v.held) {
                if (profile.fire) spin(ui::flames[profile.fire*6+t/9%6],x-12,y+int(v.vy),v.angle-90);
                else { halo(x-10,y+int(v.vy),8,gold,23); box(x-12,y+int(v.vy)-1,6,2,gold); }
            }
            const int size[]={12,18,14,17,11,13,14,14,16};
            avatar(profile,v.mode,profile.chosen[v.mode],x,y,size[v.mode],v.angle,v.mode!=Cube && v.inverted,true);
        }
        if (v.mirrored) {
            for (int j=0;j<H;++j) for (int i=0;i<W/2;++i) {
                Pixel &a=p[j*W+i], &b=p[j*W+W-1-i], old=a; a=b; b=old;
            }
        }
        if (g.fade>0 && (flags&PortalFlash)) box(0,0,W,H,white,g.fade/3);
        if (v.x<495 && !g.demo && (flags&Attempts)) {
            image(attempt,104-playerPixel,44);
            digits(g.tries,135-playerPixel,44);
        }
        if (flags&Bar) bar(60,5,108,5,v.percent(l),g.training?aqua:lime);
        if (flags&Percent) digits(v.percent(l),flags&Bar?172:108,8,true);
        halo(231,9,10,ink,17);
        box(228,6,2,7,white,25); box(232,6,2,7,white,25);
        if (g.training || g.demo || g.versus || g.custom) {
            roundBox(3,3,53,12,ink,23);
            text(g.demo?"DEMO":g.training?"PRACTICE":g.versus==1?"P1":g.versus?"P2":g.onlineMap?"ONLINE":"TEST",29,5,aqua);
        }
        if (g.markerHint>0) {
            char msg[18];
            snprintf(msg,sizeof msg,"CHECKPOINT %d",g.markCount);
            text(msg,120,20,aqua);
        }
        if (g.screen==Broken && g.age>135 && !(flags&AutoRetry)) text("SPACE TO RETRY",120,55,white);
        if (g.screen==Pause || g.screen==Victory) {
            bool done=g.screen==Victory;
            box(0,0,W,H,ink,21);
            roundBox(15,9,210,117,ink,24);
            image(done?complete:paused,120,26);
            if (g.onlineMap) text(g.built.name,120,45,lime);
            else image(g.custom?ui::normalText[0]:names[g.profile.selected],120,49);
            if (g.custom&&!g.onlineMap) image(ui::titles[g.profile.body],78,67);
            else medals(v.coins,78,67);
            digits(v.percent(l),146,67,true);
            if (done) {
                text(g.demo?"DEMO":g.training?"PRACTICE":"NORMAL MODE",120,85,lime);
                text(g.custom?"ENTER BACK    SPACE RETRY":"ENTER NEXT    SPACE RETRY",120,106,white);
            } else {
                image(home,56,89);
                image(resume,120,89);
                if (!g.versus) image(restart,184,89);
                text("BACK",56,104,white);
                text("ENTER",120,104,lime);
                if (!g.versus) text("R",184,104,white);
                text(g.versus?"VERSUS":g.training?"Z SET   X UNDO   P NORMAL":"P PRACTICE    M AUDIO",120,115,aqua);
            }
        }
    }
public:
    explicit Canvas(Pixel* output) : p(output) {}
    void draw(const Game& g) {
        if (g.age==-1) {
            sky(0x0b54df,0,0);
            box(0,49,W,38,ink,23);
            text("GEOMETRY DASH",120,55,lime);
            text("LOADING FROM MICROSD",120,72,white);
            return;
        }
        if (g.front()) menuCache();
        if (g.missingCatalog) {
            sky(0x134adc,0,0);
            text("GD RAM",120,27,lime);
            text("CHECK MICROSD",120,55,gold);
            text("/GDADV  ICONS AND RAMDATA",120,72,white);
            text("BACKSPACE TO RESTART",120,97,aqua);
            return;
        }
        const auto& colors=g.profile.colors;
        setPaint(ui::paint[colors[0]],ui::paint[colors[1]],ui::paint[colors[2]]);
        Screen base=g.screen==Panel?g.parent:g.screen;
        if (base==Settings) base=g.settingsOrigin;
        if (g.screen==Panel && g.page==Search && !communityView().confirm) { panel(g);return; }
        switch (base) {
        case Main: mainMenu(g); break;
        case Select: selectLevel(g); break;
        case Garage: garage(g); break;
        case Palette: paints(g); break;
        case Editor: editor(g); break;
        case Hub: hub(g); break;
        default: world(g); break;
        }
        if (g.screen==Settings) settings(g);
        if (g.screen==Panel) panel(g);
        if (!g.saveOK) text("SD!",12,124,gold);
        if (g.volumeHint>0) {
            roundBox(51,48,138,39,ink,30);
            text(!g.profile.enabled?"MUTE":g.music?"MUSIC + FX":"FX ONLY",120,56,aqua);
            for(int i=0;i<5;++i)
                box(69+21*i,71,18,6,g.profile.enabled && g.profile.volume>i ? lime:dim,23);
        }
    }
};
#include "screens.inc"
}
void Game::draw(uint16_t* output) const { Canvas(output).draw(*this); }
}
