// BinDeck LCD and SD helpers. Pixels are already in display byte order.
#include "font.inc"
constexpr int W=240,H=135;
constexpr u16 ink=0x0841,paper=0xeed6,mint=0x87b2,scarlet=0xfa68,gold=0xfda6,dim=0x94d1;
u16 flip(u16 c){return (c>>8)|(c<<8);}
void fill(int x,int y,int w,int h,u16 c){
    if(x>=W||x+w<=0)return;
    for(int j=max(y,0);j<min(H,y+h);j++)
        std::fill(screen[j]+max(x,0),screen[j]+min(x+w,W),flip(c));
}
void border(int x,int y,int w,int h,u16 c){
    fill(x,y,w,1,c);fill(x,y+h-1,w,1,c);
    fill(x,y,1,h,c);fill(x+w-1,y,1,h,c);
}
void shade(int x,int y,int w,int h){
    for(int j=max(0,y);j<min(H,y+h);j++)for(int i=max(0,x);i<min(W,x+w);i++)
        screen[j][i]=flip((flip(screen[j][i])&0xf7de)>>1);
}
void text(int x,int y,const char* s,u16 c=paper,int scale=1){
    while(*s){
        u8 ch=*s++;
        const char* at=strchr(alphabet,ch);
        bool ru=ch>=128&&ch<160;
        if(ru||at)for(int i=0;i<5;i++){
            int bits=ru?cyrillic[ch-128][i]:letters[at-alphabet][i];
            for(int j=0;bits;j++,bits>>=1)if(bits&1)fill(x+i*scale,y+j*scale,scale,scale,c);
        }
        x+=6*scale;
    }
}
void center(int y,const char* s,u16 c=paper,int x=120,int scale=1){
    text(x-int(strlen(s))*3*scale,y,s,c,scale);
}
void num(int x,int y,unsigned n,u16 c=paper){
    char buf[12];int i=11;buf[i]=0;
    do{buf[--i]='0'+n%10;n/=10;}while(n);
    text(x,y,buf+i,c);
}
bool readAt(FILE* f,int offset,void* out,int n){
    return f&&fseek(f,offset,SEEK_SET)==0&&fread(out,1,n,f)==size_t(n);
}
struct Clip{u32 offset,size;};
#ifndef CUSTOM_MIXER
FILE *audio;
Clip clips[64],sound;
int16_t stereo[2048];
alignas(4) int8_t pcm[512],bed[512];
int track=-1;
Clip loop;
void backgroundAudio(int id){
    if(track!=id){track=id;loop=clips[id];}
}
bool quiet=false;
int musicVolume=5,fxVolume=5;
void play(int id){
    if(!quiet&&audio&&unsigned(id)<64)sound=clips[id];
}
void pump(){
    if(quiet||track<0)return;
#ifdef __XTENSA__
    if(!FX::canMix())return;
#endif
    if(!loop.size)loop=clips[track];
    int n=min(512,int(loop.size)),fx=min(n,int(sound.size));
    if(n<=0||!readAt(audio,loop.offset,bed,n))return;
    if(fx&&!readAt(audio,sound.offset,pcm,fx)){sound.size=0;fx=0;}
    for(int i=0;i<n;i++){
        int value=bed[i]*(track==36?6:12)*musicVolume+(i<fx?pcm[i]*31*fxVolume:0);
        for(int j=0;j<4;j++)stereo[4*i+j]=value;
    }
    if(effectSamples(stereo,n*2)){
        loop.offset+=n;loop.size-=n;sound.offset+=fx;sound.size-=fx;
    }
}
#endif
