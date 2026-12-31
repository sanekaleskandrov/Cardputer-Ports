constexpr int ammo[]={15,16,16,11,13,19,12,14,17,18};
constexpr int ownership[]={5,7,8,-1,6,6,-1,2,9,-1};
constexpr int weapons[]={10,11,12,-1,13,13,-1,15,14,-1};
constexpr const char* labels[]={"MACHINE GUN","SHOTGUN","SPRAY CANNON","GRENADE","ROCKET","HEATSEEKER","FIREBOMB","NAPALM","FLAMETHROWER","MINE"};
constexpr const char* modes[]={"EASY","MEDIUM","HARD"};
constexpr const char* menu[]={"NEW GAME","CONTINUE","SELECT LEVEL","OPTIONS","CONTROLS","EXIT TO BINDECK"};
constexpr const char* pauseRows[]={"RESUME","RESTART LEVEL","OPTIONS","CONTROLS","MAIN MENU"};
constexpr const char* options[]={"VOLUME","SOUND","AIM","BACK"};
struct Shot:Position {float vx,vy,time;int kind,owner,power;float z,vz,age;};
Shot shots[48];
struct Effect:Position {float dx,dy,time;int kind;};
Effect fx[88];
int effectIndex,kills,hostiles,required,deadCount,aimIndex,shake;
float flowAge,ambientAge,noticeAge,flash,grace,walkSpeed,stepTimer,noise,helpTime;
float releaseTime,actionLeft;
int pending,actionWeapon,mineMode,demoIndex,shotsFired,shotsHit;
bool globalAttack,doubleBarrel;
const char* notice;
s16 stock[20];
bool crouch;
void notify(const char* msg){notice=msg;noticeAge=1.6f;}
float sq(float x){return x*x;}
float dist(Position a,Position b){return sq(a.x-b.x)+sq(a.y-b.y);}
bool hostile(const Entity& e){return (e.type>=1 && e.type<=6) || e.type==26 || e.type==38 || e.type==turret;}
bool available(int i){return i==0 || ((ownership[i]<0 || stock[ownership[i]] || (i==1 && stock[0])) && stock[ammo[i]]>0);}
void choose(int i){if(available(i)){selection=i;notify(labels[i]);}}
void cycle(int dir){
    for(int i=1;i<=10;i++){
        int next=(selection+dir*i+100)%10;
        if(available(next)){choose(next);break;}
    }
}
void checkpoint(){
    profile.active=1;profile.stage=level;profile.diff=difficulty;profile.equipped=selection;
    memcpy(profile.items,stock,sizeof stock);save();
}
void addHostile(){
    hostiles++;required=(hostiles*realm.goal+99)/100;
    if(kills<required && noticeAge>0 && notice && !strcmp(notice,"GOAL MET - PRESS ENTER"))noticeAge=0;
}
void birth(int source){
    if(population>=maxActors || source>=realm.people){fault="BAD DISPENSER";return;}
    auto& p=realm.entries[source];
    auto& e=npc[population++];e={};e.x=p.x;e.y=p.y;e.origin=source;
    e.variant=p.type;e.type=skin[p.type].id;e.gun=p.gun;e.logic=plan.script[source];
    e.angle=rnd(628)*.01f;
    constexpr int health[]={50,125,150,200,100,170,150};
    e.hp=hostile(e)?(e.type>6 || p.type==27 || p.type==30?100:health[e.type]):50;
    e.delay=e.type==3?.5f:e.type==2?2.f:e.type==1 && p.type!=8 && p.type!=27?3.f:1.f;
    if(hostile(e))addHostile();
}
void installTower(int i){
    auto& t=towers[i];
    auto& e=npc[population++];e={};
    e.x=t.x;e.y=t.y;e.hp=150;e.origin=i;e.gun=t.weapon;e.type=turret;e.delay=.5f;
    // A few bases are on a platform outside the reduced navigation mesh.
    if(!freeAt(e.x,e.y)){
        float best=1e9f;
        for(int p=0;p<gw*gh;p++)if(nav[p]!=255){
            int x=p%gw*6+3,y=p/gw*6+3;
            float d=sq(x-t.x)+sq(y-t.y);
            if(d<best){best=d;e.x=x;e.y=y;}
        }
    }
    addHostile();
}
void dispense(){
    unsigned now=unsigned(elapsed*1000);
    for(int i=0;i<plan.num;i++){
        auto& g=plan.gen[i];
        if(!g.count || now<g.start)continue;
        auto& p=realm.entries[g.source];
        if(g.mode==2){
            float d=4*(sq(hero.x-p.x)+sq((hero.y-p.y)/tilt));
            if(d<sq(g.lo) || (g.hi && d>sq(g.hi)))continue;
            g.start=now+g.period;
        }else g.start=now+g.lo+(g.hi>g.lo?rnd(g.hi-g.lo):0);
        birth(g.source);g.count--;
    }
}
void loadLevel(){
    int scriptOffset=14848+(level*3+difficulty)*3072;
    if(!read(scriptFile,scriptOffset,&plan,sizeof plan))return;
    if(plan.zones>25 || plan.towers>12){fault="BAD PYLONS";return;}
    if(plan.zones && !read(scriptFile,scriptOffset+512,pylons,plan.zones*sizeof(Pylon)))return;
    if(plan.towers && !read(scriptFile,scriptOffset+2816,towers,plan.towers*sizeof(Tower)))return;
    int start=offsets[level+1];u16 header[5];
    if(!read(maps,start,header,sizeof header) || !read(maps,start+512+difficulty*4096,&realm,sizeof realm))return;
    width=header[0];height=header[1];gw=header[2];gh=header[3];
    int n=gw*gh;
    if(gw<3 || gh<3 || n>N || gw!=width/6 || gh!=height/6 || plan.num>18 || plan.count!=realm.people || realm.people>112 ||
       realm.people+realm.items+realm.barrels>256){fault="BAD REALM";return;}
    int offset=start+512+3*4096;
    unsigned size=2*n+header[4];
    if(size>sizeof nav || header[4]%2 || header[4]<2*(gh*6+1)){fault="BAD WALLS";return;}
    if(!read(maps,offset,palette,512) || !read(maps,offset+512,nav,size))return;
    layers=nav+n;rows=reinterpret_cast<const u16*>(nav+2*n);
    if(rows[0]!=gh*6+1 || rows[gh*6]*2!=header[4]){fault="BAD WALL ROWS";return;}
    for(int y=0;y<gh*6;y++){
        int a=rows[y],b=rows[y+1];
        if(a>b || b*2>header[4] || (b-a)%2){fault="BAD WALL INDEX";return;}
        for(int i=a;i<b;i++)if(rows[i]<6 || rows[i]>(gw-1)*6 || (i>a && rows[i]<=rows[i-1])){
            fault="BAD WALL EDGE";return;
        }
    }
    tileBase=(offset+512+size+511)&~511;
    for(int i=0;i<gw;i++)nav[i]=nav[n-1-i]=255;
    for(int i=0;i<gh;i++)nav[i*gw]=nav[i*gw+gw-1]=255;
    if(!freeAt(realm.x,realm.y)){fault="BAD START";return;}
    memset(tags,-1,sizeof tags);backdrop=-1;
    memset(shots,0,sizeof shots);memset(fx,0,sizeof fx);
    hero={};hero.x=realm.x;hero.y=realm.y;
    bool steep=level==4 || level==8 || level==14;
    tilt=steep?.93969262f:.70710678f;
    vertical=steep?.34202014f:.70710678f;
    items=realm.entries+realm.people;barrels=items+realm.items;
    kills=deadCount=hostiles=required=shake=0;flowCell=aimIndex=-1;
    flowAge=elapsed=noticeAge=flash=walkSpeed=stepTimer=noise=helpTime=actionLeft=0;
    demoIndex=mineMode=population=shotsFired=shotsHit=0;pending=-1;
    crouch=doubleBarrel=globalAttack=false;ambientAge=1;grace=1.2f;
    bool deferred[112]={};
    for(int i=0;i<plan.num;i++){
        auto& g=plan.gen[i];
        if(g.source>=realm.people){fault="BAD GENERATOR";return;}
        deferred[g.source]=true;
        g.start=g.mode==2?g.start:g.period;
    }
    for(int i=0;i<realm.people+realm.items+realm.barrels;i++){
        auto p=realm.entries[i];
        if(!freeAt(p.x,p.y) || (i<realm.people?(p.type>=70 || !skin[p.type].colors):p.type>19)){fault="BAD OBJECT";return;}
        if(i>=realm.people)continue;
        if(plan.script[i]>=17){fault="BAD LOGIC";return;}
        if(!deferred[i])birth(i);
    }
    for(int i=0;i<plan.towers;i++)installTower(i);
    dispense();
    if(!carry){memcpy(stock,realm.stock,sizeof stock);selection=0;}
    else for(int i=0;i<20;i++)stock[i]=max(stock[i],realm.stock[i]);
    carry=false;
    if(level==22){memset(stock,0,sizeof stock);stock[10]=1;selection=0;}
    hero.hp=stock[10];
    if(!available(selection))selection=0;
    checkpoint();enter(Playing);
    if(level==22)music(80);
    else {music(-1);play(level?19:18,2);}
}
void diary(int i,bool resume=false){
    level=i;carry=resume;
    if(resume){
        selection=profile.equipped;
        memcpy(stock,profile.items,sizeof stock);
    }
    for(auto& v:voices)v.id=-1;
    music(40+i);enter(Diary);
}
void resumeLevel(){difficulty=profile.diff;diary(profile.stage,true);}
void mainMenu(){
    for(auto& v:voices)v.id=-1;
    music(39);enter(Menu,profile.active?1:0);
}
void nextLevel(){
    profile.cleared|=1u<<level;
    if(level==19 || level==21 || level==22){
        profile.active=0;save();
        for(auto& v:voices)v.id=-1;
        enter(Ending);music(63);return;
    }
    int next=level==15?22:level+1;
    stock[10]=clamp(hero.hp+100,500,1000);
    level=next;checkpoint();diary(next,true);
}
// The LCD has already consumed this frame. Use its memory for the BFS queue.
// The low nibble of layers remains the PC scenery depth.
void flow(){
    int n=gw*gh;
    auto queue=reinterpret_cast<u16*>(screen);
    for(int i=0;i<n;i++)layers[i]&=15;
    flowCell=routeCell(hero.x,hero.y);
    int end=1;queue[0]=flowCell;layers[flowCell]|=0x50;
    int step[]={-1,1,-gw,gw};
    for(int k=0;k<end;k++){
        int j=queue[k];
        for(int d=0;d<4;d++){
            int q=j+step[d];
            if(nav[q]!=255 && !(layers[q]&240)){
                layers[q]|=(d+1)<<4;queue[end++]=q;
            }
        }
    }
    flowAge=.21f;
}
// Walk crossed cell boundaries in order. Visibility and bullets must agree,
// even on a ray that only crosses the corner of a blocked cell.
float traceWall(Position a,float dx,float dy,bool& xwall){
    int y=int(a.y),sy=dy<0?-1:1;
    const u16* span=walkSpan(int(a.x),y);
    if(!span)return 0;
    float ix=dx?1.f/dx:0,iy=dy?1.f/dy:0;
    for(;;){
        float tx=dx?(span[dx>0]-a.x)*ix:2;
        float ty=dy?(y+(dy>0)-a.y)*iy:2;
        if(tx<=ty && (tx<1 || (tx==1 && dx>0))){xwall=true;return tx;}
        if(ty>1 || (ty==1 && dy<0))return 2;
        y+=sy;
        float x=a.x+ty*dx;
        int col=int(x);
        if(dx<0 && x==col && ty<1)col--;
        span=walkSpan(col,y);
        if(!span){xwall=false;return ty;}
    }
}
bool clearLine(Position a,Position b){
    bool side=false;
    return traceWall(a,b.x-a.x,b.y-a.y,side)>1;
}
void move(Entity& e,float x,float y){
    // At most one pixel per axis, including knockback and long LCD frames.
    int steps=1+int(max(fabsf(x),fabsf(y)));x/=steps;y/=steps;
    for(int i=0;i<steps;i++){
        if(freeAt(e.x+x,e.y))e.x+=x;
        if(freeAt(e.x,e.y+y))e.y+=y;
    }
}
void pose(Entity& e,int action,float dt){
    if(action!=e.act){e.act=action;e.frame=0;}
    else e.frame+=dt;
}
void effect(Position p,int kind,float time,float dx=0,float dy=0){
    fx[effectIndex]={p,dx,dy,time,kind};effectIndex=(effectIndex+1)%88;
}
void hurt(Entity& e,int damage){
    if(e.hp<=0 || level==22)return;
    bool player=&e==&hero;
    if(player){
        if(grace>0)return;
        if(e.hit<=0 && voices[2].id<0)play(e.hp<130?73:cosmetic(2)?21:72,2);
        flash=.16f;
    }else {e.alert=6;e.wound=2;e.panic=5;e.think=0;if(hostile(e))helpTime=1.2f;}
    e.hp-=damage;e.hit=.12f;
    if(e.type==turret)effect(e,0,.08f);
    else for(int i=0;i<3;i++)effect(e,1,.28f,cosmetic(64)-32,cosmetic(64)-32);
    if(e.hp>0)return;
    pose(e,3,0);e.fire=0;
    if(player){enter(Dead);play(22,2);return;}
    deadCount++;
    if(e.type==turret){effect(e,2,.43f);play(88,3);}
    else if(voices[2].id<0 && dist(hero,e)<145*145){
        if(level>=20)play(e.type==8?78:cosmetic(2)?77:79,2);
        else play(e.type==8?67+cosmetic(2):64+cosmetic(3),2);
    }
    if(hostile(e)){
        kills++;
        if(kills==required){notify("GOAL MET - PRESS ENTER");play(20,2);}
        else if(kills%6==0)play(cosmetic(2)?19:71,2);
    }
}
void spawn(Position p,float angle,float speed,float time,int kind,int owner,int power){
    for(auto& s:shots)if(s.time<=0){
        s={p,cosf(angle)*speed,sinf(angle)*speed*tilt,time,kind,owner,power,10,kind==3 || kind==6?15.f:0.f,0};return;
    }
}
void explode(Position p,int power,int kind){
    int radius=kind==8?16:kind==6?32:kind==7?46:37;
    if(dist(hero,p)<180*180){shake=kind==8?1:4;if(kind!=8)play(kind==4?7:4,3);}
    effect(p,2,kind==8?.19f:.43f);
    if(voices[2].id<0 && kind!=8 && dist(hero,p)<120*120)play(kind==6 || kind==7?69:70,2);
    for(int j=-1;j<population;j++){
        Entity& e=j<0?hero:npc[j];float d=dist(e,p);
        if(e.hp>0 && d<radius*radius && clearLine(p,e)){
            float mag=max(1.f,sqrtf(d));
            hurt(e,int(power*(1-.65f*mag/radius)));
            if(e.hp<=0 && (&e==&hero || e.type==27))pose(e,11,0);
            if(e.hp>0 && (kind==6 || kind==7 || kind==8))e.fire=2.2f;
            if(kind!=8 && e.type!=turret)move(e,(e.x-p.x)*9/mag,(e.y-p.y)*9/mag);
        }
    }
    for(int i=0;i<realm.barrels;i++){
        auto& b=barrels[i];Position q{float(b.x),float(b.y)};
        if(b.x && dist(q,p)<900){b.x=0;spawn(q,0,0,.13f,4,-1,220);}
    }
    if(kind==6 || kind==7)for(int j=0;j<7;j++){
        Position q{p.x+rnd(45)-22,p.y+rnd(45)-22};
        if(freeAt(q.x,q.y))effect(q,3,2+rnd(20)*.1f);
    }
}
// FireBullets resolves a whole ray in the firing tick. Only the tracer lives
// across frames. Work in horizontal realm units, projecting Z for terrain.
void bullets(Entity& shooter,float angle,int gun,int owner,bool both=false){
    bool player=owner<0;
    int pellets=both?14:gun==1 || gun==2?7:1;
    if(player)shotsFired+=pellets;
    shooter.muzzle=.075f;
    for(int k=0;k<pellets;k++){
        float spread=pellets==1?.035f:.195f;
        float a=angle+(rnd(201)-100)*spread*.01f;
        float dx=cosf(a),dy=sinf(a);
        float range=pellets==1?200:100;
        Position p=shooter;
        for(int bounce=0;bounce<3 && range>1;bounce++){
            float stop=range;int victim=-2,barrel=-1;
            auto test=[&](float x,float y,float radius,int j,int b){
                float rx=x-p.x,ry=(y-p.y)/tilt;
                float t=rx*dx+ry*dy,cross=rx*dy-ry*dx;
                if(t>=0 && t<stop && fabsf(cross)<radius){stop=t;victim=j;barrel=b;}
            };
            for(int j=player?0:-1;j<(player?population:0);j++){
                auto& e=j<0?hero:npc[j];
                if(e.hp>0 && !(j<0 && crouch && !bounce))test(e.x,e.y,5,j,-1);
            }
            for(int j=0;j<realm.barrels;j++){
                auto& b=barrels[j];if(b.x)test(b.x,b.y,4,-2,j);
            }
            bool xwall=false;
            float contact=traceWall(p,dx*stop,dy*stop*tilt,xwall);
            bool wall=contact<=1;
            float t=wall?max(0.f,stop*contact-.02f):stop;
            Position prev{p.x+dx*t,p.y+dy*t*tilt};
            if(k<3 && t>7)effect(p,5,.075f,dx*t,dy*t*tilt);
            if(wall){
                effect(prev,0,.08f);
                if(fabsf(xwall?dx:dy)>.342f || bounce==2)break;
                if(xwall)dx=-dx;else dy=-dy;
                p=prev;range-=t;
                if(k==0 && cosmetic(2))play(13,3);
                continue;
            }
            if(barrel>=0){
                barrels[barrel].x=0;spawn(prev,0,0,.07f,4,-1,255);
            }else if(victim>=-1){
                auto& e=victim<0?hero:npc[victim];
                int damage=player?(gun==0?15:gun==1?8:10):(gun==2?7:10);
                if(victim<0 && stock[4]){
                    damage/=stock[4]*3;stock[4]=max(0,stock[4]-rnd(4));
                    play(85,3);if(!damage)break;
                }
                hurt(e,damage);
                if(player){shotsHit++;if(k==0 && cosmetic(4)==0)play(12,3);}
                if(both && e.type!=turret)move(e,dx*2,dy*2*tilt);
            }
            break;
        }
    }
}
void shoot(int weapon){
    constexpr float intervals[]={.166f,.6f,.1f,.4f,.495f,.495f,.4f,.495f,.09f,.4f};
    constexpr int damage[]={15,8,10,170,210,210,90,175,19,210};
    constexpr int sounds[]={1,2,82,5,6,6,10,9,8,83};
    constexpr int speeds[]={0,0,0,100,125,125,100,125,102,0};
    constexpr float lives[]={0,0,0,1.5f,2,2,.96f,1.5f,.48f,90};
    bool both=weapon==1 && stock[0] && (doubleBarrel || !stock[7]) && stock[16]>=2;
    if(weapon)stock[ammo[weapon]]-=both?2:1;
    if(weapon<3)bullets(hero,hero.angle,weapon,-1,both);
    else spawn(hero,hero.angle,speeds[weapon],lives[weapon],weapon==9?9+mineMode:weapon,-1,damage[weapon]);
    hero.delay=intervals[weapon]+clamp(hero.delay,-.06f,0.f);
    play(both?87:sounds[weapon]);noise=.8f;
    if(!available(selection))cycle(1);
}
void arm(int weapon){
    if(weapon<3 || weapon==8){shoot(weapon);return;}
    bool launch=weapon==4 || weapon==5 || weapon==7;
    actionWeapon=pending=weapon;
    auto clip=models[0].clip[launch?9:5];
    releaseTime=cues[launch].release*.001f;actionLeft=clip.count*clip.step*.001f;
    pose(hero,launch?9:5,0);
    hero.frame=0;hero.delay=0;
}
void projectiles(float dt){
    for(auto& s:shots){
        if(s.time<=0)continue;
        s.time-=dt;s.age+=dt;
        bool impact=false;
        if(s.kind>=9){
            // Proximity, timed, bouncing and radio-controlled mines.
            if(s.age<5)continue;
            if(s.age-dt<5)play(84,3);
            bool trigger=s.kind==10 && s.age>=6;
            if(s.kind==9 || s.kind==11)for(int j=0;j<population;j++){
                auto& e=npc[j];
                if(e.hp>0 && dist(e,s)<(s.kind==11?900:100)){trigger=true;break;}
            }
            if(trigger && s.time>.15f)s.time=.15f;
            if(s.time<=0){
                if(s.kind==11)for(int i=0;i<16;i++){
                    Entity mine={};mine.x=s.x;mine.y=s.y;bullets(mine,i*.3926991f,0,-1);
                }
                explode(s,s.power,9);
            }
            continue;
        }
        if(s.kind==3 || s.kind==6){
            s.vz-=78*dt;s.z+=s.vz*dt;
            if(s.z<=0){
                if(s.kind==6)impact=true;
                else {
                    if(s.vz<-14)play(23,3);
                    s.z=0;s.vz=s.vz<-20?-s.vz*.2f:0;
                    float speed=sqrtf(sq(s.vx)+sq(s.vy/tilt));
                    if(speed>0){
                        float scale=max(0.f,min(speed-150*dt,24.75f))/speed;
                        s.vx*=scale;s.vy*=scale;
                    }
                }
            }
        }
        if(s.kind==5){
            float best=120*120;
            for(int i=0;i<population;i++){
                auto& e=npc[i];float d=dist(e,s);
                if(e.hp>0 && hostile(e) && d<best && d>1 && clearLine(s,e)){
                    best=d;float rate=125/sqrtf(sq(e.x-s.x)+sq((e.y-s.y)/tilt));
                    float blend=min(1.f,dt*6);
                    s.vx+=(rate*(e.x-s.x)-s.vx)*blend;s.vy+=(rate*(e.y-s.y)-s.vy)*blend;
                }
            }
        }
        int steps=int(max(fabsf(s.vx),fabsf(s.vy))*dt)+1;
        for(int k=0;k<steps && !impact;k++){
            float x=s.x+s.vx*dt/steps,y=s.y+s.vy*dt/steps;
            if(!freeAt(x,y)){
                if(s.kind==3){
                    if(!freeAt(x,s.y))s.vx=-s.vx;else s.vy=-s.vy;
                    s.vx*=.33f;s.vy*=.33f;
                    play(23,3);continue;
                }
                impact=true;break;
            }
            s.x=x;s.y=y;
            if(s.kind==3)continue;
            for(int j=s.owner<0?0:-1;j<(s.owner<0?population:0);j++){
                auto& e=j<0?hero:npc[j];
                if(e.hp>0 && dist(e,s)<25){impact=true;break;}
            }
            if(s.kind!=9)for(int j=0;j<realm.barrels;j++){
                auto& b=barrels[j];
                if(b.x && sq(s.x-b.x)+sq(s.y-b.y)<25){
                    b.x=0;impact=true;spawn(s,0,0,.07f,4,-1,255);break;
                }
            }
        }
        if(impact || s.time<=0){
            Shot hit=s;s.time=0;
            if(hit.kind!=8 || impact)explode(hit,hit.power,hit.kind);
        }
    }
    for(auto& f:fx)if(f.time>0){
        f.time-=dt;
        if(f.kind==1){f.x+=f.dx*dt;f.y+=f.dy*dt;}
        if(f.kind==3 && int((f.time+dt)*5)!=int(f.time*5)){
            for(int j=-1;j<population;j++){
                auto& e=j<0?hero:npc[j];if(e.hp>0 && dist(e,f)<81){e.fire=2;hurt(e,10);}
            }
        }
    }
}
#include "behavior.inc"
void collect(){
    bool taken=false;
    for(int i=0;i<realm.items;i++){
        auto& p=items[i];
        if(!p.x || sq(hero.x-p.x)+sq(hero.y-p.y)>85)continue;
        int slot=p.type;
        if(slot==10){
            if(hero.hp>=1000)continue;
            hero.hp=min(1000,hero.hp+p.amount);
        }else {
            constexpr int normal[]={1,1,1,1,100,1,1,1,1,1,1000,10,10,5,5,100,50,250,5,5};
            constexpr int pack[]={1,1,1,1,100,1,1,1,1,1,1000,20,20,15,15,100,100,500,10,15};
            int limit=stock[3]?pack[slot]:normal[slot];
            if(stock[slot]>=limit)continue;
            stock[slot]=min(limit,stock[slot]+int(p.amount));
            if(slot==3)notify("BACKPACK");
            if(slot==0){doubleBarrel=true;notify("DOUBLE BARREL");}
        }
        p.x=0;taken=true;
        for(int j=1;j<10;j++)if(ownership[j]==slot)notify(labels[j]);
    }
    if(taken){play(11,2);if(noticeAge<=0)notify("PICKED UP SUPPLIES");}
}
void finale(){
    // index.rdx stores the final PC input recording at 1000 / 15 ms per tick.
    while(demoIndex<481 && demoIndex*.066f<=elapsed){
        unsigned word=demo[demoIndex++];
        int angle=word&1023;
        if(angle)hero.angle-=(angle-360)*.017453293f;
        bool walking=word&0x8000,fire=word&0x20000;
        if(word&0x1f00000)selection=clamp(int((word>>20)&31)-2,0,9);
        walkSpeed=clamp(walkSpeed+(walking?33.f:-33.f),0.f,60.f);
        move(hero,cosf(hero.angle)*walkSpeed*.066f,sinf(hero.angle)*tilt*walkSpeed*.066f);
        if(fire)noise=.6f;
        noise-=.066f;
        pose(hero,word&0x80000?4:fire?2:walking?1:0,.066f);
        actors(.066f);
    }
    if(elapsed>=demoLength+15)nextLevel();
}
constexpr const char* mines[]={"PROXIMITY MINE","TIMED MINE","BOUNCING BETTY","REMOTE MINE"};
void simulate(unsigned keys,unsigned edge,float dt){
    elapsed+=dt;flash-=dt;noticeAge-=dt;flowAge-=dt;hero.hit-=dt;hero.muzzle-=dt;
    if(level==22){finale();return;}
    hero.delay-=dt;ambientAge-=dt;grace-=dt;noise-=dt;helpTime-=dt;stepTimer-=dt;
    dispense();burn(hero,dt);if(hero.hp<=0)return;
    if(ambientAge<=0){
        constexpr int ambient[]={27,30,26,24,37,31,25,26,29,32,34,28,24,27,34,33,36,26,35,38,24,28};
        play(ambient[level],3);ambientAge=5+cosmetic(8);
    }
    if(shake)shake--;
    if(actionLeft<=0){
        for(int i=0;i<10;i++)if(edge&(1u<<(22+i))){
            if(i==9 && i==selection){mineMode=(mineMode+1)%4;notify(mines[mineMode]);}
            else if(i==1 && i==selection && stock[0] && stock[7]){
                doubleBarrel=!doubleBarrel;notify(doubleBarrel?"DOUBLE BARREL":labels[1]);
            }else choose(i);
        }
        if(edge&NextWeapon)cycle(1);
        if(edge&PrevWeapon)cycle(-1);
    }
    if(edge&Use)for(auto& s:shots)if(s.kind==12 && s.time>0 && s.age>=5)s.time=.01f;
    int dx=!!(keys&Right)-!!(keys&Left),dy=!!(keys&Brake)-!!(keys&Gas);
    int ax=!!(keys&AimRight)-!!(keys&AimLeft),ay=!!(keys&AimDown)-!!(keys&AimUp);
    bool firing=(keys&(Hand|Action)) || ax || ay;
    bool wasDown=crouch;
    crouch=(keys&Duck) && !firing && actionLeft<=0;
    if(wasDown && !crouch){actionLeft=.4f;actionWeapon=-1;pose(hero,6,0);}
    bool walking=(dx || dy) && !crouch;
    float target=keys&Collect?42.5f:60.f;
    walkSpeed=walking?min(target,walkSpeed+500*dt):0;
    float speed=walkSpeed*(dx&&dy?.7071f:1)*dt;
    if(walking){
        move(hero,dx*speed,dy*speed*tilt);
        if(stepTimer<=0){stepTimer=keys&Collect?.34f:.245f;if(voices[3].id<0)play(86,3);}
    }
    if(flowCell<0 || (flowAge<=0 && routeCell(hero.x,hero.y)!=flowCell))flow();
    collect();aimIndex=-1;
    if(ax || ay)hero.angle=atan2f(ay,ax);
    else{
        if(dx || dy)hero.angle=atan2f(dy,dx);
        if(!manualAim){
            float best=sq(selection==1 || selection==2?98.f:selection==8?48.f:150.f);
            for(int i=0;i<population;i++){
                auto& e=npc[i];float d=sq(e.x-hero.x)+sq((e.y-hero.y)/tilt);
                if(e.hp>0 && hostile(e) && d<best && clearLine(hero,e)){
                    best=d;aimIndex=i;
                }
            }
            if(aimIndex>=0 && (keys&(Hand|Action))){
                auto& e=npc[aimIndex];hero.angle=atan2f((e.y-hero.y)/tilt,e.x-hero.x);
            }
        }
    }
    if(actionLeft<=0 && hero.delay<=0){
        if((keys&Action) && stock[11]>0)arm(3);
        else if((keys&Hand) || ax || ay)arm(selection);
    }
    if(actionLeft>0){
        actionLeft-=dt;hero.frame+=dt;
        if(pending>=0 && hero.frame+.00001f>=releaseTime){hero.delay=0;shoot(pending);pending=-1;}
    }else{
        bool strafe=walking && firing && fabsf(dx*cosf(hero.angle)+dy*sinf(hero.angle))<.55f;
        int act=hero.fire>0?10:crouch?4:walking?(strafe?8:firing?1:7):firing || hero.delay>0?2:0;
        pose(hero,act,dt);
    }
    if(hero.fire>0 && crouch)hero.fire=0;
    actors(dt);projectiles(dt);
}
void credits(){
    if(!read(scriptFile,6656,nav,creditCount*37))return;
    music(81);enter(Credits);
}
void update(unsigned keys,unsigned edge,float dt){
    bool ok=edge&(Start|Hand),back=edge&Pause;
    int horizontal=!!(edge&(Right|AimRight|NextWeapon))-!!(edge&(Left|AimLeft|PrevWeapon));
    int vertical=!!(edge&(Brake|AimDown))-!!(edge&(Gas|AimUp));
    auto scroll=[&](int n){focus=(focus+n+vertical)%n;if(vertical)play(0);};
    switch(state){
    case Title:if(ok || back || age>4)mainMenu();break;
    case Menu:
        scroll(6);
        if(back)focus=5;
        if(ok){
            play(0);
            if(focus==0 || focus==2){selection=0;menuFrom=focus;enter(Choose);}
            else if(focus==1){if(profile.active)resumeLevel();else notify("NO SAVED GAME");}
            else if(focus==5)exitRequested=true;
            else {menuFrom=focus;enter(focus==3?Settings:Help);}
        }
        noticeAge-=dt;break;
    case Choose:
        scroll(3);
        if(focus==0){
            if(menuFrom==2)selection=(selection+22+horizontal)%22;
            else if(horizontal)selection=selection==0?(horizontal>0?16:20):selection==16?(horizontal>0?20:0):(horizontal>0?0:16);
        }
        if(focus==1)difficulty=(difficulty+3+horizontal)%3;
        if(ok){if(focus==2)diary(selection);else focus++;}
        if(back)enter(Menu,menuFrom);
        break;
    case Settings:
        scroll(4);
        if(horizontal || ok){
            if(focus==0)volume=clamp(volume+(horizontal?horizontal:1),0,10);
            if(focus==1)muted=!muted;
            if(focus==2)manualAim=!manualAim;
            play(0);
        }
        if(back || (ok && focus==3)){save();enter(menuFrom<3?PauseMenu:Menu,menuFrom);}
        break;
    case Help:if(ok || back)enter(menuFrom==4?Menu:PauseMenu,menuFrom);break;
    case Diary:if(back)mainMenu();else if(ok || age>9)loadLevel();break;
    case Playing:
        if(level==22 && (edge&Start))nextLevel();
        else if(back)enter(PauseMenu);
        else if(edge&Map)enter(Overview);
        else if((edge&Start) && kills>=required && level!=22)enter(Complete);
        else simulate(keys,edge,dt);
        break;
    case Overview:if(ok || back || (edge&Map))enter(Playing);break;
    case PauseMenu:
        scroll(5);
        if(back || (ok && focus==0))enter(Playing);
        else if(ok){
            if(focus==1)resumeLevel();
            else if(focus==4)mainMenu();
            else {menuFrom=focus;enter(focus==2?Settings:Help);}
        }
        break;
    case Dead:hero.frame=age;if(back)mainMenu();else if(ok && age>.55f)resumeLevel();break;
    case Complete:if(ok)nextLevel();break;
    case Ending:if(back)mainMenu();else if(ok || age>=clips[63].size/16000.f)credits();break;
    case Credits:if(back || ok || age>(creditCount*12+140)/24.f)mainMenu();break;
    }
}
