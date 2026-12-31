constexpr int lifePool[]={25,45,60,16,60,40,50,100,50,90,300,8,66,100,100,100,225,250,195,220,180,320,260,280,265,80,170};
constexpr int damage[]={7,14,18,13,20,22,26,25,15,28,40,12,24,22,17,14,23,26,27,25,26,35,30,30,31,20,25};
constexpr int bossLife[]={2000,2800,7485,3400,4400,8000,20000,23000,80000,28000,30000,45000,32000,20000,20000,20000,20000,145000,1250,7000,18000,50000,70000,22000,34000,27000,50000};
constexpr int bossDmg[]={40,18,22,30,32,50,50,45,70,47,50,64,50,50,50,50,50,80,30,26,60,100,80,50,70,60,80};
constexpr int BossCount=sizeof bossLife/sizeof *bossLife;
constexpr int pillarX[]={630,1490,2710,3570};
bool isPillar(int k){return k>=13&&k<=16;}
int bossArt(int k){return k<8?bossPics+4*k:latePics+4*(k-8);}
const char* bossName(int k){
    const char* names[]={tr("Король слизней","KING SLIME"),tr("Глаз Ктулху","EYE OF CTHULHU"),
        tr("Пожиратель миров","EATER OF WORLDS"),tr("Королева пчел","QUEEN BEE"),
        tr("Скелетрон","SKELETRON"),tr("Стена плоти","WALL OF FLESH"),tr("Близнецы","THE TWINS"),tr("Близнецы","THE TWINS"),
        tr("Уничтожитель","THE DESTROYER"),tr("Скелетрон Прайм","SKELETRON PRIME"),tr("Плантера","PLANTERA"),
        tr("Голем","GOLEM"),tr("Культист-лунатик","LUNATIC CULTIST"),tr("Башня солнца","SOLAR PILLAR"),
        tr("Башня вихря","VORTEX PILLAR"),tr("Башня туманности","NEBULA PILLAR"),tr("Башня звезды","STARDUST PILLAR"),
        tr("Лунный лорд","MOON LORD"),tr("Мозг Ктулху","BRAIN OF CTHULHU"),tr("Циклоп-олень","DEERCLOPS"),
        tr("Королева слизней","QUEEN SLIME"),tr("Герцог Рыбокрыл","DUKE FISHRON"),tr("Императрица света","EMPRESS OF LIGHT"),
        tr("Тыквенный король","PUMPKING"),tr("Ледяная королева","ICE QUEEN"),tr("Тарелка марсиан","MARTIAN SAUCER"),tr("Бетси","BETSY")};
    return names[k];
}
int zone(){return biome(tx(),ty());}
int held(){return s.bar[s.slot];}
bool liquid(int t){return t>=Water&&t<=Honey;}
float magnitude(float x,float y){return max(.001f,sqrtf(x*x+y*y));}
void velocity(Body& b,float dx,float dy,float speed){
    float m=speed/magnitude(dx,dy);b.vx=dx*m;b.vy=dy*m;
}
void burst(float x,float y,u16 color,int n,int value=0){
    static int index;
    for(int j=0;j<n;j++){
        auto& a=dust[index++%40];a.x=x;a.y=y;a.vx=(roll(30)-15)*.21f;a.vy=-2-roll(6);
        a.age=.5f;a.color=color;a.amount=j?0:value;
    }
}
void respawn(bool full){
    p={};p.face=1;p.cx=2;p.cy=-1;p.breath=12;p.grace=2;
    p.x=s.spawnX+.5f;p.y=s.spawnY;
    while(p.y>4&&(blocked(tx(),ty())||blocked(tx(),ty()-1)||blocked(tx(),ty()-2)))p.y--;
    p.fall=p.y;
    if(full){s.hp=s.maxhp/2;s.mp=s.maxmp;}
}
void clearFight(){
    memset(mobs,0,sizeof mobs);memset(shots,0,sizeof shots);memset(dust,0,sizeof dust);
    boss=twin={};mobClock=5;bite=wireClock=summonClock=timerClock=0;
}
void beginWorld(int idx,bool fresh){
    if(!selectWorld(idx)){fault=true;return;}
    resetCache();clearFight();manualAim=false;inWorld=true;saveClock=flowClock=0;starClock=7;
    if(fresh){
        u8 en=s.en,music=s.music,v=s.volume,hints=s.hints;
        s={};s.seq=saves[idx].seq;s.en=en;s.music=music;s.volume=v;s.hints=hints;
        s.seed=worldSeed;s.style=buildStyle;s.hp=s.maxhp=100;s.mp=s.maxmp=20;
        s.spawnX=2099;s.spawnY=224;s.day=1;s.time=8.25f;
        grant(CopperSword);grant(CopperPick);grant(CopperAxe);respawn(false);
    }else{
        if(!loadState(s)){fault=true;return;}
        respawn(false);p.x=s.x;p.y=p.fall=s.y;
        if(!s.hp)respawn(true);
    }
    rng=hash32(s.seed+anim*137+s.seq)|1;volume();memcpy(committed,s.version,sizeof committed);
    explore();if(fresh)saveGame();enter(Play);
    if(s.hints)say(tr("Топор: 3 и E   Рюкзак: Tab","AXE: 3 AND E   BACKPACK: TAB"),4);
}
void hurt(int amount,int dir,bool direct=false){
    if(p.grace>0||!s.hp)return;
    int lost=max(1,amount-(direct?0:defense()/2));
    s.hp=max(0,s.hp-lost);p.grace=worn(554)||worn(862)?1.35f:.73f;p.regen=0;
    if(!worn(156)&&!worn(397)&&!worn(1613)){p.vx=dir*6;p.vy=-5;}
    burst(p.x,p.y-2,scarlet,7,lost);play(sPlayer_Hit_0+roll(2));dirty=true;
    if(!s.hp){
        s.coins-=s.coins/2;
        if(soft(tile(tx(),ty())))change(tx(),ty(),Grave);
        play(sPlayer_Killed);deathTime=10;enter(Dead);saveGame();
    }
}
bool heal(int id){
    if(!s.qty[id]||s.potion>0||s.hp>=s.maxhp)return false;
    int n=min(s.maxhp-s.hp,id==Mushrooms?15:id==Heal?50:100);
    s.hp+=n;s.potion=worn(860)||worn(535)?45:60;consume(id);burst(p.x,p.y-2,mint,4,n);play(sItem_3);return true;
}
void summon(int k){
    if(boss.hp||twin.hp)return;
    twin={};
    boss={};boss.type=k;boss.hp=boss.life=bossLife[k];
    boss.x=p.x+(k==5?-13:12);boss.y=p.y-5;boss.cool=1.5f;
    if(k==6){twin=boss;twin.type=7;twin.hp=twin.life=bossLife[7];twin.x=p.x-12;}
    if(isPillar(k)){boss.x=pillarX[k-13];boss.y=p.y-1;boss.phase=12;}
    if(k==17){boss.x=p.x+6;boss.y=p.y-4;s.lunarTime=0;}
    toast=0;play(sRoar_2);
}
bool extraUse(int id);
bool useItem(int id){
    if(!id||!s.qty[id])return false;
    switch(id){
    case Heal:case Potions:case Mushrooms:return heal(id);
    case ManaPot:if(s.mp==s.maxmp)return false;s.mp=min(int(s.maxmp),s.mp+100);break;
    case Hearts:if(s.maxhp>=400)return false;s.maxhp+=20;s.hp+=20;break;
    case Mana:if(s.maxmp>=200)return false;s.maxmp+=20;s.mp+=20;break;
    case Skin:s.skin=480;break;case Regen:s.regen=480;break;case NightOwl:s.owl=600;break;
    case Recall:case MagicMirror:respawn(false);clearFight();break;
    case Eye:case Crown:case Worm:case Bee:case Doll:case MechEye:{
        if(boss.hp||twin.hp||s.wave)return false;
        int k=id==Crown?0:id==Eye?1:id==Worm?2:id==Bee?3:id==Doll?5:6;
        if((k==1||k==6)&&!night()){say(tr("Только ночью","ONLY AT NIGHT"));return false;}
        if(k==2&&zone()!=Corruption){say(tr("Нужно искажение","FIND THE CORRUPTION"));return false;}
        if(k==3&&zone()!=JungleZone){say(tr("Нужны джунгли","FIND THE JUNGLE"));return false;}
        if(k==5&&zone()!=Underworld){say(tr("Только в аду","IN THE UNDERWORLD"));return false;}
        if(k==6&&!(s.bosses&32))return false;
        summon(k);consume(id);return true;
    }
    default:return id>=ItemCount&&extraUse(id);
    }
    if(id!=MagicMirror)consume(id);play(sItem_4);return true;
}
void extraLoot(int k);
void loot(int k){
    extraLoot(k);
    grant(Coin,15+roll(70));s.kills++;
    switch(k){
    case 0:case 8:grant(Gel,1+roll(3));break;
    case 2:case 11:if(!roll(3))grant(Lens);break;
    case 5:grant(Rot);if(!roll(3))give(60);break;
    case 6:grant(Stinger);grant(Spores);if(!roll(3))grant(Vines);break;
    case 9:grant(Vines);grant(Spores,2);break;
    case 12:if(!roll(4))grant(Doll);break;
    case 4:if(!roll(16))give(118);break;
    default:if(!roll(10))grant(Heal);
    }
    if((s.bosses&32)&&ty()>350&&!roll(3))grant(Soul);
    if(s.hp<s.maxhp&&!roll(10))s.hp=min(s.hp+20,int(s.maxhp));
}
void defeated(int k){
    if((k==6||k==7)&&(boss.hp||twin.hp))return;
    if(k==7)k=6;
    if(k<7)s.bosses|=1<<k;
    s.progress|=1u<<k;grant(Coin,10000+roll(30000));grant(Heal,5);
    if(k==0){grant(GelMount);grant(Gel,50);}
    if(k==1||k==2)grant(DemonOre,45+roll(30));
    if(k==2)grant(Scales,25);
    if(k==3){grant(BeeGun);give(1123);}
    if(k==4){grant(Muramasa);grant(Gun);grant(Ammo,80);}
    if(k==5){grant(Pwn);grant(Laser);give(221);give(489+roll(3));}
    if(k==6||k==8||k==9){give(k==6?549:k==8?548:547,25+roll(10));give(1225,18+roll(14));}
    if(k==10){give(1141);give(1293,3);give(3018);}
    if(k==11){give(1294);give(2218,7);give(1122);give(2766,10);give(3816);give(3828);}
    if(k==12){give(3549);s.progress&=~(15u<<13);s.flags|=1;}
    if(isPillar(k)){
        constexpr int shards[]={3458,3456,3457,3459};give(shards[k-13],38+roll(17));
        if(((s.progress>>13)&15)==15){s.flags&=~1;s.lunarTime=60;}
    }
    if(k==17){give(3460,75+roll(16));give(roll(2)?3065:3063);give(3541);give(3595);}
    if(k==18){give(880,64);give(1329,22);}
    if(k==19)give(5117);
    if(k==20)give(4986);
    if(k==21)give(2622);
    if(k==22)give(4953);
    if(k==23)give(1826);
    if(k==24)give(1929);
    if(k==25)give(2880);
    if(k==26)give(roll(2)?3827:3859);
    if(k>=6)give(499,5+roll(6));
    play(sUnlock);enter(k==17?Ending:Victory,k);saveGame();
}
bool major(const Mob& m){return &m==&boss||&m==&twin;}
void hit(Mob& m,int power){
    if(!m.hp)return;
    bool big=major(m);
    if(big&&isPillar(m.type)&&m.phase>0)return;
    int def=big?(m.type==1&&m.hp<m.life/2?0:4+m.type):min(m.type,6);
    int dealt=max(1,power*(85+roll(31))/100-def);if(!roll(25))dealt*=2;
    m.hp=max(0,m.hp-dealt);m.hit=.12f;
    burst(m.x,m.y-1,gold,3,dealt);play(sNPC_Hit_1);
    if(!big){m.vx=m.x<p.x?-6:6;m.vy=-4;}
    if(!m.hp){play(sNPC_Killed_1);if(big)defeated(m.type);else loot(m.type);}
}
template<class F> void enemies(F f){
    for(auto& m:mobs)if(m.hp)f(m);
    if(boss.hp)f(boss);if(twin.hp)f(twin);
}
void shoot(float x,float y,float dx,float dy,int power,int style,float speed){
    for(auto& b:shots)if(b.timer<=0){
        b.x=x;b.y=y;b.style=style;b.power=power;b.timer=style==3?2.3f:2;
        velocity(b,dx,dy,speed);break;
    }
}
bool protectedTile(int t){return t==Chest||t==Altar||t==Temple||t==Orb||t==Hellstone||t==Brick||t==CorruptGlass||t==Drop;}
void blast(Shot& b){
    burst(b.x,b.y,gold,17);play(sItem_14);
    int r=b.power==250?6:b.power==100?4:3;
    enemies([&](Mob& m){if(sq(m.x-b.x)+sq(m.y-1-b.y)<sq(r+1))hit(m,b.power);});
    if(dist(b.x,b.y+1)<sq(r))hurt(b.power/2,p.x>b.x?1:-1);
    if(b.power<100)return;
    for(int y=int(b.y)-r;y<=int(b.y)+r;y++)for(int x=int(b.x)-r;x<=int(b.x)+r;x++){
        int t=tile(x,y);if(solid(t)&&!protectedTile(t)&&!advancedOre(x,y,t)&&sq(x-b.x)+sq(y-b.y)<r*r){change(x,y,0);grant(drop(t));}
    }
}
void projectiles(float dt){
    for(auto& b:shots)if(b.timer>0){
        b.timer-=dt;
        if(b.style==3||b.style==1)b.vy+=dt*(b.style==3?23:6);
        float x=b.x+b.vx*dt,y=b.y+b.vy*dt;
        if(b.style!=5&&b.style!=6&&blocked(int(x),int(y))){
            if(b.style==3){b.vy*=-.4f;b.vx*=.6f;}
            else b.timer=0;
        }else{b.x=x;b.y=y;}
        if(b.style==3){if(b.timer<=0)blast(b);continue;}
        if(b.style==4||b.style==5){
            if(abs(b.x-p.x)<.8f&&abs(b.y-p.y+1.4f)<1.5f){hurt(b.power,b.vx>0?1:-1);b.timer=0;}
        }else enemies([&](Mob& m){
            if(b.timer>0&&sq(b.x-m.x)+sq(b.y-m.y+1)<(major(m)?9.f:1.55f)){hit(m,b.power);b.timer=0;}
        });
    }
    for(auto& a:dust)if(a.age>0){a.age-=dt;a.x+=dt*a.vx;a.y+=dt*a.vy;a.vy+=dt*14;}
}
#include "campaign.inc"
void attack(int id){
    if(id>=ItemCount){extraAttack(id);return;}
    int power=weapon(id);p.tool=id;p.use=.31f;p.swing=.24f;
    if(power)power=boost(power,definition(sourceID(id)).flags);
    if(ranged(id)||id==Bomb||id==Dynamite||id==Grenade){
        int style=1;float dx=p.cx,dy=p.cy+1.f;
        if(!manualAim){
            float best=300;
            enemies([&](Mob& m){
                if(major(m)&&isPillar(m.type)&&m.phase)return;
                float d=dist(m.x,m.y);if(d<best&&(m.x-p.x)*p.face>=-1){
                    best=d;dx=m.x-p.x;dy=m.y-p.y+.4f;
                }
            });
        }
        if(id==Gun||id==StarCannon){
            int ammo=id==Gun?Ammo:Stars;
            if(!s.qty[ammo]){say(label(ammo));return;}consume(ammo);style=2;
        }else if(id==Laser||id==Wand||id==BeeGun){
            int cost=definition(sourceID(id)).mana;
            if(s.mp<cost&&equipped(ManaFlower))useItem(ManaPot);
            if(s.mp<cost)return;
            s.mp-=cost;p.magic=-1;style=2;p.use=.21f;if(s.magicPower>0)power=power*6/5;
        }else if(!power){consume(id);style=3;power=id==Bomb?100:id==Dynamite?250:60;p.use=.75f;}
        else{
            int ammo=s.qty[FireArrows]?FireArrows:Arrows;
            if(!s.qty[ammo]){say(label(ammo));return;}
            consume(ammo);power+=ammo==FireArrows?7:5;if(s.archery>0)power=power*6/5;
        }
        play(style==1?sItem_5:style==2?sItem_11:sItem_1);
        shoot(p.x,p.y-1.4f,dx,dy,power,style,style==3?13:32);return;
    }
    play(sItem_1);if(id==CopperSword||id==Muramasa)p.use=.2f;
    enemies([&](Mob& m){
        if((m.x-p.x)*p.face>=-1.6f&&dist(m.x,m.y)<sq((id==CopperSword?2.7f:4.f)+(major(m)?2:0)))hit(m,power);
    });
    if(id==StarFury)shoot(p.x+p.cx,p.y-12,0,1,25,6,25);
    if(id==Edge||id==SunBlade)shoot(p.x,p.y-1,p.face,0,power/2,2,20);
}
int mineX,mineY,mineCount;
void mine(int x,int y,int id){
    int t=tile(x,y),power=pickPower(id);
    if(!t||liquid(t))return;
    if(t==Altar){
        if(id==Pwn&&hasBoss(5)){change(x,y,Air);s.altarCount++;play(sShatter);say(tr("Мир обогащен рудой","NEW ORE IN THE CAVERNS"));}
        return;
    }
    if(t==HellForge){
        if(power>=65&&give(221)){change(x,y,Air);play(sTink_1);}return;
    }
    if(t==Temple&&power<210&&!owned(1141))return;
    if(t==Drop||t==CorruptGlass){
        auto f=objectAt(x,y);
        if(f&&give(f->item)){f->item=0;change(x,y,Air);play(sGrab);}
        return;
    }
    int ore=advancedOre(x,y,t);
    if(ore){
        int needed=ore==364?100:ore==365?110:ore==366?150:200;
        if(power<needed){say(tr("Нужна более мощная кирка","STRONGER PICKAXE REQUIRED"));return;}
        if(give(ore)){change(x,y,Air);say(label(slotOf(ore)),.8f);play(sTink_1);}
        return;
    }
    if(t==Chest){
        int k=findBox(x,y);if(k<0)return;
        for(auto n:s.boxes[k].qty)if(n)return;
        s.boxes[k]={};
    }
    bool tree=t==Trunk||t==Leaves;
    if(tree&&id!=CopperAxe&&id!=IronAxe&&!(id>=ItemCount&&definition(sourceID(id)).axe)){say(label(CopperAxe));return;}
    if((t==Evil||t==Obsidian||t==Hellstone||t==Brick)&&power<65){
        say(label(NightPick));return;
    }
    if(t==Orb&&id!=WoodHammer&&id!=Pwn)return;
    if(x!=mineX||y!=mineY){mineX=x;mineY=y;mineCount=0;}
    int toughness=tree?150:t>=Copper&&t<=Gold?105:t==Rock||t==Timber?70:t==Hellstone?165:35;
    mineCount+=tree?(id==IronAxe?55:35):max(35,power);
    play(tree?sDig_1:solid(t)?sTink_0:sGrass);burst(x+.5f,y+.5f,tree?gold:dim,4);
    if(mineCount<toughness)return;
    mineCount=0;
    if(tree){
        int n=0;
        while(y+1<MH&&n++<35&&tile(x,y+1)==Trunk)y++;
        n=0;
        while(n<45&&(tile(x,y)==Trunk||tile(x,y)==Leaves)){change(x,y--,0);n++;}
        grant(Wood,n+roll(3));grant(Acorn,1+roll(2));say(label(Wood),.7f);return;
    }
    if(t==Pot){grant(Coin,40+roll(100));grant(roll(2)?Torches:Ropes,4+roll(8));if(!roll(4))grant(Heal);play(sShatter);}
    if(t==Plant||t==Flower){
        if(!roll(3))give(313+roll(6));
        if(!roll(4))give(2002,2);
        if(!roll(6))give(1725,3);
        if(hasBoss(10)&&night()&&!roll(8))give(4961);
    }
    if(t==Jungle&&bulb(x,y)&&!boss.hp&&!twin.hp&&!s.wave){change(x,y,Mud);summon(10);return;}
    if(t==Jungle&&mechanical()&&!roll(12))give(1291);
    if(t==Temple&&hasBoss(10)&&!roll(12))give(1293);
    if(t==Purple||t==Evil){if(!roll(4))give(2886,3);if(!roll(8))give(1330);if(!roll(5))give(60);}
    if(t==Jungle&&jungleDepth()){
        if(!roll(8))give(1124,2);
        if(!roll(8))give(1125,2);
        if(!roll(80))give(223);
    }
    if(t==Mushroom||(t==Mud&&!roll(30)))give(183);
    if(t==Crystal&&hasBoss(5)&&!roll(4))give(4988);
    if(t==Mud&&hasBoss(5)&&!roll(28))give(2673);
    if(t==Orb){grant(Gun);grant(Ammo,50);if(++s.orbCount%3==0&&!boss.hp)summon(2);}
    int item=drop(t);if(item){grant(item);say(label(item),.6f);}
    change(x,y,0);
}
// Pick the closest obstruction in the whole player footprint, so holding
// the pick drills a traversable shaft rather than a one-tile slit.
void targetPick(){
    if(manualAim)return;
    int v=placeTile(held());
    if(p.cx&&(v==Bench||v==Furnace||v==Anvil||v==Table||v==Chair||v==Bed||v==Door||v==Chest||v==Camp||v==Sapling||
       (held()>=ItemCount&&definition(sourceID(held())).tile>=0))){
        for(int j=-2;j<3;j++)if(soft(tile(tx()+p.cx,ty()+j))&&solid(tile(tx()+p.cx,ty()+j+1))){
            p.cy=j;break;
        }
    }
    if(!pickPower(held()))return;
    if(!p.cx){
        int dy=p.cy>0?1:-1;
        for(int j=0;j<3;j++)for(int x=int(p.x-.52f);x<=int(p.x+.52f);x++){
            int y=ty()+p.cy+j*dy;
            if(solid(tile(x,y))){p.cx=x-tx();p.cy+=j*dy;return;}
        }
    }else{
        for(int i=1;i<=5;i++)for(int j:{-1,-2,0}){
            int x=tx()+p.face*i,y=ty()+j;
            if(solid(tile(x,y))){p.cx=p.face*i;p.cy=j;return;}
        }
    }
}
void activate(int id){
    if(!id||p.use>0)return;
    int x=tx()+p.cx,y=ty()+p.cy,t=tile(x,y);
    p.tool=id;p.use=.2f;p.swing=.18f;
    if(useItem(id))return;
    if(id>=ItemCount){
        auto& a=definition(sourceID(id));
        if(a.pick||a.axe||a.hammer){mine(x,y,id);return;}
        if(a.attack){extraAttack(id);return;}
        if(x<1||x>=MW-1||y<2||y>=MH-1)return;
        if(a.wall){if((raw(x,y)&192)!=128){change(x,y,-128);consume(id);}return;}
        if(a.tile>=0&&soft(t)){
            bool block=a.tile==1||a.tile==0||a.tile==30||a.tile==38||a.tile==39||a.tile==53||a.tile==147||a.tile==161||a.tile==225||a.tile==226;
            if(block&&abs(x+.5f-p.x)<1.1f&&y<p.y&&y+1>p.y-2.7f)return;
            if(putObject(x,y,a.id,block)){consume(id);play(sDig_0);}
        }
        return;
    }
    if(id==WoodHammer&&t!=Orb&&raw(x,y)&192){change(x,y,-256);grant(Wall);play(sDig_0);return;}
    if(id==Wall){if((raw(x,y)&192)!=128){change(x,y,-128);consume(id);play(sDig_0);}return;}
    if(id==GrassSeed&&t==Dirt){change(x,y,Grass);consume(id);return;}
    if(id==CopperAxe||id==IronAxe){
        if(!manualAim&&t!=Trunk&&t!=Leaves){
            for(int j=0;j<=4;j++)if(tile(tx()+j*p.face,ty())==Trunk){x=tx()+j*p.face;y=ty();t=Trunk;break;}
        }
        if(t!=Trunk&&t!=Leaves){attack(id);return;}
    }
    if(id==Pwn&&t!=Altar&&t!=Orb){attack(id);return;}
    if(pickPower(id)||id==CopperAxe||id==IronAxe||id==WoodHammer){
        mine(x,y,id);return;
    }
    if(weapon(id)||id==Bomb||id==Grenade||id==Dynamite){attack(id);return;}
    int v=placeTile(id);if(!v||!soft(t)||x<1||x>=MW-1||y<3||y>=MH-1)return;
    if((solid(v)||v==Door)&&abs(x+.5f-p.x)<1.1f&&y-(v==Door?2:0)<p.y&&y+1>p.y-2.7f)return;
    if(!raw(x,y)&&!tile(x+1,y)&&!tile(x-1,y)&&!tile(x,y+1)&&!tile(x,y-1))return;
    if(v==Door&&(!soft(tile(x,y-1))||!soft(tile(x,y-2))))return;
    if(v==Chest&&!newBox(x,y))return;
    change(x,y,v);consume(id);play(sDig_0);
}
constexpr int TownCount=14;
int townX(int k){return k>=4?s.homes[k-4][0]:k==0?2105:k==3?815:s.houseX[k-1];}
int townY(int k){return k>=4?s.homes[k-4][1]:k==0?(s.seed?224:225):k==3?(s.seed?height(815):189):s.houseY[k-1];}
bool present(int k){return k>=4?townX(k)>0:!k||(k==3?!(s.bosses&16):k<=s.town);}
const char* residentName(int k){
    const char* names[]={tr("Гид","GUIDE"),tr("Торговец","MERCHANT"),tr("Медсестра","NURSE"),tr("Старик","OLD MAN"),
        tr("Оружейник","ARMS DEALER"),tr("Подрывник","DEMOLITIONIST"),tr("Дриада","DRYAD"),tr("Механик","MECHANIC"),
        tr("Гоблин","GOBLIN TINKERER"),tr("Волшебник","WIZARD"),tr("Стимпанкер","STEAMPUNKER"),tr("Пират","PIRATE"),
        tr("Знахарь","WITCH DOCTOR"),tr("Трюфель","TRUFFLE")};
    return names[k];
}
bool canMoveIn(int k){
    switch(k){
    case 4:return s.qty[Gun]||s.qty[Ammo];
    case 5:return s.qty[Bomb]||s.qty[Dynamite]||s.qty[Grenade];
    case 6:return hasBoss(1)||hasBoss(2)||hasBoss(4);
    case 7:return hasBoss(4);
    case 8:return s.progress&(1u<<27);
    case 9:return hasBoss(5);
    case 10:return hasBoss(6)||hasBoss(8)||hasBoss(9);
    case 11:return s.progress&(1u<<28);
    case 12:return hasBoss(3);
    case 13:return hasBoss(5)&&owned(183);
    default:return false;
    }
}
void housing(int x,int y){
    int walls=0;bool light=false,table=false,door=false;
    for(int j=y-5;j<=y;j++)for(int i=x-6;i<=x+6;i++){
        int t=raw(i,j);if((t&192)==128)walls++;t&=63;
        light|=t==Torch||t==Camp;table|=t==Table||t==Bench;door|=t==Door||t==OpenDoor;
    }
    if(!light||!table||!door||walls<24){say(tr("Стены, свет, стол и дверь","WALLS, LIGHT, TABLE AND DOOR"));return;}
    for(int k=1;k<TownCount;k++)if(k!=3&&present(k)&&abs(x-townX(k))<8&&abs(y-townY(k))<6){
        npc=k;enter(Shop);return;
    }
    if(s.town==2){
        for(int k=4;k<TownCount;k++)if(!present(k)&&canMoveIn(k)){
            s.homes[k-4][0]=x;s.homes[k-4][1]=y+1;play(sUnlock);say(residentName(k));return;
        }
        say(tr("Пока нет новых жителей","NO NEW RESIDENTS YET"));return;
    }
    s.houseX[s.town]=x;s.houseY[s.town]=y+1;s.town++;play(sUnlock);
    say(s.town==1?tr("Пришел торговец","MERCHANT ARRIVED"):tr("Пришла медсестра","NURSE ARRIVED"));
}
void interact(){
    if(campaignInteraction())return;
    for(int r=0;r<=4;r++)for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++){
        if(abs(i)+abs(j)!=r)continue;
        int x=tx()+p.cx+i,y=ty()+p.cy+j;if(dist(x,y)>49)continue;
        switch(tile(x,y)){
        case HellForge:case Drop:workshop(0);return;
        case Chest:openChest(x,y);return;
        case Door:change(x,y,OpenDoor);play(sDoor_Opened);return;
        case OpenDoor:if(abs(x+.5f-p.x)>1.1f){change(x,y,Door);play(sDoor_Closed);}return;
        case Bench:case Furnace:case Anvil:case Altar:enter(Craft);listRecipes();return;
        case Bed:s.spawnX=x;s.spawnY=y+1;say(tr("Точка возрождения","SPAWN POINT SET"));return;
        case Chair:housing(x,y);return;
        case Pot:case Life:case Star:case Shroom:mine(x,y,CopperPick);return;
        }
    }
    for(int k=0;k<TownCount;k++)if(present(k)&&dist(townX(k),townY(k))<30){
        npc=k;
        if(!k)enter(Journal);
        else if(k==3){
            if(night()&&!boss.hp)summon(4);else say(tr("Вернись ночью","RETURN AT NIGHT"));
        }else enter(Shop);
        return;
    }
    if(zone()==Dungeon&&ty()<265&&night()&&!(s.bosses&16)&&!boss.hp){summon(4);return;}
    say(tr("Нет объекта рядом","NOTHING NEARBY"));
}
#include "physics.inc"
