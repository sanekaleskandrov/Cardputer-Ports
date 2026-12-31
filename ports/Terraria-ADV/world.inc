// World sectors are immutable until the first edit. Each edited region has
// two backing sectors; only a verified metadata commit switches the world.
struct Sector{
    u32 tag;u16 slot,index;u32 seq,check;u8 data[496];
};
static_assert(sizeof(Sector)==512);
struct Region{int id;u32 age;bool changed;u8 data[448];};
Region cache[22];
u32 stamp;
int hot;
u8 committed[sizeof(s.version)];
struct Summary{u32 seq,seed;int hp,day,bosses;} saves[3];
constexpr int magic=0x31524554;
u32 checksum(const void* ptr,int count){
    auto b=static_cast<const u8*>(ptr);u32 v=2166136261u;
    for(int i=0;i<count;i++)v=(v^b[i])*16777619u;
    return v;
}
#ifndef __XTENSA__
std::map<int,Sector> mock;
int failWrite=-1;
#endif
bool getPage(int i,Sector& a){
    if(!file||!readAt(file,i*512,&a,512))return false;
#ifndef __XTENSA__
    auto f=mock.find(slot*22532+i);if(f!=mock.end())a=f->second;
#endif
    return a.tag==magic&&a.slot==slot&&a.index==i&&a.seq&&checksum(a.data,sizeof a.data)==a.check;
}
bool putPage(int i,const void* ptr,int bytes){
    Sector a{};a.tag=magic;a.slot=slot;a.index=i;a.seq=s.seq+1;
    memcpy(a.data,ptr,bytes);a.check=checksum(a.data,sizeof a.data);
#ifdef __XTENSA__
    return writePage(file,slot,i,&a);
#else
    if(i==failWrite)return false;
    mock[slot*22532+i]=a;return true;
#endif
}
bool selectWorld(int k){
    if(file)fclose(file);
    slot=k;char name[]=BASE "world1.sav";name[sizeof(name)-6]+=k;
    file=fopen(name,"rb");
    if(!file)return false;
    Sector a;
    return readAt(file,22531*512,&a,512)&&a.tag==magic&&a.slot==slot&&a.index==22531;
}
bool loadState(State& target){
    Sector a;
    u32 seq[2]={};
    for(int j=0;j<2;j++)if(getPage(16*j,a))seq[j]=a.seq;
    for(int k=0;k<2;k++){
        int j=(seq[1]>seq[0])^k;
        if(!seq[j])continue;
        bool valid=true;
        if(!getPage(16*j,a))continue;
        if(a.data[480]!=0&&a.data[480]!=2)continue;
        bool legacy=a.data[480]==0;
        int length=legacy?5308:int(sizeof(State));
        memset(&target,0,sizeof target);
        for(int i=0;i<(length+479)/480;i++){
            if(!getPage(16*j+i,a)||a.seq!=seq[j]){valid=false;break;}
            memcpy(reinterpret_cast<u8*>(&target)+i*480,a.data,min(480,length-i*480));
        }
        if(legacy){
            // Version 0.1.0 stored exactly 125 quantities, before houseX.
            static_assert(ItemCount==125&&__builtin_offsetof(State,houseX)==582);
            static_assert(__builtin_offsetof(State,extra)==5568);
            auto b=reinterpret_cast<u8*>(&target);
            memmove(b+582,b+322,5308-322);memset(b+322,0,260);
            target.progress=target.bosses;
        }
        if(valid&&target.seq==seq[j]&&target.en<2&&target.slot<10&&target.style<3&&
           target.x>=1&&target.x<MW-1&&target.y>1&&target.y<MH){
            for(auto id:target.bar)if(id>=Capacity)valid=false;
            for(auto id:target.equipped)if(id>=Capacity)valid=false;
            for(auto id:target.extra)if(id>LastItem)valid=false;
            if(target.summonId>LastItem||target.wave>7||target.town>2||!target.maxhp||!target.maxmp)valid=false;
            for(auto& f:target.fixtures)if(f.item>LastItem||f.x>=MW||f.y>=MH)valid=false;
            for(auto& b:target.boxes)for(auto id:b.id)if(id>=Capacity)valid=false;
            if(valid)return true;
        }
    }
    return false;
}
void scanSaves(){
    // Scan before gameplay or after leaving. Avoid a full State on the stack.
    auto& v=s;auto en=s.en,music=s.music,vol=s.volume,hints=s.hints;
    for(int j=0;j<3;j++){
        bool found=selectWorld(j)&&loadState(v);
        saves[j]=found?Summary{v.seq,v.seed,v.maxhp,v.day,v.bosses}:Summary{};
    }
    if(file)fclose(file);file=nullptr;
    s={};s.en=en;s.music=music;s.volume=vol;s.hints=hints;
}
int bank(const u8* a,int id){return (a[id/4]>>(2*(id%4)))&3;}
bool flush(Region& q){
    if(!q.changed)return true;
    int id=q.id,v=bank(committed,id)==1?2:1,shift=(id%4)*2;
    if(!putPage(32+id*2+v-1,q.data,448)){fault=true;return false;}
    s.version[id/4]=(s.version[id/4]&~(3<<shift))|(v<<shift);q.changed=false;
    return true;
}
bool saveGame(){
    if(fault||!inWorld||!file)return false;
    for(auto& q:cache)if(!flush(q))return false;
    s.x=p.x;s.y=p.y;
    u32 next=s.seq+1;
    // The page header carries the same revision as the state. Write page
    // zero last so a power cut cannot publish a partially written index.
    for(int i=statePages-1;i>=0;i--){
        u8 buf[496]={};int len=min(480,int(sizeof(State))-i*480);
        memcpy(buf,reinterpret_cast<u8*>(&s)+i*480,len);
        if(!i){memcpy(buf,&next,4);buf[480]=2;len=481;}
        if(!putPage(16*(next&1)+i,buf,len)){fault=true;return false;}
    }
    s.seq=next;memcpy(committed,s.version,sizeof committed);
    saves[slot]={s.seq,s.seed,s.maxhp,s.day,s.bosses};dirty=false;saveClock=0;
    return true;
}
enum Biome{Forest,Frost,Desert,JungleZone,Corruption,Ocean,Cavern,Dungeon,Underworld,High};
int biome(int x,int y){
    if(y>=1030)return Underworld;
    if(y<145)return High;
    if(x>=350&&x<=890&&y>224&&y<842)return Dungeon;
    if(y>=355)return Cavern;
    if(x<222||x>3960)return Ocean;
    if(x>3350&&x<3880)return Corruption;
    if(x>2750&&x<=3350)return JungleZone;
    if(x>2310&&x<2640)return Desert;
    if(x>=970&&x<1500)return Frost;
    return Forest;
}
bool solid(int t){return t>=Dirt&&t<=CactusBlock;}
bool soft(int t){return !t||t==Plant||t==Flower||t==Vine||t==Web||t==Shroom;}
int height(int x){
    int h=224;
    for(int n:{14,48,140}){
        int k=x/n,scale=n/4;
        int a=hash32(s.seed+91*n+k)%(scale*2+1)-scale,b=hash32(s.seed+91*n+k+1)%(scale*2+1)-scale;
        h+=a+(b-a)*(x%n)/n;
    }
    int d=abs(x-2099);h=224+(h-224)*clamp(d-12,0,90)/90;
    if(x<235||x>3965)h=217+min(57,235-min(x,4199-x))/2;
    return h;
}
int noise(int x,int y,int step){
    u32 h=s.seed+x/step*781u+y/step*1877u+step*192193u;
    int u=x%step,v=y%step;
    auto val=[](u32 z){return int(hash32(z)&255);};
    return ((val(h)*(step-u)+val(h+781)*u)*(step-v)+(val(h+1877)*(step-u)+val(h+2658)*u)*v)/(step*step);
}
void generate(Region& q){
    int x0=q.id%150*CW,y0=q.id/150*CH;
    for(int i=0;i<CW;i++){
        int x=x0+i,h=height(x),z=biome(x,h);
        u32 seed=hash32(s.seed+x);
        bool tree=x%7==int(seed%4)&&z!=Ocean&&z!=Desert;
        int size=6+(seed>>4)%8;
        for(int j=0;j<CH;j++){
            int y=y0+j,d=y-h,t=0;
            u32 u=hash32(seed+y);int wall=d>4&&d<68?64:0;
            if(d<0){
                if(z==Ocean&&y>219)t=Water;
                else if(tree&&d>=-size)t=d==-size?Leaves:Trunk;
                else if(d==-1)t=z==Desert?(u%9?Air:Cactus):u%10==0?Shroom:u%3?Plant:Flower;
                else if(y>=94&&y<102&&x%880>=300&&x%880<373)t=Cloud;
                if(y==93&&x%880==340)t=Chest;
            }else if(y>1020){
                if(y<1110+int(seed%4))t=y>1090?Lava:Air;
                else t=noise(x,y,6)>167?Hellstone:Ash;
            }else{
                bool hole=(d>9&&noise(x,y,13)+noise(x,y,6)>330)||(d>3&&noise(x,y,22)>205);
                if(hole){
                    if(y>895&&y%68>48)t=Lava;
                    else if(u%173==0)t=Crystal;
                }else{
                    t=d>20?Rock:d?Dirt:Grass;
                    if(z==Frost)t=d<15?Snow:Ice;
                    if(z==JungleZone)t=d?Mud:Jungle;
                    if(z==Corruption)t=d?Evil:Purple;
                    if(z==Desert||z==Ocean)t=d>30?Sandstone:Sand;
                    if(d>5&&noise(x,y,4)>201)t=Copper+hash32(s.seed+x/11+y/9*653)%4;
                }
                if(d>50&&y%54>=48&&x%122>=70&&x%122<83){
                    t=y%54==53?Timber:y%54==52&&x%122==75?Chest:y%54==52&&x%122==81?Life:
                        y%54==50&&x%122==78?Torch:Air;
                    wall=128;
                }
            }
            if(x>=706&&x<804&&y>=195&&y<772){
                wall=192;t=x==706||x==803||y==195||(y%14==0&&x%28>5)?Brick:Air;
                if(y>=211&&y<216)t=Air;
                if(y%14==13&&x==741)t=Chest;
                if(y%14==11&&x%21==0&&t==Air)t=Torch;
            }
            if(x>=3400&&x<3860&&x%50>=17&&x%50<=32&&y>=350&&y<450&&y%32<7){
                t=y%32==6?Evil:y%32!=5?Air:x%50==20?Altar:x%50==29?Orb:Air;
                wall=64;
            }
            if(x>=3050&&x<=3250&&y>=680&&y<=790){
                wall=192;
                t=x==3050||x==3250||y==680||y==790||(y%20==9&&x%63>8)?Temple:Air;
                if(t==Air&&y%20==7&&x%22==0)t=Torch;
            }
            if(z==JungleZone&&d>36&&t==Mud&&u%10==0)t=Jungle;
            if(z==JungleZone&&y>380&&y<650&&x%140<12&&y%90<6){
                t=y%90==5?Jungle:y%90>=3?Honey:Air;
                if(x%140==0||x%140==11)t=Jungle;
            }
            if(y>=895&&y<=1010&&t==Rock&&noise(x,y,7)>178)t=Obsidian;
            if(y>1020&&y<1090&&x%170>=80&&x%170<95&&y%60>=55){
                t=y%60==59?Ash:y%60==58&&x%170==87?HellForge:Air;wall=192;
            }
            if(t==Air&&y>300&&y<900&&u%311==0)t=Web;
            q.data[j*CW+i]=t|wall;
        }
    }
}
void resetCache(){
    hot=0;stamp=1;for(auto& q:cache){q={};q.id=-1;}
}
Region& region(int id){
    if(cache[hot].id==id)return cache[hot];
    int ix=0;
    for(int i=0;i<22;i++){
        if(cache[i].id==id){cache[i].age=++stamp;hot=i;return cache[i];}
        if(cache[i].age<cache[ix].age)ix=i;
    }
    auto& q=cache[ix];
    if(fault||!flush(q))return q;
    q.id=id;q.age=++stamp;hot=ix;
    int v=bank(s.version,id);
    if(v){
        Sector a;
        if(!getPage(32+id*2+v-1,a))fault=true;
        else memcpy(q.data,a.data,448);
    }else if(s.seed)generate(q);
    else if(!readAt(world,512+448*id,q.data,448))fault=true;
    return q;
}
int raw(int x,int y){
    if(unsigned(x)>=MW||unsigned(y)>=MH)return Rock;
    return region(x/CW+y/CH*150).data[y%CH*CW+x%CW];
}
int tile(int x,int y){return raw(x,y)&63;}
void change(int x,int y,int v){
    if(fault||unsigned(x)>=MW||unsigned(y)>=MH)return;
    auto& q=region(x/CW+y/CH*150);if(fault)return;
    auto& a=q.data[y%CH*CW+x%CW];a=v>=0?(a&192)|v:(a&63)|(-v&192);
    q.changed=dirty=true;
}
bool blocked(int x,int y){
    int t=tile(x,y);return solid(t)||t==Door||tile(x,y+1)==Door||tile(x,y+2)==Door;
}
void explore(){
    int id=tx()/CW+ty()/CH*150;
    if(unsigned(id)<Chunks)s.seen[id/8]|=1<<(id%8);
}
