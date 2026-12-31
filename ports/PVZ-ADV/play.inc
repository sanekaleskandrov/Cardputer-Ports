int colAt(float x){return clamp(int((x-26)/21),0,8);}
bool flying(const Zombie& z){return z.type==BALLOON&&!z.phase;}
bool hidden(const Zombie& z){return (z.type==DIGGER&&!z.phase)||(z.type==SNORKEL&&!z.action&&!z.phase);}
bool metal(int id){return id==ZAMBONI||id==CATAPULT;}
bool umbrella(int r,int c){
    for(int y=max(0,r-1);y<=min(b.rows-1,r+1);y++)
        for(int x=max(0,c-1);x<=min(8,c+1);x++)if(b.cells[y][x].type==LEAF)return true;
    return false;
}
void harm(Zombie& z,int power,bool pierce=false){
    if(z.hp<=0)return;
    if(power>=1800&&z.type==BOSS)power=600;
    if(!pierce&&z.guard){
        int take=min(z.guard,power);z.guard-=take;power-=take;
        if(!z.guard){
            int debris=z.type==CONE?p_zombietrafficcone:z.type==BUCKET?p_zombiepail:
                z.type==PAPER?p_zombienewspaper:z.type==FOOT?p_zombiehelmet:z.type==LADDER?p_zombieladder:p_zombiedoor;
            burst(z.row,int(z.x),debris,24);
            z.metal=false;if(z.type==PAPER){z.angry=true;z.stun=12;sound(s_newspaper_rip);}
        }
    }
    z.hit=3;z.hp-=power;
    if(z.hp>0)return;
    int x=int(z.x),r=z.row;
    if(z.type==BOSS)burst(r,x,a_zombie_boss,107,2);
    else if(z.type==ZAMBONI||z.type==CATAPULT)burst(r,x,z.type==ZAMBONI?p_zamboniexplosion:p_catapultexplosion,30);
    else if(b.mowers[r]>1&&abs(b.mowers[r]-x)<13){
        burst(r,x,a_lawnmoweredzombie,15);burst(r,x,p_moweredzombiehead,22);
    }else if(power>=1800){
        int charred=z.type==GIANT?a_zombie_charred_gargantuar:z.type==IMP?a_zombie_charred_imp:
            z.type==DIGGER?a_zombie_charred_digger:a_zombie_charred;
        burst(r,x,charred,28,31);
    }else{
        int kind=z.type;
        if(!z.guard&&(kind==CONE||kind==BUCKET||kind==DOOR))kind=0;
        burst(r,x,49+kind,38,wet(r)&&kind==DUCK?3:2);
        if(kind==FLAG)burst(r,x,p_zombieflag,23);
        if(kind==0||kind==FLAG||kind==DUCK||kind==PAPER||kind==POGO||kind==BALLOON){
            int debris=wet(r)?p_zombieheadpool:kind==PAPER?p_zombienewspaperhead:
                kind==POGO?p_zombiepogohead:kind==BALLOON?p_zombieballoonhead:p_zombiehead;
            burst(r,x,debris,34);
        }
    }
    user.kills++;
    if(user.kills==100)award(6);
    if(z.type==BOSS){sound(s_bossexplosion);return;}
    if(b.rule==Whack){b.score++;drop(z.row,colAt(z.x),25);}
    if(rnd(7)==0||z.type==YETI)drop(z.row,colAt(z.x),z.type==YETI?-1000:rnd(4)?-10:-50);
    if(power<500)sound(s_zombie_falling_1,1);
}
void blast(int r,int c,int rows,float radius,int damage){
    for(auto& z:b.zombies)if(z.hp>0&&!z.ally&&abs(z.row-r)<=rows&&abs(z.x-X(c))<radius)harm(z,damage);
    int p=b.cells[r][c].type;
    burst(r,X(c),p==DOOM?p_doom:p==MINE?p_potatomine:damage>=1800?p_powie:p_pow,25);b.flash=4;
}
void smash(Cell& t,bool all=false){
    if(all){t.armor=0;t.base=-1;t.ladder=false;removePlant(t);}
    else if(t.armor)t.armor=0;
    else if(t.type>=0)removePlant(t);
    else t.base=-1;
}
void eat(Zombie& z,Cell& t,int c,int damage){
    if(t.armor>0){t.armor=max(0,t.armor-damage);return;}
    int p=t.type;
    if(p<0){t.base=-1;return;}
    t.hp-=damage;
    if((p==NUT||p==TALL)&&z.age%24==0)fxAt(z.row,c,t.hp<HP(p)/2?p_wallnuteatlarge:p_wallnuteatsmall);
    if(p==GARLIC&&t.hp>0){
        int r=z.row+(rnd(2)?1:-1);
        if(!lane(r)||wet(r)!=wet(z.row))r=2*z.row-r;
        if(lane(r)&&wet(r)==wet(z.row)){z.row=r;z.stun=12;sound(s_yuck);}
    }
    if(t.hp>0)return;
    if(p==HYPNO&&!t.asleep){z.ally=true;fxAt(z.row,c,p_mindcontrol);sound(s_mindcontrolled);}
    if(p==FLOWER&&b.rule==Brains)for(int i=0;i<4;i++)drop(z.row,c,25);
    if(p==COB&&c<8)b.cells[z.row][c+1].type=-1;
    removePlant(t);sound(s_gulp);
}
int cardId(int slot){int id=b.cards[slot];return id==COPY?b.copy:id;}
int price(int slot){
    if(b.rule==Brains)return zombieCost[slot];
    if(b.belt||b.rule==Vases||b.rule==Slot)return 0;
    int id=cardId(slot);return id<0?0:cost[id];
}
bool canPlace(int r,int c,int p){
    if(!lane(r)||p<0||p>=49)return false;
    auto& t=b.cells[r][c];
    if(t.grave)return p==GRAVE;
    if(p==GRAVE||t.ice||t.crater||t.vase||t.type==-2)return false;
    if(p==COFFEE)return t.asleep;
    if(p==LILY)return wet(r)&&t.base<0&&t.type<0;
    if(p==POT)return !wet(r)&&t.base<0&&t.type<0;
    if(p==CAT)return wet(r)&&t.base==LILY&&t.type<0;
    if(p==KELP||p==SEA)return wet(r)&&t.base<0&&t.type<0;
    if(wet(r)&&t.base<0&&t.type!=CAT)return false;
    if(roof()&&t.base<0)return false;
    if((p==MINE||p==SPIKE||p==ROCK)&&(wet(r)||roof()))return false;
    if(p==PUMPKIN)return !t.armor;
    if(p==COB)return c<8&&t.type==CORN&&b.cells[r][c+1].type==CORN;
    if(p>=40&&p<=46)return t.type==bases[p-40];
    return t.type==-1;
}
void place(int r,int c,int p){
    auto& t=b.cells[r][c];
    if(p==PUMPKIN)t.armor=4000;
    else if(p==POT||p==LILY)t.base=p;
    else if(p==COFFEE){t.asleep=false;burst(r,X(c),a_coffeebean,18,3);sound(s_coffee);}
    else if(p==GRAVE){t.grave=false;drop(r,c,-50);burst(r,X(c),a_gravebuster,28);fxAt(r,c,p_gravebuster);sound(s_gravebusterchomp);}
    else{
        if(p==CAT)t.base=-1;
        if(p==COB)b.cells[r][c+1].type=-2;
        put(t,p);
    }
    fxAt(r,c,wet(r)?p_plantingpool:p_planting);
}
void removeCard(int pos){
    for(int j=pos;j<b.slots-1;j++)b.cards[j]=b.cards[j+1];
    b.cards[b.slots-1]=-1;
    while(b.slot>0&&b.cards[b.slot]<0)b.slot--;
}
bool addCard(int p){
    for(int i=0;i<b.slots;i++)if(b.cards[i]<0){b.cards[i]=p;return true;}
    return false;
}
void shoot(float x,float r,int kind,int damage,float vx,float vy=0,int target=-1){
    for(auto& s:b.shots)if(!s.life){
        s={x,r,vx,vy,kind,damage,105,target};return;
    }
}
bool useCard(int r,int c){
    int slot=b.slot,p=cardId(slot);
    if(b.cannon>=0){
        auto& cannon=b.cells[b.cannon/9][b.cannon%9];
        if(cannon.type==COB){cannon.wait=700;cannon.anim=30;sound(s_coblaunch);blast(r,c,1,39,1800);}
        b.cannon=-1;return true;
    }
    auto& t=b.cells[r][c];
    if(t.type==COB&&t.wait==0){b.cannon=r*9+c;msg("Выбери цель",60);return true;}
    if(p<0||b.cool[slot]||b.sun<price(slot))return false;
    if(b.rule==Brains){
        if(c<5&&p!=BUNGEE)return false;
        auto z=spawn(p,r,X(c));if(!z)return false;
        if(p==BUNGEE)z->x=X(c);
    }else if(bowling()){
        if(c>2)return false;
        shoot(X(c),r,20+p,p==NUT?500:1800,3.8f);sound(s_bowling);
    }else{
        if(!canPlace(r,c,p))return false;
        place(r,c,p);sound(wet(r)?s_plant_water:s_plant);
        if(b.cards[slot]==COPY){burst(r,X(c),a_imitater,20,1);fxAt(r,c,p_imitatermorph);}
        if(b.rule==Column)for(int j=0;j<b.rows;j++)if(j!=r&&canPlace(j,c,p))place(j,c,p);
    }
    b.sun-=price(slot);
    if(b.belt||b.rule==Vases||b.rule==Slot)removeCard(slot);
    else if(!b.planning&&b.rule!=Brains)b.cool[slot]=recharge[p];
    return true;
}
Zombie* target(int r,float x,bool back=false,bool air=false,bool all=false,bool under=false){
    Zombie* best=nullptr;float closest=999;
    for(auto& z:b.zombies){
        if(z.hp<=0||z.ally||(!air&&flying(z))||(!under&&hidden(z)))continue;
        if(z.type!=BOSS&&!all&&(z.row!=r||(back?z.x>x:z.x<x-8)))continue;
        float d=abs(z.x-x)+abs(z.row-r)*21;
        if(d<closest){best=&z;closest=d;}
    }
    return best;
}
void plantAction(Cell& t,int r,int c){
    if(t.anim)t.anim--;
    if(t.ice)t.ice--;if(t.crater)t.crater--;
    int p=t.type;
    if(p<0||t.asleep)return;
    t.age++;
    if(t.wait>0){t.wait--;return;}
    int x=X(c);
    if(p==MINE&&t.age==281){sound(s_plantgrow);fxAt(r,c,p_potatominerise);}
    switch(p){
    case FLOWER:case SUNSH:case TWIN:case MARIGOLD:
        if(b.rule!=Brains&&!match()&&b.rule!=Last){
            drop(r,c,p==MARIGOLD?-50:p==SUNSH&&t.age<1800?15:25);
            if(p==TWIN)drop(r,c,25);
        }
        t.wait=cadence[p]-rnd(30);t.anim=12;return;
    case CHERRY:case PEPPER:case DOOM:case ICE:case BLOW:
        if(p==ICE){
            for(auto& z:b.zombies)if(z.hp>0&&!z.ally){z.stun=82;z.cold=320;harm(z,20);}
            for(auto& s:b.shots)if(s.life&&s.kind==10){burst(int(s.y),int(s.x),p_fireballdeath,20);s.life=0;}
            b.freeze=22;sound(s_frozen);
        }else if(p==BLOW){
            for(auto& z:b.zombies)if(z.hp>0&&flying(z))harm(z,9999);
            b.wind=480;sound(s_blover);
        }else if(p==PEPPER){
            blast(r,c,0,300,1800);
            for(auto& a:b.cells[r])a.ice=0;
            for(auto& s:b.shots)if(s.life&&s.kind==11&&int(s.y)==r){burst(r,int(s.x),p_iceballdeath,20);s.life=0;}
            for(int j=0;j<9;j++)burst(r,X(j),a_fire,17);
            sound(s_jalapeno);
        }else{
            blast(r,c,p==DOOM?3:1,p==DOOM?83:34,1800);
            if(p==DOOM){t.crater=2200;t.base=-1;}sound(p==DOOM?s_doomshroom:s_cherrybomb);
        }
        removePlant(t);return;
    case MAGNET:case GOLD:
        if(p==GOLD){collect(true);t.wait=32;t.anim=15;return;}
        for(auto& z:b.zombies)if(z.hp>0&&z.metal&&abs(z.row-r)<=2&&abs(z.x-x)<61){
            if(z.type==POGO)burst(z.row,int(z.x),p_zombiepogo,17);
            z.metal=false;z.guard=0;z.phase=1;z.action=0;z.stun=14;t.wait=280;t.anim=15;
            sound(s_magnetshroom);return;
        }
        t.wait=5;return;
    case SPIKE:case ROCK:case GLOOM:case FUME:{
        bool hit=false;
        for(auto& z:b.zombies)if(z.hp>0&&!z.ally&&!flying(z)&&!hidden(z)){
            bool near=p==GLOOM?abs(z.row-r)<=1&&abs(z.x-x)<34:z.row==r&&(p==FUME?z.x>x-8&&z.x<x+88:abs(z.x-x)<14);
            if(!near)continue;
            hit=true;
            if(metal(z.type)&&(p==SPIKE||p==ROCK)){harm(z,2000);t.hp-=300;}
            else harm(z,p==GLOOM?80:p==ROCK?40:20,true);
        }
        if(t.hp<=0)removePlant(t);
        else if(hit){
            t.wait=p==GLOOM?40:p==FUME?30:18;t.anim=16;sound(s_fume,1);
            if(p==GLOOM||p==FUME)burst(r,x+(p==FUME?25:0),p==FUME?p_fumecloud:p_gloomcloud,16);
        }
        else t.wait=3;
        return;
    }
    case MINE:case CHOMP:case SQUASH:case KELP:{
        auto z=target(r,x,false,false,false,p==MINE||p==KELP);
        if(!z||z->x-x>(p==MINE?11:25))return;
        if(p==CHOMP){harm(*z,z->type==GIANT||z->type==BOSS?80:1800);t.wait=740;t.anim=15;sound(s_bigchomp);}
        else{
            if(p==KELP){harm(*z,4000);burst(r,x,a_tanglekelp,16,1);fxAt(r,c,p_poolsplash);}
            else if(p==SQUASH){
                burst(r,int(z->x),a_squash,14,4);burst(r,int(z->x),p_dust_squash,17);
                for(auto& victim:b.zombies)if(victim.hp>0&&!victim.ally&&victim.row==r&&abs(victim.x-z->x)<17)harm(victim,1800);
            }else blast(r,c,0,17,1800);
            removePlant(t);sound(p==MINE?s_potato_mine:p==KELP?s_zombiesplash:s_squash_hmm);
        }
        return;
    }
    case COB:case NUT:case TALL:case GARLIC:case LAMP:case TORCH:case LEAF:return;
    default:break;
    }
    if(!cadence[p])return;
    bool any=p==CAT||p==STAR;
    auto z=target(r,x,false,p==CAT||p==CACTUS,any);
    bool back=p==SPLIT&&target(r,x,true);
    if(p==THREE&&!z){
        if(r)z=target(r-1,x);
        if(!z&&r+1<b.rows)z=target(r+1,x);
    }
    if(p==SHY)for(auto& a:b.zombies)if(a.hp>0&&abs(a.row-r)<=1&&abs(a.x-x)<29)return;
    if(!z&&!back)return;
    if((p==PUFF||p==SEA)&&z->x-x>68)return;
    if(p==CAT)shoot(x,r,9,20,3,0,int(z-b.zombies));
    else if(p==STAR){
        for(int d:{-1,1}){shoot(x,r,7,20,0,d*.17f);shoot(x,r,7,20,3,d*.095f);}
        shoot(x,r,7,20,-3);
    }else if(p==CABBAGE||p==CORN||p==MELON||p==WINTER){
        int kind=p==CABBAGE?3:p==CORN?(rnd(4)?4:5):p==WINTER?12:6;
        shoot(x,r,kind,p==CORN?(kind==5?40:20):p==CABBAGE?40:80,3,0,int(z-b.zombies));
    }else{
        if(back)for(int j=0;j<2;j++)shoot(x+j*7,r,0,20,-4);
        if(z){
            int kind=p==SNOW?1:p==PUFF||p==SEA||p==SHY?8:p==CACTUS?9:0;
            int count=p==GATLING?4:p==DOUBLE?2:1;
            for(int j=0;j<count;j++)shoot(x-j*6,r,kind,20,4);
            if(p==THREE)for(int a:{r-1,r+1})if(a>=0&&a<b.rows)shoot(x,a,0,20,4);
        }
    }
    t.wait=cadence[p]-1;t.anim=20;
    if(p==PUFF||p==SEA)burst(r,x+6,p_puffshroommuzzle,7);
    sound(p==CORN?s_kernelpult:p==PUFF||p==SEA?s_puff:s_throw,1);
}
void moveShot(Shot& s){
    int id=s.kind;
    s.life--;
    if(s.target>=0){
        auto& aim=b.zombies[s.target];
        if(aim.hp<=0){s.life=0;return;}
        float dx=aim.x-s.x,dy=(aim.row-s.y)*20;
        float norm=max(1.f,sqrtf(dx*dx+dy*dy));
        s.vx=dx*3.6f/norm;s.vy=dy*.18f/norm;
    }
    s.x+=s.vx;s.y+=s.vy;
    if(s.x<4||s.x>252||s.y<-.5f||s.y>b.rows-.5f){s.life=0;return;}
    int r=int(s.y+.5f),c=colAt(s.x);
    auto& t=b.cells[r][c];
    if(id==10||id==11){
        if(abs(s.x-X(c))<5)smash(t,true);
        return;
    }
    if(t.type==TORCH&&(id==0||id==1)&&s.target==-1){
        s.kind=id==1?0:2;s.damage=id==1?20:40;s.target=-2-c;
        if(s.kind==2)sound(s_firepea,1);
    }else if(id<20&&s.target<-1&&s.target!=-2-c)s.target=-1;
    if(b.rule==Portal&&s.vx>0&&abs(s.x-X(3))<2&&r<2){s.x=X(5);s.y+=3;return;}
    if(roof()&&id<=2&&s.vx>0&&s.x>X(4)&&s.x<X(4)+5&&s.life<92){s.life=0;return;}
    for(auto& z:b.zombies){
        if(z.hp<=0||z.ally||(z.row!=r&&z.type!=BOSS)||abs(z.x-s.x)>(z.type==BOSS?11:6))continue;
        if(s.target>=0 && &z!=&b.zombies[s.target])continue;
        if((flying(z)&&id!=9)||hidden(z))continue;
        if(flying(z)){z.phase=1;z.stun=10;sound(s_balloon_pop);}
        if(id==20+CHERRY){blast(r,c,1,36,1800);s.life=0;sound(s_cherrybomb);return;}
        if(id>=20){
            if(s.target==-100-int(&z-b.zombies))continue;
            s.target=-100-int(&z-b.zombies);
            if(id!=20+TALL)s.vy=(r==0?1:r==b.rows-1?-1:rnd(2)?1:-1)*.12f;
            harm(z,s.damage);sound(s_bowlingimpact);continue;
        }
        if(id==1||id==12)z.cold=210;
        if(id==5){z.stun=80;sound(s_butter);}
        constexpr int impact[]={p_peasplat,p_snowpeasplat,p_fireballdeath,p_cabbagesplat,p_popcornsplash,p_buttersplat,
            p_melonimpact,p_starsplat,p_puffsplat,p_peasplat,0,0,p_wintermelonimpact};
        if(unsigned(id)<size(impact))burst(r,int(s.x),impact[id],id==6||id==12?15:6);
        harm(z,s.damage,id==3||id==5||id==4||id==6||id==12);
        if(id==6||id==12||id==2)for(auto& q:b.zombies)
            if(&q!=&z&&q.hp>0&&!q.ally&&abs(q.row-r)<=(id==2?0:1)&&abs(q.x-z.x)<26){
                harm(q,s.damage/3);if(id==12)q.cold=210;
            }
        s.life=0;sound(z.guard?s_shieldhit:s_splat,1);return;
    }
}
void zombieStep(Zombie& z){
    int id=z.type,r=z.row,c=colAt(z.x);
    z.age++;if(z.hit)z.hit--;if(z.cold)z.cold--;if(z.stun){z.stun--;return;}
    if(z.cold&&z.age%2)return;
    auto& t=b.cells[r][c];
    if(id==BOSS){
        if(z.age%200==0){
            z.row=rnd(5);
            shoot(196,z.row,10+rnd(2),0,-1.35f);sound(s_bossboulderattack);
        }
        if(z.age%330==0)spawn(BUNGEE,rnd(5),0);
        return;
    }
    if(id==BUNGEE){
        if(--z.action<=0){
            if(!umbrella(r,c))smash(t);
            else fxAt(r,c,p_umbrellareflect);
            z.hp=0;
        }
        return;
    }
    if(id==JACK&&z.metal&&--z.action<=0){
        for(int a=max(0,r-1);a<=min(b.rows-1,r+1);a++)for(int j=max(0,c-1);j<=min(8,c+1);j++)smash(b.cells[a][j],true);
        z.hp=0;burst(r,int(z.x),p_jackexplode,28);sound(s_jack_surprise);return;
    }
    if(id==DANCE&&z.age%160==40)for(int k:{-1,1})if(spawn(BACKUP,r+k,z.x))burst(r+k,int(z.x),p_dancerrise,18);
    if(id==GIANT&&z.hp<1500&&!z.phase){z.phase=1;z.gun=22;spawn(IMP,r,max(46.f,z.x-95));sound(s_imp);}
    if(id==GIANT&&z.gun)z.gun--;
    if(id==YETI&&z.age>240)z.phase=1;
    if(z.ally){
        for(auto& q:b.zombies)if(!q.ally&&q.hp>0&&q.row==r&&abs(q.x-z.x)<10){harm(q,7);harm(z,4);return;}
        z.x+=.45f;if(z.x>245)z.hp=0;return;
    }
    if(id==DIGGER&&!z.phase){
        z.x-=1.1f;if(z.x<28){z.phase=1;z.stun=22;burst(r,28,a_digger_rising_dirt,23);sound(s_dirt_rise);}
        return;
    }
    if(id==ZAMBONI)t.ice=530;
    if(id==CATAPULT&&z.x<185&&z.gun<12){
        int k=0;while(k<9&&b.cells[r][k].type<0)k++;
        if(k<9){
            if(z.age%50==0){if(!umbrella(r,k))eat(z,b.cells[r][k],k,110);z.gun++;sound(s_basketball,1);}
            return;
        }
    }
    if((b.rule==War||b.rule==War2)&&z.age%55==0){
        for(int k=c;k>=0;k--)if(b.cells[r][k].type>=0){eat(z,b.cells[r][k],k,35);break;}
    }
    bool reverse=(id==DIGGER||id==YETI)&&z.phase;
    bool targetable=t.type>=0||t.armor||t.base>=0;
    if(targetable&&!flying(z)&&!t.ladder&&t.type!=SPIKE&&t.type!=ROCK&&abs(z.x-X(c))<10){
        if((id==POLE||id==DOLPHIN||id==POGO)&&!z.phase&&t.type!=TALL){
            z.x-=23;if(id!=POGO)z.phase=1;z.stun=10;sound(id==POGO?s_pogo_zombie:s_polevault);return;
        }
        if(id==LADDER&&z.metal&&(t.armor||t.type==NUT||t.type==TALL)){
            z.guard=0;z.metal=false;t.ladder=true;z.stun=12;sound(s_ladder_zombie);return;
        }
        if(metal(id)){smash(t,true);sound(s_squash_hmm,1);}
        else if(id==GIANT){
            if(++z.action>=34){smash(t,true);z.action=0;sound(s_gargantuar_thump);}return;
        }else{
            z.action=1;
            if(z.age%8==0){eat(z,t,c,40);sound(s_chomp,1);}
            return;
        }
    }else if(id!=JACK)z.action=0;
    float speed=z.angry&&id==PAPER?.84f:id==FOOT||id==SLED||id==DOLPHIN&&!z.phase?.68f:
        id==POLE&&!z.phase||id==POGO||id==JACK||reverse?.51f:id==ZAMBONI?.49f:id==GIANT?.21f:.263f;
    if(b.rule==Rush)speed*=1.85f;
    if(b.rule==Gravity&&id!=BOSS)speed*=.73f;
    if(b.rule==Whack)speed*=1.6f;
    z.x+=reverse?speed:-speed;
    if(reverse&&z.x>247){z.hp=0;return;}
    if(b.rule==Portal&&!z.warp&&r>=3&&abs(z.x-X(5))<1){z.row-=3;z.x=X(3);z.warp=1;}
    if(z.x>19)return;
    if(b.rule==Brains){b.brains[r]=0;z.hp=0;sound(s_gulp);return;}
    if(b.mowers[r]==1){
        b.mowers[r]=19;sound(wet(r)?s_pool_cleaner:s_lawnmower);harm(z,9999);return;
    }
    if(z.x<7)lose();
}
int chooseZombie(){
    if(b.kind==Stand){
        int wave=b.wave+b.round*b.waves,total=4000,pick=0;
        for(auto entry:standPool[b.level-1]){
            if(entry.id<0||wave<entry.first||!entry.weight||entry.value>b.budget)continue;
            total+=entry.weight;
            if(rnd(total)<entry.weight)pick=entry.id;
        }
        return pick;
    }
    if(b.rule==Pogos)return POGO;
    if(b.rule==AirRaid)return BALLOON;
    if(b.rule==Bobsled)return rnd(2)?SLED:ZAMBONI;
    if(b.rule==Drop&&rnd(3)==0)return BUNGEE;
    if(b.rule==Whack)return rnd(5)?0:CONE;
    int level=campaign()?b.level:min(49,6+10*min(b.field,4)+min(3,b.round));
    u32 mask=allowed[level-1];
    if(b.kind==Survive&&b.round>0){
        mask|=allowed[min(48,level-1+b.round)];
        if(b.round>4)mask|=(1u<<GIANT)|(1u<<FOOT);
    }
    int choice=0,total=0;
    for(int id=0;id<=GIANT;id++){
        if(!(mask&(1u<<id))||!frequency[id]||threat[id]>b.budget)continue;
        if(earliest[id]>b.wave+b.round*5)continue;
        if(!pool()&&(id==DOLPHIN||id==SNORKEL||id==SLED))continue;
        if(campaign()&&debut[id]==level&&b.wave==earliest[id]&&id>0)return id;
        total+=frequency[id];if(rnd(total)<frequency[id])choice=id;
    }
    return choice;
}
void waves(){
    if(b.rule==Brains||b.rule==Vases||b.rule==Aquarium)return;
    if(b.rule==DrZ){
        bool alive=false;for(auto& z:b.zombies)if(z.hp>0&&z.type==BOSS)alive=true;
        if(!alive){win();return;}
    }
    if(b.budget>0){
        if(b.spawnDelay-->0)return;
        int id=b.pending?FLAG:chooseZombie();b.pending=0;
        int r=rnd(b.rows);
        // Spread the early waves across lanes. Avoid a run of attacks on
        // one row when there are still other clear approaches.
        if(b.wave<10&&id!=SNORKEL&&id!=DOLPHIN){
            int least=100;
            for(int j=0;j<b.rows;j++){
                int y=(j+b.wave+int(b.rng%6))%b.rows;
                if(!lane(y)||wet(y)&&(b.wave<4||id!=0))continue;
                int count=0;for(auto& z:b.zombies)if(z.hp>0&&z.row==y)count++;
                if(count<least){r=y;least=count;}
            }
        }
        for(int i=0;i<6;i++,r=(r+1)%b.rows){
            if(!lane(r))continue;
            if((id==DOLPHIN||id==SNORKEL)&&!wet(r))continue;
            if(wet(r)&&(id!=SNORKEL&&id!=DOLPHIN)&&(b.wave<4||id!=0))continue;
            break;
        }
        if(!lane(r))r=2;
        if(wet(r)&&id==0)id=DUCK;
        int x=235+rnd(10);
        if(b.rule==Whack){
            r=rnd(5);for(int c=8;c>=4;c--)if(b.cells[r][c].grave){x=X(c);break;}
        }
        if(spawn(id,r,x)){
            if(b.rule==Whack)burst(r,x,p_whackazombierise,12);
            if(wet(r)){burst(r,224,a_splash,13);sound(s_zombie_entering_water,1);}
            int amount=max(1,threat[id]);
            if(b.kind==Stand)for(auto entry:standPool[b.level-1])if(entry.id==id)amount=max(1,int(entry.value));
            b.budget-=amount;b.spawnDelay=6+rnd(10);
            if(id==SLED)for(int j=1;j<=2;j++)spawn(SLED,r,x+j*12);
        }
        return;
    }
    if(b.wave>=b.waves&&!art()&&!match()&&b.rule!=Slot&&b.rule!=DrZ){
        if(!live())nextRound();
        return;
    }
    if(b.timer>0)b.timer--;
    if(b.wave&&b.timer>90&&!live()&&b.rule!=DrZ)b.timer=90;
    if(b.timer)return;
    b.wave++;
    bool flag=(b.wave%10==0||b.wave==b.waves);
    int amount=1+(b.wave-1)/3+min(6,b.round);
    if(b.rule==Last)amount+=5;
    if(b.rule==DrZ)amount=3+rnd(4);
    if(b.rule==Whack)amount=1+b.wave/7;
    if(bowling())amount=2+b.wave/4;
    if(campaign()&&b.level<=3)amount=1+(b.wave>=6);
    b.budget=min(21,flag?amount*2+1:amount);
    if(b.kind==Stand&&b.level==5&&b.round==4&&b.wave==10)b.budget=31;
    b.pending=flag&&b.rule!=Whack;
    b.timer=b.rule==Whack?55:b.rule==DrZ?155:b.belt?245:460+rnd(95);
    if(flag){
        sound(b.wave==b.waves?s_finalwave:s_huge_wave);msg("Огромная волна!",38);
        if(b.field==1&&b.rule!=Whack)for(int r=0;r<5;r++)for(int c=5;c<9;c++)
            if(b.cells[r][c].grave&&rnd(3)==0){spawn(0,r,X(c));fxAt(r,c,p_zombierise);}
        if(pool()&&b.wave==b.waves){spawn(DUCK,2,X(6));spawn(DUCK,3,X(7));}
    }else if(b.wave==1)sound(s_awooga);
    else if(rnd(4)==0)sound(s_groan+rnd(6));
}
void aquarium(){
    int count=0;
    for(auto& z:b.zombies)if(z.hp>0){
        count++;z.age++;z.x+=z.phase?.6f:-.6f;if(z.x<34||z.x>208)z.phase^=1;
        if(z.age%135==0)drop(z.row,colAt(z.x),25);
        if(z.age%20==0)z.hp-=10;
    }
    if(b.sun>=1000)win();else if(!count&&b.sun<100)lose();
}
void completePuzzle(){
    if(endless()||(campaign()&&b.rule==Vases&&b.round<2)){
        int level=b.level,round=b.round+1;Kind k=b.kind;
        user.best[k]=max(user.best[k],round);setup(k,level,round);user.resume=true;save();
    }else win();
}
void step(){
    b.ticks++;
    for(int& cd:b.cool)if(cd>0)cd--;
    if(b.wind)b.wind--;if(b.freeze)b.freeze--;if(b.flash)b.flash--;
    if(b.storm&&b.ticks%137==0){b.flash=9;sound(s_thunder);}
    for(auto& f:b.effects)if(f.life)f.life--;
    for(auto& d:b.drops)if(d.life){d.y=min(d.stop,d.y+.045f);d.life--;}
    if(user.automatic&&b.ticks%12==0){
        for(auto& d:b.drops)if(d.life&&d.life<150&&d.y>=d.stop){collect();break;}
    }
    if(b.belt&&--b.conveyor<=0){
        addCard(beltCard());b.conveyor=b.rule==DrZ?50:bowling()?46:70;
    }
    if(!b.belt&&!night()&&b.rule!=Last&&b.rule!=Brains&&b.rule!=Aquarium&&--b.sky<=0){
        drop(rnd(b.rows),rnd(9),b.rule==Sunny?75:25,true);
        b.sky=b.level==1&&campaign()?108:155+rnd(34);
    }
    if(b.rule==Aquarium){aquarium();return;}
    if(b.rule==Slot&&b.sun>=2000){win();return;}
    if(b.rule==Brains){
        bool done=true;for(int r=0;r<5;r++)done&=!b.brains[r];
        if(done){completePuzzle();return;}
        bool pending=false;for(auto& d:b.drops)pending|=d.life&&d.value>0;
        if(!pending&&b.sun<50&&!live()){lose();return;}
    }
    bool complete=art()||b.rule==Vases;
    for(int r=0;r<b.rows;r++){
        int& mower=b.mowers[r];
        if(mower>1){
            mower+=4;
            for(auto& z:b.zombies)if(z.hp>0&&z.row==r&&!z.ally&&z.type!=BOSS&&abs(z.x-mower)<12)harm(z,9999);
            if(mower>=260)mower=0;
        }
        for(int c=0;c<9;c++){
            auto& t=b.cells[r][c];
            if(art()&&pattern(r,c)>=0&&t.type!=pattern(r,c))complete=false;
            if(t.vase)complete=false;
            plantAction(t,r,c);
        }
    }
    for(auto& s:b.shots)if(s.life)moveShot(s);
    for(auto& z:b.zombies)if(z.hp>0){
        zombieStep(z);if(page!=Play)return;
    }
    if((complete&&(b.rule!=Vases||!live()))||(match()&&b.score>=b.goal)){
        completePuzzle();
        return;
    }
    waves();
}
bool findMatch(){
    bool gone[5][9]={};int total=0;
    for(int r=0;r<5;r++)for(int c=0;c<9;c++){
        int p=b.cells[r][c].type;if(p<0)continue;
        if(r>=2&&b.cells[r-1][c].type==p&&b.cells[r-2][c].type==p)gone[r][c]=gone[r-1][c]=gone[r-2][c]=true;
        if(c>=2&&b.cells[r][c-1].type==p&&b.cells[r][c-2].type==p)gone[r][c]=gone[r][c-1]=gone[r][c-2]=true;
    }
    for(int c=0;c<9;c++){
        int j=4;
        for(int r=4;r>=0;r--)if(!gone[r][c]&&b.cells[r][c].type>=0)b.cells[j--][c]=b.cells[r][c];
        else if(gone[r][c]){total++;fxAt(r,c,p_starburst);}
        while(j>=0){
            constexpr int p[]={PEA,NUT,FLOWER,PUFF,CHOMP};
            auto& t=b.cells[j--][c];put(t,p[rnd(5)]);t.asleep=false;
        }
    }
    if(total){b.score+=max(1,total/3);b.sun+=total*10;sound(s_chime);}
    return total!=0;
}
void interact(){
    int r=b.row,c=b.col;auto& t=b.cells[r][c];
    if(match()){
        if(b.rule==Twist){
            int y=min(3,r),x=min(7,c);
            auto& a=b.cells[y][x];auto& u=b.cells[y][x+1];auto& d=b.cells[y+1][x];auto& v=b.cells[y+1][x+1];
            swap(a,u);swap(a,v);swap(a,d);
        }else if(b.held<0){b.held=r*9+c;return;}
        else{
            int y=b.held/9,x=b.held%9;b.held=-1;
            if(abs(y-r)+abs(x-c)!=1)return;
            swap(t,b.cells[y][x]);if(!findMatch()){swap(t,b.cells[y][x]);sound(s_buzzer);return;}
        }
        for(int j=0;j<10&&findMatch();j++){}
        return;
    }
    if(b.rule==Whack){
        burst(r,X(c),a_hammer,10);
        for(auto& z:b.zombies)if(z.hp>0&&z.row==r&&abs(z.x-X(c))<20){harm(z,2000);sound(s_bonk);return;}
        if(t.grave&&b.sun>=75){t.grave=false;b.sun-=75;}return;
    }
    if(b.rule==Aquarium){
        if(wet(r)&&b.sun>=100){spawn(DUCK,r,X(c));b.sun-=100;}
        else if(b.sun>=5){for(auto& z:b.zombies)if(z.hp>0&&abs(z.x-X(c))<30)z.hp=min(270,z.hp+140);b.sun-=5;}
        return;
    }
    if(b.rule==Vases&&t.vase){
        if(t.vase>0){if(!addCard(t.vase-1)){msg("Сначала посади растение");return;}}
        else spawn(-1-t.vase,r,X(c));
        burst(r,X(c),a_hammer,10,1);fxAt(r,c,t.vase>0?p_vaseshatterleaf:p_vaseshatterzombie);
        t.vase=0;sound(s_vase_breaking);return;
    }
    if(!useCard(r,c)){
        sound(s_buzzer);msg(b.cool[b.slot]?"Перезарядка":price(b.slot)>b.sun?"Мало солнца":
            t.asleep?"Разбуди гриб кофе":wet(r)?"Нужна кувшинка":roof()?"Проверь горшок":"Здесь нельзя",17);
    }
}
