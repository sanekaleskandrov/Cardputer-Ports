// World interactions, material drops and late-game equipment.
bool jungleDepth(){return tx()>=2740&&tx()<3480&&ty()>=350&&ty()<1020;}
bool templeArea(){return tx()>=3030&&tx()<=3290&&ty()>=665&&ty()<=844;}
bool bulb(int x,int y){
    return mechanical()&&x>=2750&&x<=3350&&y>=350&&y<980&&
        hash32(u32(x)+y*787u+s.seed)%29==0&&tile(x,y)==Jungle;
}
int wireAt(int x,int y){
    for(int i=0;i<96;i++)if(s.wires[i].x==x&&s.wires[i].y==y)return i;
    return -1;
}
void wireTool(int x,int y,bool cut){
    if(x<=0||x>=MW-1||y<2||y>=MH-1)return;
    int i=wireAt(x,y);
    if(cut){
        if(i>=0&&give(530)){s.wires[i]={};play(sGrab);}
    }else if(i<0){
        if(!owned(530)){say(tr("Нужен провод","NEED WIRE"));return;}
        for(auto& w:s.wires)if(!w.x){
            w={u16(x),u16(y)};consume(slotOf(530));play(sDig_0);return;
        }
        say(tr("Лимит проводки","WIRE LIMIT"));
    }
}
void pulse(int x,int y){
    int start=wireAt(x,y);if(start<0){say(tr("Нет провода","NO WIRE"));return;}
    if(wireClock>0)return;
    wireClock=.6f;play(sMenu_Tick);
    bool seen[96]={};u8 queue[96];int end=1;queue[0]=start;seen[start]=true;
    Fixture* origin=nullptr;Fixture* dest=nullptr;
    for(int i=0;i<end;i++){
        auto w=s.wires[queue[i]];
        for(int j=0;j<96;j++)if(!seen[j]&&s.wires[j].x&&
            abs(w.x-s.wires[j].x)+abs(w.y-s.wires[j].y)==1){
            seen[j]=true;queue[end++]=j;
        }
        int t=tile(w.x,w.y);
        if(t==Door)change(w.x,w.y,OpenDoor);
        if(t==OpenDoor&&abs(w.x+.5f-p.x)>1.1f)change(w.x,w.y,Door);
        auto f=objectAt(w.x,w.y);if(!f)continue;
        if(f->item==1263){if(dist(w.x+.5f,w.y)<10)origin=f;else dest=f;}
        if(f->item==539)shoot(w.x+.5f,w.y+.5f,w.x>=x?1:-1,0,40,2,24);
        if(f->item==580){
            Shot b{};b.x=w.x;b.y=w.y;b.power=250;
            f->item=0;change(w.x,w.y,Air);blast(b);
        }
    }
    if(origin&&dest&&!blocked(dest->x,dest->y-1)&&!blocked(dest->x,dest->y-2)&&!blocked(dest->x,dest->y-3)){
        p.x=dest->x+.5f;p.y=p.fall=dest->y;p.hook=false;play(sItem_4);
    }
}
bool campaignInteraction(){
    int x=tx()+p.cx,y=ty()+p.cy;
    if(auto f=objectAt(x,y))if(f->item==538||f->item==513){pulse(x,y);return true;}
    if(auto f=objectAt(x,y))if(f->item==583){
        if(s.timerX==x&&s.timerY==y)s.timerX=s.timerY=0;
        else{s.timerX=x;s.timerY=y;timerClock=0;}
        play(sMenu_Tick);return true;
    }
    if(boss.hp||twin.hp||s.wave)return false;
    if(hasBoss(11)&&!(s.flags&1)&&s.lunarTime<=0&&abs(tx()-815)<12&&ty()<290){
        summon(12);return true;
    }
    if(jungleDepth()&&mechanical()){
        for(int j=y-2;j<=y+2;j++)for(int i=x-2;i<=x+2;i++)if(bulb(i,j)){
            change(i,j,Mud);summon(10);return true;
        }
    }
    return false;
}
void extraLoot(int k){
    if(boss.hp&&isPillar(boss.type)&&boss.phase>0)boss.phase--;
    if(s.wave)s.killed++;
    if(k==4){give(154,2+roll(4));if(hasBoss(10)&&zone()==Dungeon)give(1508,1+roll(2));}
    if(k==7){give(320);if(hasBoss(5))give(575,1+roll(3));}
    if(k==9&&hasBoss(5)&&!roll(4))give(1328);
    if(k==12&&!roll(8))grant(Wand);
    if(k==0&&!roll(70))give(1309);
    if(k==3&&!roll(3))give(183);
    if(k==10)give(319);
    if(zone()==Frost&&!roll(3))give(5070);
    if(zone()==Ocean){if(!roll(3))give(362,2);if(hasBoss(5)&&!roll(6))give(1315);}
    if(zone()==High&&!roll(12))grant(StarFury);
    if(k==4&&ty()>355&&!roll(90))give(989);
    if(!hasBoss(5))return;
    if(ty()>350&&!roll(3))give(521);
    if(ty()>350&&!roll(5))give(502);
    if(ty()>350&&!roll(9))give(501);
    if(ty()>350&&!roll(32))give(4988);
    if(!roll(85)){int i=roll(3);if(!hasBoss(i?7+i:6))give(i?555+i:544);}
    if(hasBoss(11)&&zone()==High&&!s.wave&&!boss.hp&&!twin.hp&&!roll(5)){
        s.wave=5;s.killed=0;s.eventTime=240;
    }
}
bool fish(int id){
    if(bite>0){
        if(bite<1.6f){
            int bait=owned(2673)&&zone()==Ocean?2673:2002;
            if(!owned(bait)){bite=0;return true;}
            if(bait==2673){if(!boss.hp&&!twin.hp&&!s.wave){consume(slotOf(bait));summon(21);}}
            else{
                if(!roll(3))consume(slotOf(bait));
                constexpr int fishIDs[]={2290,2297,2298,2303,2306,2309};
                give(fishIDs[roll(6)]);play(sGrab);
            }
        }
        bite=0;return true;
    }
    if(!owned(2002)&&!(owned(2673)&&zone()==Ocean)){say(tr("Нужна наживка","NEED BAIT"));return true;}
    int x=tx()+p.cx;
    for(int j=-3;j<=6;j++)if(tile(x,ty()+j)==Water){
        castX=x+.5f;castY=ty()+j+.2f;bite=4+roll(6)-definition(sourceID(id)).fish*.03f;
        p.use=.65f;play(sItem_5);return true;
    }
    say(tr("Бросай в воду","CAST INTO WATER"));return true;
}
bool extraUse(int id){
    int key=sourceID(id);auto& a=definition(key);
    if(a.fish)return fish(id);
    if(key==509||key==510){wireTool(tx()+p.cx,ty()+p.cy,key==510);return true;}
    int k=-1,wave=0;
    bool hard=hasBoss(5),allowed=true;
    switch(key){
    case 556:case 557:k=key==556?8:9;allowed=hard&&night();break;
    case 1293:k=11;allowed=hasBoss(10)&&templeArea();break;
    case 3601:k=17;allowed=hasBoss(11)&&!(s.flags&1)&&s.lunarTime<=0;break;
    case 1331:k=18;allowed=zone()==Corruption;break;
    case 5120:k=19;allowed=zone()==Frost;break;
    case 4988:k=20;allowed=hard&&ty()<350;break;
    case 4961:k=22;allowed=hasBoss(10)&&night();break;
    case 1844:case 1958:wave=key==1844?1:2;allowed=hasBoss(10)&&night();break;
    case 361:wave=6;break;
    case 1315:wave=7;allowed=hard;break;
    case 2767:wave=3;allowed=hasBoss(10)&&!night();break;
    case 3828:wave=4;checkStations();allowed=hasBoss(11)&&benches[466];break;
    case 1291:if(s.maxhp<400||s.maxhp>=500)return false;s.hp+=5;s.maxhp+=5;break;
    case 290:s.swift=480;break;
    case 291:s.gills=240;break;
    case 294:s.magicPower=240;break;
    case 296:s.spelunker=300;break;
    case 288:s.obsidian=360;break;
    case 303:s.archery=480;break;
    default:
        if(a.health||a.restore){
            if((!a.health||s.hp==s.maxhp||s.potion>0)&&(!a.restore||s.mp==s.maxmp))return false;
            if(a.health&&s.potion<=0){s.hp=min(int(s.maxhp),s.hp+a.health);s.potion=60;}
            s.mp=min(int(s.maxmp),s.mp+a.restore);
        }else return false;
    }
    if(k>=0||wave){
        if(!allowed||boss.hp||twin.hp||s.wave){say(tr("Условия призыва: B","CHECK SUMMON RULES: B"));return false;}
        if(wave){s.wave=wave;s.killed=0;s.eventTime=300;mobClock=0;}
        else summon(k);
    }
    consume(id);p.use=.5f;play(sItem_4);return true;
}
Mob* closest(float radius,bool forward){
    Mob* target=nullptr;float best=sq(radius);
    enemies([&](Mob& m){
        if(major(m)&&isPillar(m.type)&&m.phase)return;
        float d=dist(m.x,m.y);
        if(d<best&&(!forward||(m.x-p.x)*p.face>=-1)){best=d;target=&m;}
    });
    return target;
}
void extraAttack(int id){
    const auto& a=definition(sourceID(id));int power=boost(a.attack,a.flags);
    if(!power)return;
    p.tool=id;p.use=max(.08f,a.speed/60.f);p.swing=min(.22f,p.use);
    bool magic=a.flags&4,melee=a.flags&1,rangedWeapon=a.flags&2;
    if(a.flags&8){
        if(s.summonId!=a.id&&s.mp>=10){s.summonId=a.id;s.mp-=10;summonClock=0;play(sItem_4);}
        return;
    }
    if(a.mana){
        if(s.mp<a.mana&&equipped(ManaFlower))useItem(ManaPot);
        if(s.mp<a.mana)return;
        s.mp-=a.mana;p.magic=-.6f;
    }
    if(rangedWeapon&&!(a.flags&32)){
        bool bow=(a.traits&2)||(a.flags&128)||a.id==3540||a.id==4953;
        int ammo=bow?(s.qty[FireArrows]?FireArrows:Arrows):Ammo;
        if(!s.qty[ammo]){say(label(ammo));return;}
        if(a.id!=533||roll(2))consume(ammo);
        power+=ammo==Arrows?5:7;if(bow&&s.archery>0)power=power*6/5;
    }
    if(a.flags&32)consume(id);
    if(magic&&s.magicPower>0)power=power*6/5;
    if(a.crit&&roll(100)<a.crit)power*=2;
    float dx=p.cx,dy=p.cy+1.f;
    if(!manualAim)if(auto m=closest(21,true)){dx=m->x-p.x;dy=m->y-p.y+.4f;}
    if(melee){
        enemies([&](Mob& m){
            if((m.x-p.x)*p.face>=-1.6f&&dist(m.x,m.y)<sq(major(m)?6:4))hit(m,power);
        });
    }
    if(a.shot||!melee){
        int count=a.id==4956?5:a.id==3541||a.id==3540?4:a.id==3475?2:1;
        for(int j=0;j<count;j++){
            float spread=(j-(count-1)*.5f)*.055f;
            shoot(p.x,p.y-1.4f,dx-dy*spread,dy+dx*spread,power,melee?6:2,36);
        }
    }
    play(melee?sItem_1:magic?sItem_11:sItem_5);
}
