// The glass has 24 vertices. Reuse the rest of the projection buffer as
// an emissive texture only while rasterising this surface.
constexpr int glassWidth=128,glassHeight=40;
static_assert(sizeof scratch-64*sizeof(Vertex)>=glassWidth*glassHeight);
int glassSurface,consoleLines;
const u16 phosphor[]={0x0020,0x0160,0x04c2,0x1fe5};
void display(){
    auto* ink=reinterpret_cast<u8*>(scratch+64);
    texels=ink;
    memset(ink,0,glassWidth*glassHeight);
    if(!game.limit)return;
    auto stamp=[&](int x,int y,const u8* src,int w,int h,int power=3){
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            if(!(src[(j*w+i)/8]&(128>>(i&7))))continue;
            int p=(y+j)*glassWidth+x+i;
            ink[p]=power;
            if(!ink[p-1])ink[p-1]=1;
            if(!ink[p+1])ink[p+1]=1;
            if(!ink[p-128])ink[p-128]=1;
            if(!ink[p+128])ink[p+128]=1;
        }
    };
    bool boot=state==Counter && counterEvent==StartRound;
    float time=age-(game.mode==Classic?3.9f:.55f);
    if(boot && time<0){
        if(game.mode==Classic && age>=.8f && age<3.6f){
            stamp(36,3,dial::rounds,56,34);
            if(age>1.6f)stamp(39+21*game.stage,26,dial::dot,8,8,curve(motion::roundBlink,age,true)>.5f?3:1);
        }
        return;
    }
    bool updating=state==Counter && !boot;
    int changed=counterEvent==Damage?target:actor;
    int left=game.mode==Local?other:1,right=game.mode==Local?actor:0;
    bool cutting=updating && counterEvent==Damage && cutShot;
    if(!game.p[left].cut || !game.p[right].cut || (cutShot && state==Result) || (cutting && age<.8f))
        for(int y=3;y<37;y++)ink[y*128+63]=ink[y*128+64]=2;
    for(int side=0;side<2;side++){
        int who=side?right:left;
        auto& pl=game.p[who];
        bool before=updating && who==changed && age<.8f;
        bool severed=pl.cut && !(before && cutting);
        int hp=before?oldCharge:pl.hp;
        if(state==Result && target==who){hp=oldCharge;severed=pl.cut && !cutShot;}
        if(state==ShowItem && who==actor && (shown==Pills || shown==Smoke))hp=oldCharge;
        if(severed){
            if(cutting && who==changed && age>=.8f && age<1.38f)
                stamp(side?68:4,4,dial::error,56,32,(int(age*16)&1)?3:1);
            continue;
        }
        const char* label=playerName(who);
        int x=side?124-9*int(strlen(label)):5;
        for(;*label;label++,x+=9){
            const char* p=strchr(alphabet,*label);
            if(p && p-alphabet<36)stamp(x,4,dial::font+(p-alphabet)*10,8,10);
        }
        memset(ink+16*128+(side?68:4),2,56);
        if(boot && time<.85f)continue;
        for(int k=0;k<hp;k++){
            bool critical=game.mode==Classic && game.stage==2 && k<2;
            int intensity=hp==1 && curve(side?motion::digitB:motion::digitA,clockTime,true)>.5f?2:3;
            stamp(side?115-9*k:5+9*k,20,critical?dial::broken:dial::bolt,8,15,intensity);
        }
    }
}
