bool fits(float x,float y,float height,float radius){
    if(x<1||x>=MW-1||y<height+1||y>=MH)return false;
    for(int j=int(y-height);j<=int(y-.0001f);j++)
        for(int i=int(x-radius);i<=int(x+radius);i++)if(blocked(i,j))return false;
    return true;
}
bool move(Body& b,float dt,float h,float r,bool down,bool stepUp){
    float x=b.x+b.vx*dt;
    if(fits(x,b.y,h,r))b.x=x;
    else if(stepUp&&fits(x,b.y-1,h,r)&&fits(b.x,b.y-1,h,r)){b.x=x;b.y--;}
    else b.vx=0;
    float y=b.y+dt*b.vy;
    bool platform=!down&&int(b.y-.0001f)!=int(y-.0001f)&&tile(int(b.x),int(y-.0001f))==Platform;
    if(fits(b.x,y,h,r)&&!(platform&&b.vy>0)){b.y=y;return false;}
    bool grounded=b.vy>=0;b.vy=0;
    if(grounded)b.y=int(b.y+.9999f);
    return grounded;
}
void grapple(){
    if(p.hook){p.hook=false;return;}
    if(!s.qty[Hook])return;
    float dx=p.cx,dy=manualAim?p.cy+1:-3;
    for(int i=1;i<40;i++){
        float u=.5f*i/magnitude(dx,dy),x=p.x+u*dx,y=p.y-1.5f+u*dy;
        if(solid(tile(int(x),int(y)))){p.hook=true;p.hookX=x;p.hookY=y;play(sItem_5);return;}
    }
}
void physics(unsigned tap,unsigned k,float dt){
    int sx=!!(k&Right)-!!(k&Left),sy=!!(k&Brake)-!!(k&Gas);
    int feet=tile(tx(),ty()),head=tile(tx(),ty()-2);
    bool wet=liquid(feet)||liquid(head),rope=feet==Rope||tile(tx(),ty()-1)==Rope;
    p.grace-=dt;p.swing-=dt;p.use-=dt;p.coyote-=dt;
    if(sx){p.face=sx;if(!manualAim)p.cx=2*sx;}
    bool wings=flight(),boots=worn(405)||worn(898)||worn(1862)||worn(5000);
    float speed=boots?13:equipped(Hermes)||worn(1579)?12:7.6f;if(s.swift>0)speed*=1.25f;if(wet)speed*=.55f;if(feet==Web)speed*=.25f;
    p.vx+=clamp(speed*sx-p.vx,-dt*48,dt*48);
    if(p.ground){p.coyote=.09f;p.jumps=worn(1164)?3:equipped(CloudJar)||worn(399)||worn(987)||worn(857);p.air=wings?1.5f:.8f;p.fall=p.y;}
    if((tap&(Hand|Jump))&&(p.coyote>0||p.jumps||wet||rope||p.hook)){
        if(p.coyote<=0&&p.jumps)p.jumps--;
        p.vy=wet?-10:equipped(GelMount)?-24:-18.5f;p.ground=false;p.hook=false;
        play(p.coyote>0?sJump:sDouble_Jump);p.coyote=0;
    }
    if(p.hook){
        velocity(p,p.hookX-p.x,p.hookY-p.y+1,19);p.fall=p.y;
        if(dist(p.hookX,p.hookY+1)<3||!solid(tile(int(p.hookX),int(p.hookY))))p.hook=false;
    }else if(rope&&sy){p.vy=sy*7;p.fall=p.y;}
    else if((k&Hand)&&(wings||boots||worn(128))&&p.air>0){p.vy=-12;p.air-=dt;}
    else p.vy=min(wet?5.f:32.f,p.vy+dt*(wet?14:35));
    if(wet||wings||equipped(GelMount)||worn(158)||worn(396))p.fall=p.y;
    p.fall=min(p.fall,p.y);
    p.ground=move(p,dt,2.65f,.52f,sy>0,p.ground&&sx);
    if(p.ground&&p.y-p.fall>25)hurt(int(p.y-p.fall-25)*10,0,true);
    if(liquid(head)&&s.gills<=0){p.breath-=dt;if(p.breath<0)hurt(12,0,true);}
    else p.breath=min(12.f,p.breath+dt*5);
    if((feet==Lava||head==Lava)&&s.obsidian<=0)hurt(80,0);
    if(feet==Spike||tile(tx(),ty()+1)==Spike)hurt(30,-p.face);
    if(tile(tx(),ty()+1)==Hellstone&&!equipped(Skull)&&s.obsidian<=0)hurt(20,0,true);
    if(feet==Star){change(tx(),ty(),Air);if(night()){grant(Stars);play(sGrab);}}
    if(!s.hp)return;
    p.regen+=dt;p.magic+=dt;
    if(p.magic>.16f&&s.mp<s.maxmp){s.mp++;p.magic=0;}
    if(p.regen>5&&s.hp<s.maxhp){
        int n=1+int(equipped(Band)||worn(860))+(s.regen>0?3:0);
        for(int i=-4;i<=4;i++)if(tile(tx()+i,ty())==Camp)n++;
        s.hp=min(int(s.maxhp),s.hp+n);p.regen=4;
    }
}
bool walker(int t){return t==0||t==1||t==4||t==8||t==16||t==17||t==19||t==25||t==26;}
void spawn(int t,float x,float y){
    if(x<2||x>MW-2||y<5||y>=MH-2)return;
    for(auto& m:mobs)if(!m.hp){
        m={};m.x=x;m.y=y;m.type=t;m.hp=m.life=lifePool[t]*((s.bosses&32)?2:1);
        m.cool=.7f;return;
    }
}
void spawnWave(){
    int z=zone(),n=0;for(auto& m:mobs)if(m.hp)n++;
    if(n>=6||boss.hp||twin.hp)return;
    int x=tx()+(roll(2)?1:-1)*(16+roll(4)),y=ty()-4;
    int t=night()?(roll(2)?1:2):0;
    if(z==Underworld)t=roll(2)?8:12;
    else if(z==Dungeon)t=4;
    else if(z==Cavern)t=roll(2)?3:4;
    else if(z==Corruption)t=5;
    else if(z==JungleZone)t=roll(2)?6:9;
    else if(z==Ocean&&liquid(tile(tx(),ty())))t=10;
    else if(z==High)t=7;
    if(s.wave)t=s.wave<=5?15+s.wave:19+s.wave;
    if(walker(t)){
        while(y>ty()-12&&blocked(x,y))y--;
        while(y<ty()+10&&!blocked(x,y+1))y++;
        if(!fits(x+.5f,y+1,1.8f,.42f))return;
    }
    spawn(t,x+.5f,y+1);if(t==1)play(sZombie_0);
}
void updateMob(Mob& m,float dt){
    int t=m.type,dir=p.x>m.x?1:-1;
    m.timer+=dt;m.cool-=dt;m.hit-=dt;
    if(dist(m.x,m.y)>sq(38)){m.hp=0;return;}
    if(walker(t)){
        bool slime=t==0||t==8;
        if(m.hit<=0&&!slime)m.vx=dir*(t==4?3.5f:2.5f);
        m.vy=min(23.f,m.vy+dt*30);
        if(move(m,dt,slime?1.2f:1.9f,.46f,false,true)&&m.cool<=0){
            if(slime||!m.vx||p.y<m.y-1){m.vy=-12-roll(5);m.vx=dir*(4+roll(3));}
            m.cool=slime?1.1f:.55f;
        }
    }else{
        if(m.hit<=0&&m.cool<=0){
            bool shooter=t==6||t==7||t==12||t==20||t==22||t==23;
            if(shooter)shoot(m.x,m.y-1,p.x-m.x,p.y-m.y,damage[t],4,11);
            velocity(m,p.x-m.x-(shooter?dir*6:0),p.y-m.y+(shooter?-3:0),t==3?6:5);
            m.cool=shooter?2:.76f;
        }
        m.x+=dt*m.vx;m.y+=dt*m.vy;
    }
    if(abs(p.x-m.x)<1.25f&&abs(p.y-m.y)<2)hurt(damage[t]*((s.bosses&32)?2:1),-dir);
}
void lateBoss(Mob& m,float dt,bool angry){
    int k=m.type,dir=p.x>m.x?1:-1;
    float dx=p.x-m.x,dy=p.y-m.y;
    if(isPillar(k)){
        if(m.cool<=0){
            if(m.phase>0)spawn(21+k-13,p.x+(roll(2)?11:-11),p.y-5);
            else shoot(m.x,m.y-2,dx,dy+1,36,5,12);
            m.cool=m.phase>0?1.35f:2.2f;
        }
        return;
    }
    if(k==17){
        // The hands fall at 120k and 95k; the forehead opens before the core.
        int stage=(m.hp<=120000)+(m.hp<=95000)+(m.hp<=50000);
        m.vx=clamp(dx+8.f,-9.f,9.f);m.vy=clamp(dy-3.5f,-7.f,7.f);
        if(m.cool<=0){
            int sign=m.phase%2?1:-1;
            if(m.phase%6==5){
                for(int j=-3;j<=3;j++)shoot(m.x,m.y-2,dx,dy+1+j*1.35f,100,5,24);
                play(sRoar_2);
            }else{
                float origin=m.x+sign*(stage<2?5:2);
                shoot(origin,m.y,p.x-origin,dy-1,65,5,17);
                if(stage>=2)shoot(m.x,m.y-2,dx,dy+2,55,5,11);
            }
            ++m.phase;m.cool=m.phase%6==5?2.45f:1.55f-stage*.18f;
        }
    }else if(k==11||k==19||k==20){
        m.vy=min(25.f,m.vy+dt*31);
        if(move(m,dt,2,.75f,false,true)&&m.cool<=0){
            m.vx=clamp(dx,-10.f,10.f);m.vy=k==20?-20:-15;m.cool=angry?.76f:1.35f;
            if(k==20)spawn(8,m.x,m.y);
            for(int j=-1;j<=1;j++)shoot(m.x,m.y-1,dx,dy+j*2,36,5,14);
        }
        if(abs(dx)>17||abs(dy)>12){m.x=p.x+dir*6;m.y=p.y-6;m.vy=1;}
        return;
    }else if(m.cool<=0){
        int turn=++m.phase,sign=turn%2?1:-1;
        bool dash=turn%4==0||k==8||k==21||(k==10&&angry);
        if(k==12||k==18){m.x=p.x+sign*9;m.y=p.y-3-roll(4);dx=p.x-m.x;dy=p.y-m.y;}
        if(dash)velocity(m,dx,dy,angry?18:13);
        else velocity(m,dx+sign*8,dy-4,angry?10:7);
        if(k==8&&turn%4==0)spawn(20,m.x,m.y);
        if(k==10&&turn%3==0)spawn(6,m.x,m.y);
        if(k==12&&turn%4==0)spawn(23,m.x,m.y);
        if(k==18&&turn%3==0)spawn(11,m.x,m.y);
        if(k==23&&turn%3==0)spawn(16,m.x,m.y);
        int spread=k==22||k==26?3:k==9||k==12||k==24||k==25?1:0;
        if(!dash||turn%3==0)for(int j=-spread;j<=spread;j++)
            shoot(m.x,m.y-1,dx-j*dy*.18f,dy+j*dx*.18f,k==22?55:38,5,k==25?21:13);
        m.cool=k==8?.64f:angry?.86f:1.24f;
    }
    m.x+=dt*m.vx;m.y+=dt*m.vy;
}
void updateBoss(Mob& m,float dt){
    int t=m.type;
    if((t==1||(t>=6&&t<=9)||t==4||t==23||t==24)&&!night()){m.hp=0;return;}
    if(dist(m.x,m.y)>sq(72)){m.hp=0;return;}
    m.timer+=dt;m.hit-=dt;m.cool-=dt;
    bool angry=m.hp<m.life/2;
    if(t>=8)lateBoss(m,dt,angry);
    else if(!t){
        m.vy=min(25.f,m.vy+dt*30);
        if(move(m,dt,2,.8f,false,true)&&m.cool<=0){
            m.vy=-17-roll(5);m.vx=clamp(p.x-m.x,-9.f,9.f);m.cool=angry?.8f:1.35f;
            if(++m.phase%4==0)spawn(0,m.x,m.y);
        }
        if(abs(p.x-m.x)>18||abs(p.y-m.y)>10){m.x=p.x;m.y=p.y-7;m.vy=1;}
    }else if(t==5){
        m.x+=dt*(2.5f+4*(1-float(m.hp)/m.life));m.y=p.y;
        if(m.cool<=0){shoot(m.x,m.y-4,p.x-m.x,3,28,5,14);m.cool=angry?.65f:1.3f;}
        if(p.x<m.x-3)hurt(100,1,true);
    }else{
        if(m.cool<=0){
            m.phase++;
            bool charge=t==2||m.phase%4==0||(angry&&m.phase%2==0);
            int sign=(m.phase%2?1:-1)*(t==7?-1:1);
            if(charge)velocity(m,p.x-m.x,p.y-m.y,angry?18:13);
            else velocity(m,p.x+sign*7-m.x,p.y-5-m.y,7);
            if(t==1&&!angry&&m.phase%3==1)spawn(11,m.x,m.y);
            if(t==3&&m.phase%3==1)spawn(6,m.x,m.y);
            if(t==3||t>=6||t==4)shoot(m.x,m.y-1,p.x-m.x,p.y-m.y,t>=6?32:17,5,t>=6?16:12);
            m.cool=t==2?.62f:angry?.96f:1.37f;
        }
        m.x+=m.vx*dt;m.y+=m.vy*dt;
    }
    if(abs(p.x-m.x)<(t==0?4.f:2.6f)&&abs(p.y-m.y)<3.7f)hurt(bossDmg[t],p.x>m.x?1:-1);
}
// Local, whole-tile flow. Visit from the bottom up, so each unit only
// falls one cell during a step and the oceans don't require a world scan.
void flow(){
    int moved=0;
    for(int y=min(MH-2,ty()+9);y>=max(1,ty()-10);y--){
        for(int x=max(1,tx()-16);x<=min(MW-2,tx()+16);x++){
            int t=tile(x,y);if(!liquid(t)&&t!=Sand)continue;
            int below=tile(x,y+1);
            if((t==Lava&&below==Water)||(t==Water&&below==Lava)){
                change(x,y,Air);change(x,y+1,Obsidian);
            }else if(t==Sand){
                if(below!=Air&&!liquid(below))continue;
                if(abs(x+.5f-p.x)<1.1f&&abs(y+2-p.y)<3)continue;
                change(x,y,below);change(x,y+1,Sand);
            }else{
                int dest=x;
                if(!soft(below)){
                    int dir=roll(2)?1:-1;
                    if(soft(tile(x+dir,y))&&soft(tile(x+dir,y+1)))dest=x+dir;
                    else if(soft(tile(x-dir,y))&&soft(tile(x-dir,y+1)))dest=x-dir;
                    else continue;
                }
                change(x,y,Air);change(dest,y+1,t);
            }
            if(++moved==64)return;
        }
    }
}
const char* waveName(int w){
    const char* names[]={"",tr("Тыквенная луна","PUMPKIN MOON"),tr("Морозная луна","FROST MOON"),
        tr("Затмение","ECLIPSE"),tr("Армия древних","OLD ONES ARMY"),tr("Марсиане","MARTIAN MADNESS"),
        tr("Армия гоблинов","GOBLIN ARMY"),tr("Пираты","PIRATES")};
    return names[w];
}
void campaignStep(float dt){
    for(auto time:{&s.swift,&s.gills,&s.obsidian,&s.archery,&s.magicPower,&s.spelunker})*time=max(0.f,*time-dt);
    if(wireClock>0)wireClock-=dt;
    if(s.timerX&&(timerClock-=dt)<=0){
        auto f=objectAt(s.timerX,s.timerY);
        if(f&&f->item==583)pulse(s.timerX,s.timerY);else s.timerX=s.timerY=0;
        timerClock=1;
    }
    if(wireClock<=0&&tile(tx(),ty())==Drop)if(auto f=objectAt(tx(),ty()))if(f->item==529)pulse(tx(),ty());
    if(bite>0){
        if(dist(castX,castY)>100||tile(int(castX),int(castY))!=Water)bite=0;
        if(bite>=1.6f&&bite-dt<1.6f){play(sSplash_0);say(tr("Клюет! Нажми E","BITE! PRESS E"),1.5f);}
        bite-=dt;
    }
    if(s.summonId&&(summonClock-=dt)<=0){
        summonClock=.45f;
        if(auto m=closest(18,false))shoot(p.x,p.y-3,m->x-p.x,m->y-p.y+2,boost(definition(s.summonId).attack,8),6,29);
    }
    if(boss.hp||twin.hp)return;
    if(s.lunarTime>0){
        s.lunarTime-=dt;if(s.lunarTime<=0)summon(17);
    }else if((s.flags&1)&&ty()<355){
        for(int i=0;i<4;i++)if(!hasBoss(13+i)&&abs(pillarX[i]-tx())<=14)summon(13+i);
    }
    if(s.wave){
        int w=s.wave;s.eventTime-=dt;
        if(s.eventTime<=0||(w<=2&&!night())||(w==3&&night())){s.wave=0;return;}
        if(s.killed>=20){
            s.wave=0;
            if(w==3)give(1570);
            else if(w==6){give(398);s.progress|=1u<<27;}
            else if(w==7){give(2584);s.progress|=1u<<28;}
            else summon(w==1?23:w==2?24:w==4?26:25);
        }
    }
}
void clockStep(float dt){
    s.time+=dt/60;if(s.time>=24){s.time-=24;s.day++;}
    s.skin=max(0.f,s.skin-dt);s.regen=max(0.f,s.regen-dt);s.owl=max(0.f,s.owl-dt);s.potion=max(0.f,s.potion-dt);
    campaignStep(dt);mobClock-=dt;saveClock+=dt;starClock-=dt;
    flowClock-=dt;if(flowClock<=0){flowClock=.22f;flow();}
    if(mobClock<=0){spawnWave();mobClock=s.wave?1.1f:night()||ty()>350?3.4f:7.f;}
    if(starClock<=0){
        starClock=10+roll(15);
        int x=tx()+roll(29)-14;
        for(int y=ty()-9;y<=ty()+8;y++){
            if(tile(x,y)==Sapling){
                int j=1;while(j<9&&tile(x,y-j)==Air)j++;
                if(j>=6){for(int k=0;k<j;k++)change(x,y-k,k==j-1?Leaves:Trunk);}
                break;
            }
            if(night()&&y<335&&soft(tile(x,y))&&solid(tile(x,y+1))){change(x,y,Star);break;}
        }
    }
}
void simulate(unsigned tap,unsigned keys,float dt){
    if(tap&LibraryKey){catalogue(held()?sourceID(held()):1);return;}
    if(tap&Pause){enter(Paused);return;}
    if(tap&Map){enter(Pack);listItems();return;}
    if(tap&Collect){enter(Craft);listRecipes();return;}
    if(tap&Duck){mapX=tx();mapY=ty();enter(Atlas);return;}
    if(tap&CameraKey){enter(Journal);return;}
    if(tap&SaveGame){if(saveGame())say(tr("Сохранено","SAVED"));return;}
    if(tap&Reload){if(!useItem(slotOf(499))&&!heal(Potions)&&!heal(Heal)&&!heal(Mushrooms))say(s.potion>0?tr("Зелье восстанавливается","POTION COOLDOWN"):tr("Лечение недоступно","NO HEALING")); }
    if(tap&TimeKey)grapple();
    if(tap&AimKey){manualAim=false;p.cx=p.face*2;p.cy=-1;}
    if(number>=0||tap&(NextWeapon|PrevWeapon)){
        s.slot=number>=0?wrap(number-1,10):wrap(s.slot+(tap&NextWeapon?1:-1),10);
        if(held())say(label(held()),.9f);play(sMenu_Tick);
    }
    constexpr unsigned arrows=DoorKey|Job|LookLeft|LookRight;
    if(keys&arrows){
        repeat-=dt;if(tap&arrows||repeat<=0){
            p.cx=clamp(p.cx+!!(keys&LookRight)-!!(keys&LookLeft),-5,5);
            p.cy=clamp(p.cy+!!(keys&Job)-!!(keys&DoorKey),-6,4);
            if(p.cx)p.face=p.cx>0?1:-1;
            manualAim=true;repeat=tap&arrows?.28f:.11f;
        }
    }else if(!manualAim){
        p.cx=keys&(Gas|Brake)?0:p.face*2;p.cy=keys&Gas?-3:keys&Brake?1:-1;
    }
    targetPick();
    if(tap&(Start|Use)){interact();if(page!=Play)return;}
    if((keys&Action)&&(!(held()>=ItemCount&&definition(sourceID(held())).fish)||(tap&Action)))activate(held());
    if(page!=Play)return;
    clockStep(dt);
    int n=int(dt*70)+1;
    for(int j=0;j<n&&page==Play;j++){
        float delta=dt/n;physics(j?0:tap,keys,delta);
        if(page!=Play)break;
        for(auto& m:mobs)if(m.hp)updateMob(m,delta);
        if(boss.hp)updateBoss(boss,delta);if(twin.hp)updateBoss(twin,delta);
        if(page==Play)projectiles(delta);
    }
    explore();
    if(page==Play&&saveClock>80&&!boss.hp&&!twin.hp)saveGame();
    constexpr int songs[]={s1,s14,s21,s7,s8,s22,s4,s23,s36,s15};
    constexpr int bossSongs[]={s5,s5,s5,s17,s5,s12,s12,s12,s17,s5,s24,s25,s17,s34,s34,s34,s34,s38,s17,s5,s30,s25,s28,s26,s32,s37,s39};
    static_assert(sizeof bossSongs/sizeof *bossSongs==BossCount);
    int music=songs[zone()];
    if(night()&&zone()==Forest)music=s.town&&dist(s.houseX[0],s.houseY[0])<400?s46:s3;
    backgroundAudio(boss.hp||twin.hp?bossSongs[boss.type]:s.wave?s27:music);
}
