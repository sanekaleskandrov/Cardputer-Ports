struct Mob {
    float x,y,z,yaw,walk,turn,hit,attack;
    int kind,hp;
};
Mob mobs[14];
struct Fleck {Vec pos,vel;float life;u16 color;};
Fleck debris[26];int particle;
float velocity,stepTime,hurtTime,airTime,progressDig,cooldown,swing,walk,spawnAge,ambient;
float daylight;
bool grounded,wet,under;
int lookingMob=-1,digKey=-1;
Point explosive;float fuse;
bool creative;
unsigned newSeed=3030;
// Signed 32-bit numbers map directly. For a name, use the Java String hash
// over the printable keyboard characters. Arithmetic wraps modulo 2^32.
u32 parseSeed(const char* s){
    bool negative=*s=='-';
    const char* digits=s+(negative || *s=='+');
    bool numeric=*digits!=0;
    u32 value=0,hash=0,limit=negative?2147483648u:2147483647u;
    for(auto c=s;*c;c++){
        hash=31*hash+u8(*c);
        if(c<digits)continue;
        unsigned d=*c-'0';
        if(d>9 || value>(limit-d)/10)numeric=false;
        if(numeric)value=value*10+d;
    }
    return numeric?(negative?0u-value:value):hash;
}
u8 inventory[ItemCount];int inventoryCount;
int held(){return p.belt[p.selected];}
bool have(int id,int n=1){return p.creative || p.items[id]>=n;}
void give(int id,int amount=1){
    if(!id || p.creative)return;
    p.items[id]=min(999,p.items[id]+amount);
    for(auto b:p.belt)if(b==id)return;
    for(auto& b:p.belt)if(!b){b=id;return;}
}
void take(int id,int n=1){
    if(!id || p.creative)return;
    p.items[id]=max(0,p.items[id]-n);
    if(!p.items[id])for(auto& b:p.belt)if(b==id)b=0;
}
void wear(){
    int tool=held();
    if(tool<WoodPick || tool>GemAxe || p.creative)return;
    constexpr int durability[]={60,132,251,1562};
    auto& w=p.wear[tool-WoodPick];
    if(++w>=durability[(tool-WoodPick)%4]){
        w=0;take(tool);play(s_glass1);notify("Tool broke");
    }
}
int soundFor(int b){
    if(b==Log||b==Plank||b==Bench||b==Books||b==Birch||b==Pine)return s_wood1;
    if(b==Grass||b==Leaves||plant(b))return s_grass1;
    if(b==Dirt||b==Gravel)return s_gravel1;
    if(b==Sand||b==Snow)return s_sand1;
    if(b==Wool || (b>=Pink && b<=SkyBlue))return s_cloth1;
    if(b==Glass||b==Ice)return s_glass1;
    return s_stone1;
}
void chips(int x,int y,int z,int b){
    for(int i=0;i<13;i++){
        auto& f=debris[particle++%26];
        f={{x+.5f,y+.5f,z+.5f},{rnd(81)*.05f-2,rnd(60)*.07f,rnd(81)*.05f-2},
            .25f+rnd(26)*.01f,art.palette[art.tex[art.faces[b][1]][rnd(256)]]};
    }
}
void hurt(int d){
    if(p.creative || hurtTime>0 || !d)return;
    play(s_hurt);p.hp=max(0,p.hp-d);hurtTime=.58f;
    if(!p.hp)enter(Dead);
}
constexpr float mobHeight[]={1.0f,1.56f,1.36f,.94f,2.f};
constexpr float mobRadius[]={.44f,.47f,.44f,.22f,.3f};
bool mobFits(int kind,float x,float y,float z){
    return fits(x,y,z,mobRadius[kind],mobHeight[kind]-.01f);
}
void spawnMob(int i,int kind,int x,int z){
    if(x<1||x>=255||z<1||z>=255||!resident(x,int(p.y),z))return;
    int y=surface(x,z);
    if(y>=125||y<=originY+1||liquid(block(x,y,z))||block(x,y-1,z)==Leaves ||
        !mobFits(kind,x+.5f,y,z+.5f))return;
    mobs[i]={x+.5f,float(y),z+.5f,rnd(629)*.01f,0,.8f,0,0,kind,kind==4?20:kind==3?4:10};
}
void resetPhysics(){
    velocity=stepTime=hurtTime=progressDig=cooldown=walk=swing=fuse=0;
    wet=under=grounded=false;digKey=-1;lookingMob=-1;airTime=10;ambient=3;spawnAge=.2f;
    memset(mobs,0,sizeof mobs);memset(debris,0,sizeof debris);
    daylight=clamp(.65f+sinf(p.time*2*pi)*1.5f,.08f,1.f);
    lightDirty=true;streamWorld(true);camera();target=trace(front,5);
    int sx=int(p.x),sz=int(p.z);
    spawnMob(0,0,sx-3,sz+5);spawnMob(1,1,sx+4,sz+8);
    spawnMob(2,2,sx-6,sz+8);spawnMob(3,3,sx+3,sz+2);
}
void startGame(){
    rng=p.seed;memset(editIndex,0,sizeof editIndex);
    for(unsigned i=0;i<p.edits;i++){
        if((edits[i]>>24)>=Stick || (edits[i]&0x800000)){notify("Invalid world data");enter(Worlds,slot);return;}
        editIndex[bucket(edits[i]&0xffffff)]=i+1;
    }
    saveTimer=60;noticeTime=0;resetPhysics();enter(p.hp?Playing:Dead);
    notify(p.creative?"Creative":"Survival");
}
void newGame(){
    memset(&current,0,sizeof current);memcpy(p.magic,"MCPE030!",8);
    strcpy(p.name,*newName?newName:"My World");
    strcpy(p.seedText,seedInput);
    p.creative=creative;p.seed=newSeed;p.hp=20;p.time=.22f;
    p.x=128.5f;p.y=33;p.z=128.5f;p.pitch=-.12f;p.yaw=.02f;
    // Keep the guided starts for the three defaults. Custom seeds begin in
    // the natural terrain, away from the tutorial clearing.
    if(newSeed<3030 || newSeed>3032){
        memset(editIndex,0,sizeof editIndex);
        int cx=0,cz=0;
        for(unsigned attempt=0;attempt<64;attempt++){
            cx=40+scramble(newSeed+2*attempt)%176;cz=40+scramble(newSeed+2*attempt+1)%176;
            if(abs(cx-128)<34)cx+=48;
            if(terrain(cx,cz)>waterline+2)break;
        }
        p.x=cx+.5f;p.z=cz+.5f;p.y=terrain(cx,cz)+1;streamWorld(true);
        bool found=false;
        for(int r=0;r<=20 && !found;r++)for(int x=cx-r;x<=cx+r && !found;x++)for(int z=cz-r;z<=cz+r;z++){
            if(max(abs(x-cx),abs(z-cz))!=r)continue;
            int y=surface(x,z);
            if(block(x,y-1,z)!=Grass || !fits(x+.5f,y,z+.5f,.3f,1.8f))continue;
            p.x=x+.5f;p.y=y;p.z=z+.5f;found=true;break;
        }
        if(!found){p.x=128.5f;p.y=33;p.z=128.5f;}
    }
    p.spawnX=p.x;p.spawnY=p.y;p.spawnZ=p.z;
    if(creative){
        const u8 belt[]={Grass,Cobble,Plank,Log,Leaves,Glass,Brick,Torch,TNT};
        memcpy(p.belt,belt,9);
    }
    startGame();save();
}
void resumeGame(){
    if(!readBank(slot,slots[slot].bank,current,true)||!valid(p,slot,slots[slot].bank)||checksum(current)!=p.check){
        notify("Cannot load this world");return;
    }
    startGame();
}
void respawn(){
    int sx=p.spawnY?p.spawnX:128,sz=p.spawnY?p.spawnZ:128,sy=p.spawnY?p.spawnY:33;
    p.x=sx+.5f;p.z=sz+.5f;p.y=sy;p.hp=20;p.flying=0;p.pitch=-.12f;
    streamWorld(true);
    for(int r=0;r<=24;r++){
        for(int x=sx-r;x<=sx+r;x++)for(int z=sz-r;z<=sz+r;z++){
            if(max(abs(x-sx),abs(z-sz))!=r)continue;
            for(int y=sy;y<sy+15;y++)if(fits(x+.5f,y,z+.5f,.3f,1.8f) && solid(block(x,y-1,z))){
                p.x=x+.5f;p.y=y;p.z=z+.5f;resetPhysics();enter(Playing);return;
            }
        }
    }
    resetPhysics();enter(Playing);
}
void critters(float dt){
    spawnAge-=dt;ambient-=dt;
    if(spawnAge<=0){
        spawnAge=1.5f;
        bool night=!p.creative && daylight<.35f;
        // Keep five slots available for nocturnal enemies even if the player
        // remains in the same area for the entire daylight cycle.
        for(int i=0;i<(night||p.creative?14:9);i++)if(!mobs[i].hp){
            float angle=rnd(629)*.01f,r=9+rnd(9);
            spawnMob(i,night && i>=4?4:rnd(4),int(p.x+cosf(angle)*r),int(p.z+sinf(angle)*r));
            break;
        }
    }
    for(auto& m:mobs)if(m.hp){
        float dx=p.x-m.x,dz=p.z-m.z,d=sq(dx)+sq(dz);
        if(d>22*22 || abs(m.y-p.y)>21){m.hp=0;continue;}
        m.turn-=dt;m.hit-=dt;m.attack-=dt;
        bool enemy=m.kind==4;
        if(enemy && daylight>.55f && skyHeight[column(int(m.x),int(m.z))]<m.y+1 && m.hit<-.5f){
            m.hp=max(0,m.hp-3);m.hit=.17f;
        }
        if(ambient<=0 && d<95){
            constexpr int calls[]={s_pig1,s_cow1,s_sheep1,s_chicken2,s_zombie1};
            play(calls[m.kind]+rnd(2),2,42);ambient=4+rnd(6);
        }
        float speed=0;
        if(enemy && d<17*17){
            m.yaw=atan2f(dx,dz);speed=1.38f;
            if(d<1.6f && abs(p.y-m.y)<1.6f && m.attack<=0 &&
               !solid(block(int((p.x+m.x)*.5f),int(m.y+1),int((p.z+m.z)*.5f)))){
                hurt(3);m.attack=1.1f;
            }
        }else{
            if(m.turn<=0){m.turn=1.7f+rnd(41)*.1f;m.yaw+=rnd(421)*.01f-2.1f;}
            speed=m.turn<1.6f?.74f:0;
        }
        if(m.hit>0){speed=enemy?-2.f:3.f;if(!enemy)m.yaw=atan2f(-dx,-dz);}
        float nx=m.x+sinf(m.yaw)*speed*dt,nz=m.z+cosf(m.yaw)*speed*dt;
        bool moving=false;
        if(nx>.5f&&nz>.5f&&nx<255.5f&&nz<255.5f && speed!=0){
            for(int step=0;step<2;step++){
                if(!mobFits(m.kind,nx,m.y+step,nz))continue;
                if(step && mobFits(m.kind,m.x,m.y-.05f,m.z))break;
                int below=block(int(nx),int(m.y+step-.1f),int(nz));
                if(liquid(below))break;
                m.x=nx;m.z=nz;m.y+=step;m.walk+=dt*speed*6;moving=true;break;
            }
            if(!moving)m.turn=0;
        }
        if(!moving)m.walk=0;
        float floor=max(float(floori(m.y-.03f)),m.y-dt*5);
        if(m.y>1 && mobFits(m.kind,m.x,floor,m.z))m.y=floor;
    }
}
void aim(){
    camera();target=trace(front,p.creative?5.8f:4.7f,p.creative && liquid(held()));
    lookingMob=-1;float best=min(target.t,3.8f);
    for(int i=0;i<14;i++){
        auto& m=mobs[i];if(!m.hp)continue;
        float dx=m.x-eye.x,dz=m.z-eye.z;
        float t=(dx*front.x+dz*front.z)/max(.001f,1-sq(front.y));
        float h=eye.y+t*front.y-m.y;
        if(t>0 && t<best && h>=0 && h<mobHeight[m.kind]
           && sq(dx-t*front.x)+sq(dz-t*front.z)<sq(mobRadius[m.kind]+.14f)){best=t;lookingMob=i;}
    }
}
void strike(){
    auto& m=mobs[lookingMob];int b=held();
    int damage=b>=WoodSword && b<=GemSword?5+b-WoodSword:b>=WoodAxe && b<=GemAxe?4:2;
    m.hp=max(0,m.hp-damage);m.hit=.32f;m.turn=1.5f;cooldown=.36f;swing=.3f;
    constexpr int sounds[]={s_pig2,s_cowhurt1,s_sheep2,s_chickenhurt1,s_zombiehurt1};
    play(sounds[m.kind]);wear();
    if(!m.hp){
        if(m.kind==4)play(s_zombiedeath);else if(!m.kind)play(s_pigdeath);
        give(m.kind==2?Wool:m.kind==4?Coal:Pork);
    }
}
bool woody(int b){return b==Log||b==Plank||b==Bench||b==Pine||b==Birch||b==Books;}
bool rocky(int b){return b==Stone||b==Cobble||b==Furnace||(b>=CoalOre && b<=DiamondOre)||
                         b==Brick || b==GoldOre || b==Moss || b==Obsidian;}
