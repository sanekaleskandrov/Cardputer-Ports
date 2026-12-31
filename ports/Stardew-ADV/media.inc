FILE *art,*world,*audio,*dialogs,*story;
struct Pic{u32 offset;u16 w,h;};
Pic pics[962];
Clip clips[64],bed,effect;
int track=-1;
#ifndef __XTENSA__
FILE *wave;
float due;
#endif
void music(int i){if(track!=i){bed=clips[i];track=i;}}
void sound(int i){effect=clips[i];}
void mix(float dt){
#ifndef __XTENSA__
    if(!wave)return;
    due+=dt*16000;
#endif
    static int16_t out[1024];
    static int8_t a[512],b[512];
    for(int j=0;j<6;j++){
        int n=512;
#ifdef __XTENSA__
        if(!FX::canMix())return;
#else
        n=min(n,int(due));if(n==0)return;
#endif
        if(!bed.size&&track>=0)bed=clips[track];
        int na=min(n,int(bed.size)),nb=min(n,int(effect.size));
        if(na&&s.volume&&!readAt(audio,bed.offset,a,na))return;
        if(nb&&s.fx&&!readAt(audio,effect.offset,b,nb))return;
        for(int k=0;k<n;k++){
            int v=(k<na?int(a[k])*s.volume*29:0)+(k<nb?int(b[k])*s.fx*40:0);
            out[k*2]=out[k*2+1]=clamp(v,-32767,32767);
        }
#ifdef __XTENSA__
        if(!effectSamples(out,n))break;
#else
        fwrite(out,4,n,wave);due-=n;
#endif
        bed.offset+=na;bed.size-=na;effect.offset+=nb;effect.size-=nb;
    }
}
bool openMedia(){
    art=fopen(BASE "art.bin","rb");world=fopen(BASE "world.bin","rb");
    audio=fopen(BASE "audio.bin","rb");dialogs=fopen(BASE "talk.bin","rb");
    story=fopen(BASE "story.bin","rb");char header[4];
    return story&&readAt(story,0,header,4)&&!memcmp(header,"SDV2",4)&&world&&dialogs&&readAt(art,0,pics,sizeof pics)&&pics[0].w==240&&pics[699].w==16&&readAt(audio,0,clips,sizeof clips)&&clips[32].size;
}
// One sector per 16x16 tile. Recycle tiles only after the current viewport is drawn.
constexpr int slots=176;
union Scratch{u16 tiles[slots][256];u16 splash[135][240];}cache;
u16 tags[slots],grid[14400];
u32 stamp[slots],frameNo,base;
Area area;
int tile(int x,int y){return unsigned(x)<area.w&&unsigned(y)<area.h?grid[y*area.w+x]:0;}
void blit(const u16* row,int x,int y,int w,int h,bool opaque=false){
    int l=max(0,-x),r=min(w,W-x);
    if(r<=l)return;
    for(int j=max(0,-y);j<min(h,H-y);j++){
        auto src=row+j*w;
        if(opaque)memcpy(screen[j+y]+x+l,src+l,(r-l)*2);
        else for(int i=l;i<r;i++)if(src[i]!=0x1ff8)screen[j+y][i+x]=src[i];
    }
}
void ground(int id,int x,int y){
    int victim=0;
    for(int i=0;i<slots;i++){
        if(tags[i]==id+1){victim=i;break;}
        if(stamp[i]<stamp[victim])victim=i;
    }
    if(tags[victim]!=id+1){
        if(!readAt(world,(base+id)*512,cache.tiles[victim],512))return;
        tags[victim]=id+1;
    }
    stamp[victim]=frameNo;
    blit(cache.tiles[victim],x,y,16,16,true);
}
constexpr int poolSize=35072;
alignas(4) u16 pool[poolSize];
int head;
u16 offsets[962];
void sprite(int i,int x,int y){
    auto p=pics[i];
    if(x>=W||y>=H||x+p.w<=0||y+p.h<=0||!p.w)return;
    int count=p.w*p.h;
    if(count>poolSize)return;
    if(!offsets[i]){
        if(head+count>poolSize)head=0;
        for(int k=0;k<962;k++)if(offsets[k]){
            int o=offsets[k]-1;
            if(o<head+count&&o+pics[k].w*pics[k].h>head)offsets[k]=0;
        }
        if(!readAt(art,p.offset,pool+head,count*2))return;
        offsets[i]=head+1;head+=count;
    }
    blit(pool+offsets[i]-1,x,y,p.w,p.h);
}
void mid(int i,int x,int y){sprite(i,x-pics[i].w/2,y-pics[i].h/2);}
void foot(int i,int x,int y){sprite(i,x-pics[i].w/2,y-pics[i].h);}
void background(){
    if(readAt(art,pics[0].offset,cache.splash,sizeof screen))memset(tags,0,sizeof tags);
}
