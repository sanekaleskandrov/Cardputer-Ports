const char* out;
void snap(const char* name){
    draw();assert(!fault);
    char path[512];snprintf(path,sizeof path,"%s/%s.rgb",out,name);
    auto fp=fopen(path,"wb");assert(fp&&fwrite(screen,1,sizeof screen,fp)==sizeof screen);fclose(fp);
}
void press(unsigned key){tick(key,.05f);tick(0,.05f);}
void digit(int n){assert(typeKey(n?n:10));tick(0,.05f);}
void waitFrames(int n,unsigned keys=0){for(int i=0;i<n;i++)tick(keys,.05f);}
void clip(int n,int key){
    static int idx;
    for(int i=0;i<n;i++){
        tick(key,.08f);char name[24];snprintf(name,sizeof name,"walk%03d",idx++);snap(name);
    }
}
void startTest(){
    tick(0,.05f);assert(page==Title);snap("title");
    press(Start);assert(page==Slots);press(Start);assert(page==Create);snap("create");
    press(Start);waitFrames(10);
    printf("Spawn: page %d hp %d ground %d pos %.3f %.3f\n",page,s.hp,p.ground,p.x,p.y);
    assert(page==Play&&s.hp==100&&p.ground&&tx()==2099&&ty()==224);
    snap("spawn");clip(6,0);digit(3);clip(15,Action);clip(3,0);
    assert(s.qty[Wood]>=10&&tile(2099,224)==Air);press(Collect);assert(page==Craft&&recipes[order[menu]].result.id==36);
    snap("craft");clip(8,0);press(Start);assert(s.qty[Work]==1);press(Pause);
    press(Map);assert(page==Pack);snap("pack");press(Pause);
    int k=0;while(k<10&&s.bar[k]!=Work)k++;assert(k<10);digit((k+1)%10);
    clip(4,Action);clip(6,0);assert(tile(2101,224)==Bench);
    press(AimKey);clip(15,Right);clip(7,Right|Hand);clip(17,Right);clip(10,0);snap("cabin");
    assert(tx()>2109);press(Duck);press(Action);assert(page==Atlas&&menu==1);
    press(Left);snap("map");press(Duck);assert(page==Play);
    puts("Keyboard: create, chop, craft, place, move, jump and map OK");
}
void storageTest(){
    change(2075,204,Torch);grant(Gel,6);assert(saveGame());u32 old=s.seq;
    change(2075,204,Timber);grant(Gel,5);
    for(int i=0;i<42;i++)change(i*CW+1,275,Platform);
    assert(tile(2075,204)==Timber);
    failWrite=((old+1)&1)*16;assert(!saveGame()&&fault);
    fault=false;failWrite=-1;beginWorld(0,false);
    assert(s.seq==old&&s.qty[Gel]==6&&tile(2075,204)==Torch&&tile(2101,224)==Bench);
    change(2075,204,Rock);assert(saveGame());beginWorld(0,false);assert(tile(2075,204)==Rock);
    mock[16*(s.seq&1)+2].data[100]^=1;beginWorld(0,false);
    assert(s.seq==old&&tile(2075,204)==Torch);
    puts("Save: eviction, interrupted commit and corrupt metadata fallback OK");
}
void balanceTest(){
    p.grace=0;s.coins=1200;hurt(40,0);assert(s.hp==60);
    grant(Heal,2);press(Reload);assert(s.hp==100&&s.qty[Heal]==1);
    p.grace=0;hurt(60,0);press(Reload);assert(s.hp==40);
    p.grace=0;hurt(40,0);assert(page==Dead&&s.coins==600);snap("death");
    waitFrames(205);assert(page==Play&&s.hp==50&&tx()==2099);
    puts("Damage, potion cooldown, death, coin loss and respawn OK");
    int x=tx()+1,y=ty()+1;int old=s.qty[Soil];mine(x,y,CopperPick);
    assert(tile(x,y)==Air&&s.qty[Soil]==old+1);
    grant(Hearts);assert(useItem(Hearts)&&s.maxhp==120);
    grant(Vault);assert(newBox(x,y));change(x,y,Chest);openChest(x,y);
    assert(page==Stash);int n=s.qty[Gel];transfer(Gel);assert(!s.qty[Gel]);phase=1;menu=0;transfer(0);
    assert(s.qty[Gel]==n);enter(Play);
    u16 b[26];int count=0;
    for(int i=0;i<174;i++){
        assert(readAt(world,5040512+52*i,b,52));int cx=b[0],cy=b[1];
        assert(tile(cx,cy)==Chest);openChest(cx,cy);assert(tile(cx,cy)==Air);count++;
    }
    printf("Mining, life upgrades, deposit, withdrawal and %d imported chests OK\n",count);
}
void fights(){
    worldSeed=7283;beginWorld(1,true);
    s.time=21;waitFrames(7);s.en=1;
    for(int id:{GoldHelm,GoldMail,GoldLegs}){grant(id);equip(id);}
    grant(DemonBow);grant(FireArrows,600);grant(Eye);grant(Potions,3);
    for(int i=0;i<15;i++){grant(Hearts);assert(useItem(Hearts));}
    bind(DemonBow,0);assert(useItem(Eye));
    for(int i=0;i<1800&&page==Play;i++){
        unsigned key=Action;
        if((boss.x-p.x)*p.face<0)key|=boss.x>p.x?Right:Left;
        if(s.hp<250&&!s.potion)key|=Reload;
        tick(key,.05f);
        if(i==63)snap("fight");
        if(i<110&&i%2==0){
            char name[24];snprintf(name,sizeof name,"battle%03d",i/2);snap(name);
        }
    }
    printf("Eye via normal attack: hp %d, arrows used %d, player hp %d\n",boss.hp,600-s.qty[FireArrows],s.hp);
    assert(page==Victory&&!boss.hp&&s.hp);press(Start);
    for(int k=0;k<7;k++){
        s.hp=s.maxhp=400;p.grace=0;clearFight();summon(k);
        for(int i=0;i<48;i++)simulate(0,0,.05f);
        assert(boss.hp>0);
        if(k==1)snap("eye");if(k==6)snap("twins");
        while(boss.hp)hit(boss,65);
        while(twin.hp)hit(twin,65);
        assert(page==Victory&&(s.bosses&(1<<k)));enter(Play);
    }
    puts("Seven boss encounters: spawn, AI, damage and victory flags OK");
    enter(Journal);snap("journal");enter(Play);
    beginWorld(0,false);assert(!s.seed&&s.bosses==0);beginWorld(1,false);assert(s.seed==7283&&s.bosses==127);
}
void migrationTest(){
    auto fp=fopen("legacy.dat","rb");assert(fp);Sector sec;
    mock.clear();
    while(fread(&sec,sizeof sec,1,fp)==1)mock[sec.index]=sec;
    fclose(fp);beginWorld(0,false);
    auto validate=[](){
        assert(!fault&&s.seed==96321&&s.hp==143&&s.maxhp==320&&s.qty[ManaFlower]==1&&s.qty[Wood]==503);
        assert(s.houseX[0]==910&&s.houseY[0]==220&&s.looted[21]==17&&s.seen[883]==53);
        assert(s.bosses==63&&s.progress==63&&s.skin==94.5f&&s.boxes[17].id[11]==IronMail&&s.boxes[17].qty[11]==4);
        assert(tile(1039,251)==Torch);
    };
    validate();failWrite=0;assert(!saveGame());failWrite=-1;fault=false;
    beginWorld(0,false);validate();assert(saveGame());beginWorld(0,false);validate();
    puts("0.1.0 serializer fixture, interrupted upgrade, retry and 0.2.0 reload OK");
}
void recipeTest(){
    worldSeed=871;beginWorld(2,true);s.en=0;
    assert(typeKey(20));tick(0,.05f);assert(page==Book);
    for(int n:{4,9,5,6})digit(n);
    assert(bookID==4956&&definition(4956).attack==190);snap("zenith");
    press(Action);assert(page==Workshop&&matchCount==1&&selectedFormula.n==10);
    snap("recipe");press(Use);assert(page==Book&&bookID==757);
    workshop(3);assert(matchCount==3591);
    for(int i=1;i<=LastItem;i++){auto& a=definition(i);assert(i==a.id&&*a.name[0]&&*a.name[1]);}
    catalogue(533);press(Map);assert(page==Details&&description[0][0]);snap("details");press(Pause);
    press(CameraKey);digit(3);digit(9);digit(6);assert(page==Bestiary&&creature==396);snap("bestiary");
    for(int i:{757,3063,3065,2880,1826,3018,65,1123,989})assert(give(i));
    workshop(1,4956);makeSelected();assert(!owned(4956)&&owned(757));
    int x=tx()+2,y=ty();assert(putObject(x,y,525,false));workshop(1,4956);
    makeSelected();assert(owned(4956)==1&&!owned(757)&&!owned(3507));makeSelected();assert(owned(4956)==1);
    give(530,3);putObject(x+1,y,538,false);change(x+3,y,Door);
    for(int i=1;i<=3;i++)wireTool(x+i,y,false);
    pulse(x+1,y);assert(tile(x+3,y)==OpenDoor&&!owned(530));
    assert(saveGame());beginWorld(2,false);
    assert(owned(4956)&&objectAt(x,y)->item==525&&wireAt(x+2,y)>=0);
    assert(newBox(x+5,y));container=0;phase=0;transfer(slotOf(4956));assert(!owned(4956));
    give(3063);phase=1;menu=0;transfer(0);assert(owned(4956)&&owned(3063));
    puts("6195 records, 3591 formulae, book hotkey, 10-input craft, station checks, wiring and box bindings OK");
}
void campaignTest(){
    worldSeed=85;beginWorld(2,true);s.en=0;
    s.time=20;s.hp=s.maxhp=500;defeated(5);enter(Play);
    for(int x:{3420,3470,3520}){assert(tile(x,357)==Altar);mine(x,357,Pwn);}
    assert(s.altarCount==3&&tile(3050,730)==Temple);
    int ox[3]={},oy[3]={};
    for(int y=380;y<470;y++)for(int x=1800;x<1940;x++){
        int key=advancedOre(x,y,tile(x,y));if(key>=364&&key<=366){ox[key-364]=x;oy[key-364]=y;}
    }
    for(int j=0;j<3;j++){
        assert(ox[j]);mine(ox[j],oy[j],CopperPick);assert(!owned(364+j));
        if(j)give(775+j);
        mine(ox[j],oy[j],j?slotOf(775+j):MoltenPick);assert(owned(364+j));
    }
    auto finish=[](int k){
        assert(boss.hp&&boss.type==k);
        for(int i=0;i<48;i++)updateBoss(boss,.05f);
        assert(boss.hp);while(boss.hp)hit(boss,260);while(twin.hp)hit(twin,260);
        assert(hasBoss(k)&&page==(k==17?Ending:Victory));if(k==17)snap("ending");
        enter(Play);clearFight();s.hp=s.maxhp;
    };
    give(556);s.time=12;assert(!useItem(slotOf(556))&&owned(556));s.time=21;
    for(int key:{544,556,557}){
        if(!owned(key))give(key);
        assert(useItem(slotOf(key)));finish(key==544?6:key==556?8:9);
    }
    assert(mechanical());bool found=false;
    for(int y=370;y<=560&&!found;y++)for(int x=2820;x<3100;x++)if(bulb(x,y)){
        p.x=x+.5f;p.y=y;p.cx=0;p.cy=1;found=true;break;
    }
    assert(found&&campaignInteraction());finish(10);
    p.x=3142;p.y=728;assert(useItem(slotOf(1293)));finish(11);
    p.x=815;p.y=224;assert(campaignInteraction());finish(12);
    for(int i=0;i<4;i++){
        p.x=pillarX[i]+6;p.y=height(tx());campaignStep(.05f);assert(boss.type==13+i&&boss.phase==12);
        hit(boss,250);assert(boss.hp==boss.life);if(!i)snap("pillar");
        for(int j=0;j<12;j++){spawn(21+i,p.x+3,p.y);hit(mobs[0],5000);}
        assert(!boss.phase);finish(13+i);
    }
    assert(s.lunarTime==60);assert(saveGame());beginWorld(2,false);campaignStep(59);assert(!boss.hp);
    campaignStep(1);snap("moon");finish(17);assert(owned(3460)&&owned(3549));
    s.time=20;enter(Journal,16);snap("latejournal");enter(Play);
    for(int k=18;k<BossCount;k++){summon(k);finish(k);}
    for(int i=1;i<=7;i++){
        s.time=i==3?12:21;s.wave=i;s.eventTime=200;s.killed=20;campaignStep(1);assert(!s.wave);
        if(boss.hp)finish(boss.type);
    }
    assert(owned(1570)&&owned(398)&&owned(2584));
    puts("Altar ores, 3 mechanical summons, bulb, temple, cultist, 4 shields, countdown/save, Moon Lord, 9 side bosses and 7 wave completions OK");
}
void lunarFight(){
    worldSeed=250;beginWorld(2,true);s.hp=s.maxhp=500;s.en=0;s.time=20;
    for(int x=2075;x<2126;x++){
        for(int y=191;y<224;y++)change(x,y,Air);
        change(x,224,Timber);
    }
    assert(putObject(2102,223,3549,false));give(3456,18);
    workshop(1,3540);makeSelected();assert(owned(3540));
    for(int i:{2199,2201,2202,493,491,54,49,397}){assert(give(i));equip(slotOf(i));}
    for(int i:{289,292,303}){assert(give(i));assert(useItem(slotOf(i)));}
    grant(FireArrows,2000);give(499,8);
    bind(slotOf(3540),0);enter(Play);summon(17);
    bool up=true;int potions=0;
    for(int i=0;i<6000&&page==Play;i++){
        if(p.y<208)up=false;
        if(p.ground)up=true;
        unsigned keys=Action|(up?Hand:0);
        if(s.hp<=350&&!s.potion&&owned(499)){keys|=Reload;potions++;}
        tick(keys,.05f);
        if(i%3==0&&i<180){
            char name[24];snprintf(name,sizeof name,"lunar%03d",i/3);snap(name);
        }
    }
    printf("Moon Lord via Phantasm: boss hp %d, player hp %d, arrows %d, potions %d\n",
        boss.hp,s.hp,2000-s.qty[FireArrows],potions);
    assert(page==Ending&&hasBoss(17)&&s.hp&&!boss.hp);
}
int main(int argc,char** argv){
    assert(argc==2);out=argv[1];setbuf(stdout,nullptr);
    printf("State %zu bytes %d sectors. %d items %d quick recipes\n",sizeof s,statePages,LastItem,recipeTotal);
    startTest();storageTest();balanceTest();fights();
    worldSeed=137;beginWorld(2,true);
    for(int i=0;i<Chunks;i++){
        auto& q=region(i);for(auto a:q.data)assert((a&63)<=HellForge);
    }
    assert(!fault);toast=0;
    for(int i=0;i<10;i++){
        int xs[]={1930,1255,2500,3110,3600,138,1780,736,2000,320};
        p.x=xs[i]+.5f;p.y=i<6?height(xs[i]):i==8?1090:i==9?94:430;
        char name[16];snprintf(name,sizeof name,"zone%d",i);snap(name);
    }
    puts("All 11250 generated regions and three independent worlds OK");
    beginWorld(2,false);waitFrames(10);digit(3);waitFrames(20,Action);digit(2);
    float start=p.y;waitFrames(120,Brake|Action);
    printf("Keyboard shaft depth %.2f tiles\n",p.y-start);assert(p.y-start>3);
    change(tx()+3,ty(),Rock);change(tx()+3,ty()-1,Lava);change(tx()+3,ty()-2,Water);flow();
    assert(tile(tx()+3,ty()-1)==Obsidian);
    migrationTest();recipeTest();campaignTest();lunarFight();
    return 0;
}