void mine(float dt){
    if(lookingMob>=0){progressDig=0;strike();return;}
    auto [x,y,z,axis,step,b,t]=target;
    if(!b||!y||(b==Bedrock && !p.creative)){progressDig=0;return;}
    int id=keyOf(x,y,z);if(digKey!=id){digKey=id;progressDig=0;}
    int item=held(),tier=item>=WoodPick&&item<=GemPick?item-WoodPick+1:0;
    float seconds=woody(b)?1.65f:rocky(b)?2.7f:b==Leaves||plant(b)?.15f:.52f;
    if(rocky(b) && tier)seconds/=2+tier*2;
    if(woody(b)&&item>=WoodAxe&&item<=GemAxe)seconds/=4+item-WoodAxe;
    if(b==Obsidian)seconds*=5;
    if(swing<=0){swing=.26f;play(soundFor(b),0,58);}
    progressDig+=p.creative?1:dt/seconds;
    if(progressDig<1)return;
    progressDig=0;cooldown=.19f;
    if(!change(x,y,z,Air))return;
    chips(x,y,z,b);play(soundFor(b));
    int drop=b;
    if(b==Grass)drop=Dirt;if(b==Stone)drop=Cobble;
    if(b==Glass||b==Ice)drop=0;
    if(b==Leaves)drop=rnd(6)==0?Apple:0;
    if(b==CoalOre)drop=Coal;if(b==DiamondOre)drop=Diamond;
    int need=b==Obsidian?4:b==DiamondOre||b==GoldOre?3:b==IronOre?2:1;
    if(!p.creative && rocky(b)&&tier<need){drop=0;notify("A better pickaxe is needed");}
    wear();give(drop);
    if(drop&&!p.creative){play(s_pop,1,64);notify(names[drop]);}
}
bool nearBlock(int id){
    for(int z=int(p.z)-3;z<=int(p.z)+3;z++)for(int x=int(p.x)-3;x<=int(p.x)+3;x++)
        for(int y=int(p.y)-2;y<=int(p.y)+2;y++)if(block(x,y,z)==id)return true;
    return false;
}
struct Recipe {u8 result,count,a,na,b,nb,station;};
constexpr Recipe recipes[]={
    {Plank,4,Log,1},{Stick,4,Plank,2},{Bench,1,Plank,4},{Torch,4,Coal,1,Stick,1},
    {WoodPick,1,Plank,3,Stick,2,Bench},{WoodAxe,1,Plank,3,Stick,2,Bench},{WoodSword,1,Plank,2,Stick,1,Bench},
    {StonePick,1,Cobble,3,Stick,2,Bench},{StoneAxe,1,Cobble,3,Stick,2,Bench},{StoneSword,1,Cobble,2,Stick,1,Bench},
    {Furnace,1,Cobble,8,0,0,Bench},{Iron,1,IronOre,1,Coal,1,Furnace},{Glass,1,Sand,1,Coal,1,Furnace},
    {Steak,1,Pork,1,Coal,1,Furnace},{Stone,1,Cobble,1,Coal,1,Furnace},{Coal,1,Log,1,Plank,1,Furnace},
    {IronPick,1,Iron,3,Stick,2,Bench},{IronSword,1,Iron,2,Stick,1,Bench},{IronAxe,1,Iron,3,Stick,2,Bench},
    {GemPick,1,Diamond,3,Stick,2,Bench},{GemSword,1,Diamond,2,Stick,1,Bench},{GemAxe,1,Diamond,3,Stick,2,Bench},
    {IronBlock,1,Iron,9,0,0,Bench},{GemBlock,1,Diamond,9,0,0,Bench},{DarkBrick,4,Stone,4,0,0,Bench},
    {Plank,4,Birch,1},{Plank,4,Pine,1}
};
constexpr int recipeCount=sizeof(recipes)/sizeof(Recipe);
bool atBench,atFurnace;
void crafting(){
    atBench=nearBlock(Bench)||p.creative;atFurnace=nearBlock(Furnace)||p.creative;
    enter(Recipes);noticeTime=0;
}
bool station(const Recipe& r){return !r.station || (r.station==Bench?atBench:atFurnace);}
bool enough(const Recipe& r){return have(r.a,r.na)&&(!r.b||have(r.b,r.nb));}
void make(){
    auto r=recipes[focus];
    if(!station(r)){notify(r.station==Bench?"Place a crafting table nearby":"Place a furnace nearby");return;}
    if(!enough(r)){notify("Missing ingredients");return;}
    take(r.a,r.na);take(r.b,r.nb);give(r.result,r.count);
    if(p.creative)p.belt[p.selected]=r.result;
    notify(names[r.result]);play(s_pop);
}
void openBag(){
    inventoryCount=0;
    constexpr int first[]={StonePick,StoneAxe,StoneSword,Torch,Cobble,Log,Birch,Plank,Brick,Dirt,Sand,Gravel,Stone,Glass,Leaves,Reed,Bench};
    bool added[ItemCount]={};
    for(int i:first)if(have(i)){inventory[inventoryCount++]=i;added[i]=true;}
    for(int i=1;i<ItemCount;i++)if(!added[i] && have(i) && i!=Bow)inventory[inventoryCount++]=i;
    inventory[inventoryCount++]=Air;
    enter(Inventory);noticeTime=0;
    if(held() && !p.creative)for(int j=0;j<inventoryCount;j++)if(inventory[j]==held())focus=j;
}
void place(bool use){
    int b=held();auto [x,y,z,axis,step,hit,t]=target;
    cooldown=.22f;
    if(b>=Apple && b<=Bread){
        if(p.hp<20){p.hp=min(20,p.hp+(b==Steak?8:b==Pork?3:5));take(b);play(s_pop);swing=.25f;}
        return;
    }
    if(!hit)return;
    if(hit==TNT && (use||b==Flint) && fuse<=0){
        explosive={x,y,z};fuse=2.5f;play(s_click);notify("TNT!");return;
    }
    if((hit==Bench || hit==Furnace) && use){crafting();return;}
    if(!b || b>=Stick || !have(b))return;
    if(!plant(hit)){if(!axis)x-=step;else if(axis==1)y-=step;else z-=step;}
    if(!inside(x,y,z) || solid(block(x,y,z)))return;
    if(solid(b) && p.x+.3f>x&&p.x-.3f<x+1&&p.z+.3f>z&&p.z-.3f<z+1&&p.y+1.8f>y&&p.y<y+1)return;
    if(change(x,y,z,b)){take(b);play(soundFor(b));swing=.24f;}
}
void blast(){
    auto [x,y,z]=explosive;
    if(block(x,y,z)!=TNT)return;
    play(s_explode);
    for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++)for(int k=-3;k<=3;k++){
        if(i*i+j*j+k*k>9)continue;
        int b=block(x+i,y+j,z+k);
        if(b && b!=Bedrock && b!=Obsidian && !liquid(b))change(x+i,y+j,z+k,Air);
    }
    chips(x,y,z,TNT);chips(x,y,z,Stone);
    if(sq(x-p.x)+sq(y-p.y)+sq(z-p.z)<25)hurt(12);
    for(auto& m:mobs)if(sq(x-m.x)+sq(y-m.y)+sq(z-m.z)<16)m.hp=0;
}
void physics(unsigned keys,unsigned edge,float dt){
    float pitch=!!(keys&LookU)-!!(keys&LookD),yaw=!!(keys&LookE)-!!(keys&LookW);
    float speed=(keys&Sneak?.48f:1.f)*(.68f+lookRate*.48f);
    p.yaw+=yaw*dt*speed;p.pitch=clamp(p.pitch+pitch*dt*speed*.79f,-1.535f,1.535f);
    if(fabsf(p.yaw)>pi)p.yaw+=p.yaw>0?-2*pi:2*pi;
    if(p.creative && (edge&Fly)){p.flying=!p.flying;velocity=0;notify(p.flying?"Flying":"Walking");}
    int a=!!(keys&Up)-!!(keys&Down),b=!!(keys&East)-!!(keys&West);
    float step=(p.flying?7.2f:wet?2.45f:keys&Sneak?1.6f:4.35f)*dt*(a&&b?.7071f:1);
    float dx=(sinf(p.yaw)*a+cosf(p.yaw)*b)*step,dz=(cosf(p.yaw)*a-sinf(p.yaw)*b)*step;
    auto can=[&](float x,float y,float z){return fits(x,y,z,.295f,1.79f);};
    grounded=!can(p.x,p.y-.035f,p.z);
    if(!p.flying && grounded && (keys&Hop))velocity=8.6f;
    if(p.flying)velocity=(!!(keys&Hop)-!!(keys&Sneak))*5.f;
    else if(wet)velocity=(keys&Hop)?3.4f:max(-2.f,velocity-7*dt);
    else velocity=max(-30.f,velocity-25*dt);
    int n=1+int(max(max(fabsf(dx),fabsf(dz)),fabsf(velocity*dt))/.18f);
    float dy=velocity*dt/n;dx/=n;dz/=n;
    bool moved=false;
    for(int i=0;i<n;i++){
        auto walkable=[&](float x,float z){
            return can(x,p.y,z) && (!(keys&Sneak) || !grounded || p.flying || !can(x,p.y-.2f,z));
        };
        if(dx && walkable(p.x+dx,p.z)){p.x+=dx;moved=true;}
        if(dz && walkable(p.x,p.z+dz)){p.z+=dz;moved=true;}
        if(can(p.x,p.y+dy,p.z))p.y+=dy;
        else{
            if(dy<0){
                if(velocity< -14 && !wet)hurt(int((velocity*velocity)/50)-3);
                p.y=floori(p.y)+.001f;grounded=true;
            }
            dy=velocity=0;
        }
    }
    streamWorld();
    int foot=block(int(p.x),int(p.y+.18f),int(p.z));
    if(!wet && liquid(foot))play(s_splash,1,65);
    wet=liquid(foot);
    under=liquid(block(int(p.x),int(p.y+1.62f),int(p.z)));
    if(under){airTime-=dt;if(airTime<=0)hurt(2);}else airTime=10;
    if(foot==Lava)hurt(4);
    stepTime-=dt;
    if(moved && grounded && !p.flying){
        walk+=dt*10;
        if(stepTime<=0){stepTime=.36f;play(soundFor(block(int(p.x),int(p.y-.05f),int(p.z)))+rnd(3),1,38);}
    }
}
void simulate(unsigned keys,unsigned edge,float dt){
    p.time+=dt/720.f;if(p.time>=1)p.time-=1;
    daylight=clamp(.65f+sinf(p.time*2*pi)*1.5f,.08f,1.f);
    hurtTime-=dt;cooldown-=dt;swing-=dt;
    for(int i=0;i<9;i++)if(edge&(1u<<(22+i)))p.selected=i;
    if(edge&Next)p.selected=(p.selected+1)%9;
    if(edge&Previous)p.selected=(p.selected+8)%9;
    if(edge&(Next|Previous|0x7fc00000u))notify(names[held()]);
    int substeps=1+int(dt/.041f);
    for(int i=0;i<substeps && state==Playing;i++)physics(keys,i?0:edge,dt/substeps);
    if(state!=Playing)return;
    critters(dt);if(state!=Playing)return;
    aim();
    if(!(keys&Dig)){progressDig=0;digKey=-1;}
    if(cooldown<=0){
        if(keys&Dig)mine(dt);
        else if((keys&Build)||(edge&Interact))place(edge&Interact);
    }
    if(fuse>0 && (fuse-=dt)<=0)blast();
    for(auto& f:debris)if(f.life>0){
        f.life-=dt;f.vel.y-=11*dt;
        f.pos.x+=f.vel.x*dt;f.pos.y+=f.vel.y*dt;f.pos.z+=f.vel.z*dt;
    }
    if((saveTimer-=dt)<=0)save();
}
