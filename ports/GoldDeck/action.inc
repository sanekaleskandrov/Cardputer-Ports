// BSP ladders connect two standing-hull landings, including isolated upper floors.
int ladder(){
    float best=76;int result=-1;
    for(unsigned i=1;i<entities;i++)if(ent[i].type==30){
        for(int k:{int(ent[i].id),int(ent[i].angle)}){
            float d=range(k);
            if(d<best&&fabsf(p.z-nav[k].z)<48){best=d;result=k;}
        }
    }
    return result;
}
// Movement adapted from HLSDK pm_shared.c (PM_Friction / PM_Accelerate).
// Hull 1 was sampled by world.py. Integrate with bounded steps to avoid skipping links.
void move(unsigned keys,unsigned tap,float dt){
    p.yaw+=(bool(keys&LookLeft)-bool(keys&LookRight))*dt*((keys&Duck)?1.05f:2.33f)*(scoped?.35f:1);
    p.pitch=clamp(p.pitch+dt*(scoped?.45f:1.25f)*(bool(keys&DoorKey)-bool(keys&Job)),-.75f,.75f);
    if(tap&Use)p.pitch=0;
    dx=cosf(p.yaw);dy=sinf(p.yaw);
    if((tap&Collect)&&climbTo<0){
        climbFrom=ladder();
        if(climbFrom>=0){climbTo=neighbor(climbFrom,4);climbing=0;p.up=p.vz=p.vx=p.vy=0;}
    }
    if(climbTo>=0){
        climbing=min(1.f,climbing+dt*190/abs(nav[climbTo].z-nav[climbFrom].z));
        p.x=nx(climbFrom)+(nx(climbTo)-nx(climbFrom))*climbing;
        p.y=ny(climbFrom)+(ny(climbTo)-ny(climbFrom))*climbing;
        p.z=nav[climbFrom].z+(nav[climbTo].z-nav[climbFrom].z)*climbing;
        p.id=climbing<.5f?climbFrom:climbTo;
        if(climbing==1)climbTo=-1;
        return;
    }
    float f=bool(keys&Gas)-bool(keys&Brake),r=bool(keys&Right)-bool(keys&Left);
    float wx=dx*f+dy*r,wy=dy*f-dx*r;
    if(f&&r){wx*=.707107f;wy*=.707107f;}
    if((tap&Jump)&&p.up<=0)p.vz=268;
    while(dt>.00001f){
        float h=min(.02f,dt);dt-=h;
        p.up+=p.vz*h-400*h*h;p.vz-=800*h;
        if(p.up<=0)p.up=p.vz=0;
        float speed=distance(p.vx,p.vy);
        if(speed>.01f&&!p.up){
            float ratio=max(0.f,speed-max(100.f,speed)*4*h)/speed;
            p.vx*=ratio;p.vy*=ratio;
        }
        float wish=guns[p.gun].speed*((keys&Duck)?.45f:1);
        float add=(p.up?30.f:wish)-wx*p.vx-wy*p.vy;
        if(add>0){float a=min(add,10*h*wish);p.vx+=a*wx;p.vy+=a*wy;}
        for(int axis=0;axis<2;axis++){
            float& q=axis?p.y:p.x;float& v=axis?p.vy:p.vx;
            float mid=axis?ny(p.id):nx(p.id),d=q+h*v-mid;
            if(fabsf(d)>16){
                int k=neighbor(p.id,axis*2+(d<0));
                if(k<0){v=0;continue;}
                p.id=k;
            }
            q+=h*v;
        }
        p.z+=min(1.f,16*h)*(nav[p.id].z-p.z);
        float old=p.walk;p.walk+=speed*h*.025f;
        if(int(old/3.14f)!=int(p.walk/3.14f)&&!p.up&&sample>=sound.n)sfx(10,0);
    }
}
struct Vertex {int16_t x,y,z,u,v;};
struct Vec {float x,y,z;};
Vec sub(Vertex a,Vertex b){return {float(a.x-b.x),float(a.y-b.y),float(a.z-b.z)};}
Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
// Occlusion against the same convex BSP faces used by the renderer.
float trace(Vec from,Vec ray,bool smash=false){
    float nearest=1;
    int hitTag=0;
    for(unsigned at=0;at+4<=bytes;){
        int n=geo[at+1],tag=geo[at+3];auto v=(const Vertex*)(geo+at+4);
        at+=4+10*n;if(n<3||at>bytes)return false;
        if(broken[tag])continue;
        Vec norm=cross(sub(v[1],v[0]),sub(v[2],v[0]));
        float den=dot(ray,norm);
        if(fabsf(den)<.001f)continue;
        float t=dot({v->x-from.x,v->y-from.y,v->z-from.z},norm)/den;
        if(t<=.0001f||t>=nearest)continue;
        Vec hit={from.x+t*ray.x,from.y+t*ray.y,from.z+t*ray.z};
        bool inside=true;
        for(int i=0,j=n-1;i<n;j=i++){
            auto a=v[j];
            if(dot(cross(sub(v[i],a),{hit.x-a.x,hit.y-a.y,hit.z-a.z}),norm)<-.01f){inside=false;break;}
        }
        if(inside){
            if(!smash)return 0;
            nearest=t;hitTag=tag;
        }
    }
    if(hitTag){broken[hitTag]=true;marker=.12f;}
    return nearest;
}
bool clearRay(float x,float y,float z,bool smash=false){
    return trace({p.x,p.y,eye},{x-p.x,y-p.y,z-eye},smash)==1;
}
void faceOpenLane(){
    auto open=[](float yaw,float d){
        return clearRay(p.x+d*cosf(yaw),p.y+d*sinf(yaw),eye);
    };
    if(open(p.yaw,120))return;
    // Some original starts look back into the previous level's portal.
    float best=0,heading=p.yaw;
    for(int i=1;i<16;i++){
        float yaw=p.yaw+i*(22.5f*rad);
        if(!open(yaw,94))continue;
        float score=2*open(yaw,340)+open(yaw-.3f,140)+open(yaw+.3f,140)+.3f*cosf(yaw-p.yaw);
        if(score>best){heading=yaw;best=score;}
    }
    p.yaw=heading;
}
bool crab(const Actor& a){return !CS&&a.kind==1;}
float leap(const Actor& a){
    if(!combat())return 0;
    if(a.kind==7)return 40+12*sinf(clockSec*3);
    if(a.kind==12)return 16+10*sinf(clockSec);
    return crab(a)?44.f*sinf(a.attack*13.09f):0;
}
float center(const Actor& a){
    if(CS)return a.z+7;
    float z=crab(a)?-27:a.kind==4||a.kind==5?-15:a.kind==12?206:a.kind>=10?58:7;
    return a.z+z+leap(a);
}
void finish(bool win){
    if(mode!=Playing)return;
    mode=win?Won:Lost;
    if(CS){
        score[win?side:1-side]++;
        money=min(16000,money+(win?3250:1400));
        sfx((win!=bool(side))?8:9,5);
    }else if(win)sfx(level==59?55:7,4);
    if(CS&&(training||solo()))return;
    if(win){saved.wins++;completed()|=levelBit();}else saved.losses++;
    persist();
}
#include "mission.inc"
void switchGun(int id){
    if(!(owns&(1<<id)))return;
    scoped=secondShot=false;burstLeft=0;p.gun=id;p.reload=p.burst=0;p.cycle=.17f;note(guns[id].label);
}
bool allowed(int id){
    if(id==slots+1)return side&&demolition();
    if(id==1||id==11||id==12||id==17||id==19||id==23)return !side;
    if(id==3||id==10||id==13||id==16||id==20||id==22)return side;
    return id!=0&&id!=2&&id!=24;
}
float interactionTime(){return side?(kit?5.f:10.f):3.f;}
constexpr int shopSize=slots+2;
int shopStep(int item,int d){
    do{item=(item+d+shopSize)%shopSize;}while(!allowed(item));
    return item;
}
void buy(int id){
    if(!CS||!allowed(id)||(!training&&(clockSec>25||range(ent[side].id)>410))||(vip()&&side)){note("BUY UNAVAILABLE");return;}
    if(id==slots+1){
        if(money>=kitPrice&&!kit){kit=true;money-=kitPrice;note("DEFUSE KIT");}
        else note("NO PURCHASE");
    }else if(id==slots){
        if(money>=650&&p.armor<100){p.armor=100;money-=650;note("KEVLAR");}
        else note("NO PURCHASE");
    }else if((owns&(1<<id))&&p.clip[id])switchGun(id);
    else if(money>=guns[id].price){
        money-=guns[id].price;owns|=1<<id;p.clip[id]=guns[id].clip;switchGun(id);
    }else note("NOT ENOUGH CASH");
}
// Adapted from ReGameDLL_CS wpn_ak47.cpp and wpn_m4a1.cpp (MIT).
float inaccuracy(){
    const auto& g=guns[p.gun];
    if(!CS||!g.divisor)return 0;
    const bool ak=p.gun==1;
    float accuracy=min(ak?1.25f:1.f,float(p.burst*p.burst*p.burst)/g.divisor+(ak?.35f:.3f));
    if(p.up||sq(p.vx)+sq(p.vy)>140*140)return (ak?.04f:.035f)+(p.up?.4f:.07f)*accuracy;
    return (ak?.0275f:.02f)*accuracy;
}
bool meleeWeapon(){return p.gun==(CS?24:1);}
bool hasScope(){return CS?(p.gun==5||p.gun==8||p.gun==10||p.gun==11||p.gun==22||p.gun==23):p.gun==5;}
bool alt(){return (altModes&(1<<p.gun))!=0;}
bool silenced(){return CS&&(p.gun==2||p.gun==3)&&alt();}
bool triple(){return CS&&(p.gun==0||p.gun==13)&&alt();}
void death(int victim,int attacker){
    deaths[victim]++;
    if(attacker>=0&&attacker!=victim)kills[attacker]++;
    feedFrom=attacker;feedTo=victim;feedTime=3;
    if(!ally(victim))alive--;
    if(victim==carrier){
        dropped=victim==playerId?p.id:bots[victim].id;
        carrier=worker=-1;plant=botPlant=0;
    }
    if(victim==playerId){
        fallen.x=p.x;fallen.y=p.y;fallen.z=p.z;fallen.angle=p.yaw;fallen.kind=playerSkin;
        shop=-1;scoped=false;burstLeft=0;plant=p.reload=p.kick=0;
        if(vip()&&side)finish(false);
    }
}
void hurtBot(Actor& a,int damage,bool head){
    if(CS&&ally(int(&a-bots)))return;
    a.hp-=damage;a.hit=.1f;marker=.13f;
    if(a.hp<=0){
        frags++;
        if(CS){death(int(&a-bots),playerId);money=min(16000,money+300);}
        else alive--;
        note(head?"HEADSHOT":"ELIMINATED");
    }
}
int station(){
    for(unsigned i=1;i<entities;i++){
        auto e=ent[i];
        if((e.type==33||e.type==34)&&e.angle&&range(e.id)<68&&fabsf(p.z-nav[e.id].z)<54
           &&(e.type==33?p.hp:p.armor)<100)return i;
    }
    return -1;
}
void support(unsigned keys,unsigned tap,float dt){
    int unit=station();
    if(unit>=0&&(keys&Action)){
        auto& e=ent[unit];int& value=e.type==33?p.hp:p.armor;
        chargeTime-=dt;
        if(chargeTime<=0){
            if(sample>=sound.n||priority<2)sfx(e.type==33?62:63,2);
            chargeTime+=.1f;value++;e.angle--;
        }
    }else chargeTime=0;
    int selected=-1;float best=100;
    for(int i=0;i<civilianCount;i++){
        auto& a=civilians[i];float d=range(a.id);
        if(d<best&&fabsf(p.z-a.z)<68){selected=i;best=d;}
    }
    for(int i=0;i<civilianCount;i++){
        auto& a=civilians[i];bool doctor=a.kind==13;
        a.wait=max(0.f,a.wait-dt);
        if(unit<0&&(tap&Action)&&i==selected){
            if(doctor&&p.hp<100&&a.wait<=0){
                p.hp=min(100,p.hp+scientist_heal);a.wait=30;sfx(59,4);note("TREATED");a.hp=1;
            }else{
                a.hp=a.hp==1?100:1;note(a.hp==1?"FOLLOWING":"WAIT HERE");
                if(a.hp==1)sfx(doctor?60:61,3);
            }
        }
        a.attack=1;
        if(a.hp!=1)continue;
        if(!doctor&&!a.wait&&range(a.id)<380){
            for(int j=0;j<botCount;j++){
                Actor& b=bots[j];if(b.hp<=0||distance(b.x-a.x,b.y-a.y)>600)continue;
                if(!trace({a.x,a.y,a.z+18},{b.x-a.x,b.y-a.y,center(b)-a.z-18}))continue;
                a.angle=atan2f(b.y-a.y,b.x-a.x);a.wait=.9f;
                sfx(0,2);hurtBot(b,8,false);break;
            }
        }
        if(range(a.id)>86||fabsf(p.z-a.z)>55){a.attack=0;follow(a,dt*148);}
        else a.angle=atan2f(p.y-a.y,p.x-a.x);
    }
}
void projectiles(float dt){
    blast=max(0.f,blast-dt);smoke=max(0.f,smoke-dt);blind=max(0.f,blind-dt);
    if(shot.t<=0)return;
    bool rocket=shot.kind==6,contact=rocket||shot.kind==2;
    Vec delta={shot.vx*dt,shot.vy*dt,shot.vz*dt};
    float t=trace({shot.x,shot.y,shot.z},delta,true);
    shot.x+=delta.x*t;shot.y+=delta.y*t;shot.z+=delta.z*t;
    shot.t-=dt;
    if(contact){
        if(!rocket)shot.vz-=400*dt;
        if(t<1)shot.t=0;
        for(int i=0;i<botCount;i++){
            Actor& a=bots[i];if(a.hp<=0)continue;
            if(distance(a.x-shot.x,a.y-shot.y)<85&&fabsf(center(a)-shot.z)<(a.kind>=10?150:50))shot.t=0;
        }
    }else{
        shot.vz-=500*dt;
        if(t<1){shot.vx=shot.vy=0;shot.vz=0;}
    }
    if(shot.t>0)return;
    fxX=shot.x;fxY=shot.y;fxZ=shot.z;
    if(shot.kind==27){smoke=9;return;}
    bool stun=shot.kind==26;
    blast=stun?.35f:.23f;
    sfx(CS?(stun?42:41):12,4);
    for(int i=0;i<botCount;i++){
        auto& a=bots[i];if(a.hp<=0)continue;
        float d=sqrtf(sq(a.x-fxX)+sq(a.y-fxY)+sq(center(a)-fxZ));
        if(d>(stun?650:260)||!trace({a.x,a.y,center(a)},{fxX-a.x,fxY-a.y,fxZ-center(a)}))continue;
        if(stun)a.wait=4;
        else hurtBot(a,max(1,int((shot.kind==2?plr_9mmAR_grenade:130)*(1-d/260))),false);
    }
    float d=distance(fxX-p.x,fxY-p.y);
    if(stun){if(d<450&&(fxX-p.x)*dx+(fxY-p.y)*dy>0)blind=1.35f;}
    else if(p.hp&&d<200&&fabsf(fxZ-eye)<180){
        p.hp=max(0,p.hp-int((200-d)*.45f));hurt=.25f;
        if(!p.hp){if(CS)death(playerId,playerId);else finish(false);}
    }
}
void shoot(bool secondary=false){
    auto& g=guns[p.gun];bool melee=meleeWeapon();
    bool rocket=!CS&&p.gun==6,grenade=CS?p.gun>=25:p.gun==9;
    if((rocket||grenade)&&shot.t>0)return;
    secondShot=secondary;
    float spread=inaccuracy();int damage=g.damage,clipCost=melee?0:1,soundId=16+p.gun;
    p.burst=min(p.burst+1,30);p.last=0;p.cycle=g.cycle;
#if CS
    if(silenced()){
        damage=p.gun==2?USP_DAMAGE_SIL:M4A1_DAMAGE_SIL;soundId=48+p.gun-2;
    }
    if(triple()&&p.gun==13)damage=FAMAS_DAMAGE_BURST;
    if(melee&&secondary){damage=KNIFE_STAB_DAMAGE;p.cycle=1.1f;soundId=50;}
#else
    if(p.gun==0){spread=secondary?.1f:.01f;if(secondary)p.cycle=.2f;}
    if(secondary&&p.gun==2){
        launcher--;p.cycle=1;
        shot={p.x,p.y,eye,800*dx,800*dy,800*p.pitch,2.f,2};sfx(44,3);return;
    }
    if(secondary&&p.gun==3){clipCost=2;p.cycle=1.5f;soundId=45;}
#endif
    p.clip[p.gun]-=clipCost;
    flash=.095f;p.kick=min(.14f,p.kick+(melee?.012f:.027f));
    if(rocket||grenade){
        float v=rocket?1100:435;
        shot={p.x,p.y,eye,dx*v,dy*v,v*p.pitch+(rocket?0:160),rocket?1.8f:1.55f,p.gun};
        if(rocket||!CS)sfx(16+p.gun,3);
        if(CS)owns&=~(1<<p.gun);
        return;
    }
    sfx(soundId,3);
    int pellets=CS?(p.gun==7?9:p.gun==18?6:1):p.gun==3?(secondary?12:6):1;
    for(int k=0;k<pellets;k++){
        float variance=pellets>1?.075f:spread;
        float sx=(int(random16())-32768)*variance/32768;
        float sy=(int(random16())-32768)*variance/32768;
        float nearest=melee?90.f:2400.f;Actor* victim=nullptr;bool head=false;
        for(int i=0;i<botCount;i++){
            auto& a=bots[i];if(a.hp<=0||ally(i))continue;
            float x=a.x-p.x,y=a.y-p.y,z=x*dx+y*dy;
            if(z<0||z>=nearest)continue;
            float off=fabsf(x*dy-y*dx-z*sx),height=eye+(p.pitch+p.kick+sy)*z;
            float assist=min(24.f,z*.036f);
            float radius=a.kind==12?95:a.kind>=10?66:17;
            float half=a.kind==12?155:a.kind>=10?95:crab(a)?(melee?72.f:18+min(46.f,z*.2f)):35+assist;
            if(off>radius+assist||fabsf(height-center(a))>half)continue;
            if(!clearRay(a.x,a.y,center(a))&&!(a.kind>=10&&clearRay(a.x,a.y,a.z+8)))continue;
            victim=&a;nearest=z;head=!crab(a)&&a.kind<9&&height>a.z+18&&height<a.z+44&&off<14;
        }
        if(!victim){
            if(!k)clearRay(p.x+dx*nearest,p.y+dy*nearest,eye+p.pitch*nearest,true);
            continue;
        }
        hurtBot(*victim,damage*(head?(CS?4:2):1),head);
    }
}
void weapons(unsigned keys,unsigned tap,float dt){
    if((tap&AimKey)&&CS){
        if(shop>=0)shop=-1;
        else if(vip()&&side)note("VIP / USP ONLY");
        else if(!training&&(clockSec>25||range(ent[side].id)>410))note("OUTSIDE BUY ZONE");
        else shop=2*side+1;
        return;
    }
    if(shop>=0){
        int d=bool(tap&(Right|Brake|LookRight))-bool(tap&(Left|Gas|LookLeft));
        if(d)shop=shopStep(shop,d);
        if(tap&(Start|Action|Hand)){buy(shop);shop=-1;}
        if(!training&&(clockSec>25||range(ent[side].id)>410))shop=-1;
        return;
    }
    if((tap&CameraKey)&&hasScope()){scoped=!scoped;if(CS)sfx(51,2);}
    if(tap&(PrevWeapon|NextWeapon)){
        int d=(tap&NextWeapon)?1:slots-1;
        for(int i=1;i<=slots;i++){int j=(p.gun+i*d)%slots;if(owns&(1<<j)){switchGun(j);break;}}
    }
    const auto& g=guns[p.gun];int &clip=p.clip[p.gun],&ammo=p.ammo[p.gun];
    p.last+=dt;if(p.last>.32f)p.burst=0;
    p.cycle=max(0.f,p.cycle-dt);
    if(CS&&p.gun>=25&&!clip&&!p.cycle){switchGun(side*2);return;}
    if(burstLeft){
        burstDelay-=dt;
        float remaining=p.cycle;
        while(burstLeft&&burstDelay<=0){
            shoot();burstLeft--;burstDelay+=p.gun==13?.05f:.1f;
        }
        p.cycle=remaining;return;
    }
    if(!p.reload&&!p.cycle&&!plant&&(keys&CameraKey)&&!hasScope()){
#if CS
        if((tap&CameraKey)&&(p.gun==0||p.gun==13||p.gun==2||p.gun==3)){
            altModes^=1<<p.gun;
            if(p.gun==2||p.gun==3){
                p.cycle=p.gun==2?USP_ADJUST_SIL_TIME:2;
                sfx(52+2*(p.gun-2)+!alt(),3);note(alt()?"SILENCER ON":"SILENCER OFF");
            }else {p.cycle=.3f;note(alt()?"BURST FIRE":p.gun==13?"FULL AUTO":"SINGLE FIRE");}
            return;
        }
        if(meleeWeapon()){shoot(true);return;}
#else
        if((p.gun==0&&clip)||(p.gun==2&&launcher&&shot.t<=0)||(p.gun==3&&clip>=2)){shoot(true);return;}
#endif
    }
    if(p.reload>0){
        p.reload=max(0.f,p.reload-dt);
        if(!p.reload){int n=min(g.clip-clip,ammo);ammo-=n;clip+=n;}
    }else if(((tap&Reload)||(!clip&&(keys&(Hand|Start))))&&ammo&&clip<g.clip){
        p.reload=g.reload;sfx(!CS&&(p.gun==4||p.gun==5)?10+p.gun:4,3);
    }else if(!p.cycle&&(keys&(Hand|Start))&&clip&&!plant){
        shoot();
        if(triple()){
            burstLeft=min(2,clip);burstDelay=p.gun==13?.05f:.1f;p.cycle=p.gun==13?.55f:.5f;
        }
    }
}
#include "teams.inc"
void think(float dt){
    if(CS){squads(dt);return;}
    int goal=botGoal();
    if(route!=goal&&(pathTime<=0||bomb>=0))makePath(goal);
    for(int i=0;i<botCount;i++){
        Actor& a=bots[i];if(a.hp<=0)continue;
        float x=p.x-a.x,y=p.y-a.y,d=distance(x,y);
        a.wait-=dt;a.hit=max(0.f,a.hit-dt);a.attack=max(0.f,a.attack-dt);
        bool ranged=CS||(a.kind>=2&&a.kind!=4);
        float along=clamp(((fxX-a.x)*x+(fxY-a.y)*y)/max(1.f,d*d),0.f,1.f);
        bool blocked=smoke>0&&distance(fxX-a.x-along*x,fxY-a.y-along*y)<125;
        float reach=a.kind==4?190:a.kind==10?265:a.kind==11?190:a.kind==12?1800:ranged?780:crab(a)?79:64;
        bool attack=!blocked&&d<reach&&fabsf(a.z-p.z)<(ranged?300:50)&&clearRay(a.x,a.y,center(a));
        if(attack&&!(vip()&&!side&&!i)){
            a.angle=atan2f(y,x);
            if(a.wait<=0){
                a.attack=.24f;
                a.wait=CS?.66f:crab(a)?1.3f:a.kind==2?1.75f:1.04f;
                if(a.kind>=4)a.wait=a.kind==9?.49f:a.kind==8?.72f:a.kind==12?2.45f:1.55f;
                if(sample>=sound.n||priority<2)sfx(CS?(side?1:3):a.kind>=4?42+a.kind:a.kind==0?9:a.kind==1?8:a.kind==2?11:2,2);
                if(!ranged||random16()%100<unsigned(79-d*.056f)){
                    int amount=CS?11:crab(a)?6:a.kind==2?14:9;
                    if(a.kind==4)amount=max(2,int(houndeye_dmg_blast*(1-d/reach)));
                    if(a.kind==5)amount=d<70?bullsquid_dmg_bite:bullsquid_dmg_spit;
                    if(a.kind==6&&d<75)amount=agrunt_dmg_punch;
                    if(a.kind==7)amount=controller_dmgball;
                    if(a.kind>=10)amount=a.kind==12?20:25;
                    int absorb=min(amount/2,p.armor);p.armor-=absorb;p.hp=max(0,p.hp-amount+absorb);hurt=.23f;
                    if(!p.hp){finish(false);return;}
                }
            }
            continue;
        }
        if(a.kind!=9&&a.kind!=12)follow(a,dt*(CS?(rescue()&&!side?192.f:126.f)+11*i:a.kind==8?190.f:crab(a)?97.f:a.kind==0?56.f:85.f));
    }
}
int nearby(){
    if(!demolition())return -1;
    for(int i=2;i<=3;i++)if(range(ent[i].id)<148&&fabsf(p.z-nav[ent[i].id].z)<80)return ent[i].id;
    return -1;
}
void objectives(unsigned keys,float dt){
    if(!CS){
        for(unsigned i=1;i<entities;i++){
            auto& e=ent[i];
            if(e.type<8||e.type>13||range(e.id)>44||fabsf(nav[e.id].z-p.z)>56)continue;
            if(e.type==8){if(p.hp>=100)continue;p.hp=min(100,p.hp+15);note("HEALTH +15");}
            else if(e.type==9){if(p.armor>=100)continue;p.armor=min(100,p.armor+15);note("HEV +15");}
            else {p.ammo[e.type==10?0:e.type==13?2:3]+=16;note("AMMO +16");}
            e.type=0;sfx(7);
        }
        if(!alive)finish(true);
        return;
    }
    if(!solo()||bomb>=0)timeLeft-=dt;
    beep-=dt;
    if(rescue()||vip()){escort(keys,dt);return;}
    if(bomb>=0&&beep<=0){beep=clamp(timeLeft*.075f,.15f,1.f);if(sample>=sound.n)sfx(13);}
    if(!solo()&&!alive&&(!side||bomb<0)){finish(true);return;}
    if(!friendsAlive()&&(side||bomb<0)){finish(false);return;}
    if(timeLeft<=0){
        finish((bomb>=0)!=bool(side));
        if(bomb>=0)sfx(14,6);
        return;
    }
    if(!side&&p.hp&&dropped>=0&&range(dropped)<50&&fabsf(p.z-nav[dropped].z)<50){
        carrier=playerId;dropped=-1;
    }
    int target=side?bomb:carrier==playerId?nearby():-1;
    if((keys&Action)&&target>=0&&(side?range(target)<90&&fabsf(p.z-nav[target].z)<72:bomb<0)){
        plant+=dt;
        if(plant>=interactionTime()){
            if(side){finish(true);sfx(12,6);return;}
            bomb=p.id;carrier=-1;timeLeft=35;plant=botPlant=0;sfx(11,4);note("BOMB PLANTED");
        }
    }else plant=0;
}
void update(unsigned keys,unsigned tap,float dt){
    clockSec+=dt;pathTime-=dt;hintTime-=dt;feedTime-=dt;
    flash=max(0.f,flash-dt);hurt=max(0.f,hurt-dt);marker=max(0.f,marker-dt);
    if(tram()){ride(keys,tap,dt);return;}
    if(ending()){offer(tap);return;}
    p.kick=max(0.f,p.kick-.19f*dt);
    if(p.hp&&shop<0&&cutscene<=0)move(keys,tap,dt);
    eye=p.z+28+p.up-((keys&Duck)?18.f:0);
    if(!page())return;
    if(story()){lab(tap,dt);return;}
    if(!CS)support(keys,tap,dt);
    projectiles(dt);if(mode!=Playing)return;
    if(p.hp)weapons(keys,tap,dt);
    if(CS&&training&&lesson<5&&p.hp){practice(keys);return;}
    objectives(p.hp?keys:0,dt);
    if(mode==Playing)think(dt);
    if(CS)spectate(tap);
}
