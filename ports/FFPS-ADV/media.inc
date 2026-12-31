// SD banks are indexed once. Keep the current panorama and one overlay in RAM.
struct Image{u32 off;u16 w,h;};
Image pics[3200];
alignas(4) u16 panorama[240*135],layer[240*135];
FILE *art,*audio,*lines;
int bgID=-1,layerID=-1;
// Ring cache for sprites and catalogue thumbnails.
alignas(4) u16 small[23040];
struct Entry{int id,at,n;} cache[32];
int head,freeAt;
Clip clips[312],channels[4],captions;
int bg=-1,ambient=-1,voice=-1,captionAt;
bool holdVoice();
struct Caption{u32 start,end;char words[4][39];}caption;
static_assert(sizeof(Caption)==164);
bool openMedia(){
    art=fopen(BASE "art.bin","rb");audio=fopen(BASE "audio.bin","rb");lines=fopen(BASE "subs.bin","rb");
    if(!lines||!readAt(art,0,pics,sizeof pics)||!readAt(audio,0,clips,sizeof clips)||!pics[2748].off||!clips[263].size)return false;
    if(!pics[2800].off||!pics[3080].off)return false;
    for(auto p:pics)if(p.w>240||p.h>135)return false;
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
#ifndef __XTENSA__
FILE* wave;
int samplesDue;
#endif
void mix(){
#ifdef __XTENSA__
    if(!FX::canMix())return;
#else
    if(samplesDue<1024)return;
    samplesDue-=1024;
#endif
    static int16_t output[2048];
    static int8_t pcm[4][512];
    int take[4]={};
    bool pause=paused;
    for(int j=0;j<4;j++){
        auto& ch=channels[j];
        int loop=j==0?bg:j==3?ambient:-1;
        if(!ch.size&&loop>=0)ch=clips[loop];
        int n=pause||(j==1&&holdVoice())?0:min(512,int(ch.size));
        if(n&&readAt(audio,ch.offset,pcm[j],n))take[j]=n;
    }
    int gains[]={s.music*10,s.vol*28,s.vol*24,s.vol*10};
    for(int i=0;i<512;i++){
        int val=0;
        for(int j=0;j<4;j++)if(i<take[j])val+=pcm[j][i]*gains[j];
        for(int j=0;j<4;j++)output[4*i+j]=clamp(val,-32767,32767);
    }
#ifndef __XTENSA__
    if(wave)fwrite(output,1,sizeof output,wave);
#endif
    if(effectSamples(output,1024))for(int j=0;j<4;j++){
        channels[j].offset+=take[j];channels[j].size-=take[j];
    }
}
void subtitles(){
    if((!s.subs&&!(s.settings&8))||voice<0||!channels[1].size||!captions.size)return;
    unsigned msec=(clips[voice].size-channels[1].size)/8;
    while(msec>=caption.end&&unsigned(captionAt)<captions.size){
        if(!readAt(lines,captions.offset+164*captionAt++,&caption,164)){captions={};return;}
        for(auto& q:caption.words)q[38]=0;
    }
    if(msec<caption.start||msec>=caption.end)return;
    int y=H-10;
    if(page==Tape)y=recPaper()?126:110;
    if(page==Alley||page==Result)y=112;
    if(page==Shop||page==Office){
        int rows=0;for(auto& row:caption.words)if(*row)rows++;
        y=(page==Shop?1:9)+9*(rows-1);
    }
    for(int j=3;j>=0;j--)if(*caption.words[j]){
        fill(0,y-1,W,10,0);center(y,caption.words[j],white);y-=9;
    }
}
void image(int id,int x,int y,int w=0,int h=0,bool base=false){
    auto p=pics[id];if(!p.off||!p.w||!p.h)return;
    if(x>=W||y>=H||x+(w?w:p.w)<=0||y+(h?h:p.h)<=0)return;
    auto buf=base?panorama:layer;
    int& cached=base?bgID:layerID;
    int n=p.w*p.h;
    if(!base&&n<7000){
        Entry* hit=nullptr;
        for(auto& q:cache)if(q.n&&q.id==id)hit=&q;
        if(!hit){
            if(freeAt+n>23040)freeAt=0;
            for(auto& q:cache)if(q.at<freeAt+n&&q.at+q.n>freeAt)q.n=0;
            if(!readAt(art,p.off,small+freeAt,n*2))return;
            hit=&cache[head++%32];*hit={id,freeAt,n};freeAt+=n;
        }
        buf=small+hit->at;
    }else if(cached!=id){
        cached=-1;
        if(!readAt(art,p.off,buf,2*p.w*p.h))return;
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
void sprite(int id,int x,int y){image(id,x-pics[id].w/2,y-pics[id].h/2);}
void cursor(int x,int y){image(1556,x-3,y-3,6,7);}
void helpy(int x,int bottom){
    int id=2964+int(age*8)%15;
    image(id,x-pics[id].w/2,bottom-pics[id].h);
}
// 3 x 5 glyphs for the computer's 81 x 69 display and numeric readouts.
void tiny(int x,int y,const char* str,u16 col=white){
    constexpr char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./:$?!+<>";
    constexpr u16 bits[]={
        025755,065656,034443,065556,074647,074644,034553,055755,072227,
        011152,055655,044447,057755,057775,025552,065644,025573,065655,
        034217,072222,055557,055552,055775,055255,055222,071247,
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        000700,000002,011244,002020,036236,061202,022202,002720,012421,042124};
    for(;*str;str++,x+=4){
        const char* at=strchr(chars,*str);if(!at)continue;
        int v=bits[at-chars];
        for(int j=4;j>=0;j--)for(int k=2;k>=0;k--,v>>=1)
            if((v&1)&&unsigned(x+k)<W&&unsigned(y+j)<H)screen[y+j][x+k]=flip(col);
    }
}
void smallNum(int right,int y,int n,u16 c=white,bool dollar=false){
    char buf[12];int i=11;buf[i]=0;n=max(0,n);
    do{buf[--i]='0'+n%10;n/=10;}while(n);
    if(dollar)buf[--i]='$';
    tiny(right-4*(11-i),y,buf+i,c);
}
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
