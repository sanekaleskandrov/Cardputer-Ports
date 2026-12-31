// SD banks are indexed once. Keep the current panorama and one overlay in RAM.
struct Image{u32 off;u16 w,h;};
Image pics[3200];
alignas(4) u16 panorama[312*135],layer[312*135];
FILE *art,*artTail,*audio,*lines;
u32 splitOffset;
int bgID=-1,layerID=-1;
// Avoid re-reading the desk and map on every idle LCD refresh.
alignas(4) u16 pinned[2][11520];
int cachedPin[]={-1,-1};
Clip clips[312],channels[4],captions;
int bg=-1,ambient=-1,voice=-1,captionAt;
struct Caption{u32 start,end;char words[4][39];}caption;
static_assert(sizeof(Caption)==164);
bool openMedia(){
    art=fopen(BASE "ART0.BIN","rb");artTail=fopen(BASE "ART1.BIN","rb");
    if(!art||!artTail||fseek(art,0,SEEK_END))return false;
    splitOffset=ftell(art);
    audio=fopen(BASE "AUDIO.BIN","rb");lines=fopen(BASE "SUBS.BIN","rb");
    if(!lines||!readAt(art,0,pics,sizeof pics)||!readAt(audio,0,clips,sizeof clips)||!pics[3199].off)return false;
    for(auto p:pics)if(p.w>312||p.h>135)return false;
    return true;
}
void play(int id){channels[2]=clips[id];}
void speak(int id,int sub=-1){
    voice=id;channels[1]=id<0?Clip{}:clips[id];captionAt=0;caption={};captions={};
    if(id>=0)readAt(lines,8*(512*s.en+(sub<0?id:sub)),&captions,8);
}
void music(int id,int extra=-1){
    if(id!=bg){bg=id;channels[0]={};}
    if(extra!=ambient){ambient=extra;channels[3]={};}
}
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    static int16_t output[2048];
    static int8_t pcm[4][512];
    int take[4]={};
    bool pause=page==Paused||(page==Help&&helpBack==Paused);
    for(int j=0;j<4;j++){
        auto& ch=channels[j];
        int loop=j==0?bg:j==3?ambient:-1;
        if(!ch.size&&loop>=0)ch=clips[loop];
        int n=pause?0:min(512,int(ch.size));
        if(n&&readAt(audio,ch.offset,pcm[j],n))take[j]=n;
    }
    int gains[]={s.music*10,s.vol*28,s.vol*24,s.vol*10};
    for(int i=0;i<512;i++){
        int val=0;
        for(int j=0;j<4;j++)if(i<take[j])val+=pcm[j][i]*gains[j];
        for(int j=0;j<4;j++)output[4*i+j]=clamp(val,-32767,32767);
    }
    if(effectSamples(output,1024))for(int j=0;j<4;j++){
        channels[j].offset+=take[j];channels[j].size-=take[j];
    }
}
void subtitles(){
    if(!s.subs||voice<0||!channels[1].size||!captions.size)return;
    unsigned msec=(clips[voice].size-channels[1].size)/8;
    while(msec>=caption.end&&unsigned(captionAt)<captions.size){
        if(!readAt(lines,captions.offset+164*captionAt++,&caption,164)){captions={};return;}
        for(auto& q:caption.words)q[38]=0;
    }
    if(msec<caption.start||msec>=caption.end)return;
    int y=H-10;
    for(int j=3;j>=0;j--)if(*caption.words[j]){
        fill(0,y-1,W,10,0);center(y,caption.words[j],white);y-=9;
    }
}
void image(int id,int x,int y,int w=0,int h=0,bool base=false,int slot=-1){
    auto p=pics[id];if(!p.off||!p.w||!p.h)return;
    if(slot>=0&&p.w*p.h>11520)slot=-1;
    auto buf=slot>=0?pinned[slot]:base?panorama:layer;
    int& cached=slot>=0?cachedPin[slot]:base?bgID:layerID;
    if(cached!=id){
        cached=-1;
        // The bank is split between frames, keeping the original image offsets.
        bool tail=p.off>=splitOffset;
        if(!readAt(tail?artTail:art,tail?p.off-splitOffset:p.off,buf,2*p.w*p.h))return;
        cached=id;
    }
    if(!w)w=p.w;
    if(!h)h=p.h;
    int start=max(-x,0),end=min(W-x,w);
    if(start>=end)return;
    int dx=(p.w<<16)/w;
    for(int j=max(-y,0);j<min(H-y,h);j++){
        auto row=buf+(j*p.h/h)*p.w;
        if(base&&w==p.w)memcpy(&screen[y+j][x+start],row+start,2*(end-start));
        else for(int i=start,u=dx*start;i<end;i++,u+=dx){
            u16 c=row[u>>16];if(c)screen[y+j][x+i]=c;
        }
    }
}
void backdrop(int id){image(id,0,0,W,H,true);}
void mid(int id,int w,int h,int x=120,int y=67){image(id,x-w/2,y-h/2,w,h);}
void fit(int id,int w=232,int h=113,int x=120,int y=66){
    auto p=pics[id];if(!p.w||!p.h)return;
    float r=min(float(w)/p.w,float(h)/p.h);mid(id,max(1,int(p.w*r)),max(1,int(p.h*r)),x,y);
}
void stripe(int y,const char* label,u16 color=white){
    int w=strlen(label)*6+6;fill(120-w/2,y-1,w,10,0);center(y,label,color);
}
void digits(int x,int y,int v,u16 col=white){
    char t[]={char(48+v/10%10),char(48+v%10),0};text(x,y,t,col);
}
void timer(int x,int y,int tenth){
    num(x,y,tenth/600,white);text(x+6,y,":",white);digits(x+12,y,tenth/10%60);
    text(x+24,y,".",white);num(x+30,y,tenth%10,white);
}
