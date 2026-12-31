const char* output;
FILE *film;
FILE* file(const char* name){
    char path[512];snprintf(path,sizeof path,"%s/%s",output,name);
    FILE* f=fopen(path,"wb");assert(f);return f;
}
void snap(const char* name){
    draw();char path[128];snprintf(path,sizeof path,"%s.rgb",name);
    FILE* f=file(path);auto n=fwrite(screen,1,sizeof screen,f);assert(n==sizeof screen);fclose(f);
}
void frames(int n,unsigned k=0){
    while(n--){tick(k,.04f);if(film)fwrite(screen,1,sizeof screen,film);}
}
void hit(unsigned k){frames(1,k);frames(9);}
void tool(int i){typeKey(i+1);hit(0);}
void finish(){
    for(int k=0;k<200&&page==Scene;k++)hit(Start);
    assert(page!=Scene);
}
void islandRewards(){
    for(int j=20;j<65;j++){
        if(j==52){
            load(48,77,40);s.dir=0;hit(Start);hit(Start);assert(has(House));
            load(41,22,18);hit(Start);hit(Start);assert(has(Resort)&&ch.spent==51);
        }
        if(j==61){
            bag(Stone)=20;load(45,21,46);s.dir=2;hit(Start);hit(Start);finish();
            assert(has(Lab)&&!bag(Stone));
        }
        auto p=walnuts[j];load(p.z,p.x,p.y);s.dir=0;hit(Start);assert(bit(ch.nuts,j)&&ch.total==j+18);
    }
    bag(128)=1;load(42,16,27);s.dir=2;hit(Start);hit(Start);assert(has(Bananas)&&ch.total==85);
    for(int z:{44,51}){
        load(z,z==44?20:6,z==44?28:6);hit(Start);assert(page==Puzzle);
        for(int r=0;r<3;r++){
            age=4;
            for(int j=0;j<3+r;j++){typeKey(1+pattern[j]);hit(0);}
        }
        assert(page==Play);
    }
    assert(has(Shrine|Crystal)&&ch.total==95);
    assert(gateStory(46,5,5));finish();hit(Start);assert(page==Puzzle);
    menu=22;hit(Start);menu=18;hit(Start);assert(has(Survey)&&ch.total==100);
    load(48,20,23);s.dir=2;hit(Start);finish();assert(s.zone==53&&seen(10040609));
    load(55,16,11);hit(Start);assert(page==Puzzle);
    for(int i=0;i<3;i++){anim=90.f/95-.04f;hit(Start);}
    assert(has(Pirates)&&ch.total==105);
    load(41,21,39);s.dir=1;tool(Rod);
    for(int i=0;i<6;i++){
        frames(9);hit(Hand);assert(page==Fishing);
        for(int j=0;j<500&&page==Fishing;j++)tick(hook+.25f*speed>fishPos?Hand:0,.04f);
    }
    assert(ch.fish==5&&ch.total==110);
    int seeds[]={8,12,4,0,0,0};
    for(int j=0;j<6;j++){
        load(48,78+j,43);s.dir=0;s.seed=seeds[j];ch.seed=j==5;
        bag(seedID())=1;tool(Hoe);hit(Hand);tool(Seeds);hit(Hand);assert(!bag(seedID()));
    }
    s.sprinklers=1;
    for(int i=0;i<14;i++)morning();
    load(50,4,8);hit(Start);finish();
    for(int i=0;i<3;i++){hit(Start);finish();assert(ch.gourmet==i+1);}
    assert(ch.total==125);
    for(int i=0;i<6;i++){load(48,78+i,43);s.dir=0;hit(Hand);}
    assert(bag(129)==1&&ch.harvest==5&&ch.total==130&&available()==79);
    save();restore();assert(ch.total==130&&s.zone==48);
    load(3,95,51);s.dir=2;hit(Start);assert(s.zone==67);
    for(int i:{102,91,75,145})bag(i)=1;
    hit(Start);hit(Start);finish();assert(has(Theater)&&!bag(137));
    printf("Island: 65 pickups, all puzzles, Birdie, volcano, fishing, farming, Gourmand, 130 walnuts, resort, cinema OK\n");
}
void campaign(){
    memset(mock,0,sizeof mock);memset(bookMock,0,sizeof bookMock);s.seq=0;newGame();
    s.sig=legacy;s.money=731;s.seq=1;s.check=hash(s);memcpy(mock[1],&s,sizeof s);
    restore();assert(hasSave&&seen(112)&&s.money==731);
    ch.total=7;save();ch.total=14;save();bookMock[s.seq&1][45]^=7;restore();assert(ch.total==7&&s.money==731);
    newGame();s.time=600;s.day=5;
    load(14,4,4);s.dir=2;hit(Start);assert(s.zone==14);
    load(2,43,23);hit(Right);assert(page==Scene&&eventIDs[sceneIndex]==611439);finish();
    load(10,31,21);hit(Start);finish();assert(seen(80008));load(28,9,18);assert(trigger());finish();assert(seen(112));
    load(10,31,21);hit(Start);assert(page==Bundle);
    for(int j=0;j<6;j++){for(int k:needs[j])bag(k)=1;menu=j;donate();}
    load(3,52,21);assert(trigger());finish();assert(seen(191393));
    load(14,4,4);s.dir=2;hit(Start);assert(s.zone==40&&page==Scene);finish();assert(seen(9348571));
    hit(Start);assert(page==Project);hit(Start);assert(!ch.boat);
    bag(103)=200;bag(104)=bag(105)=5;
    hit(Start);hit(Brake);hit(Start);hit(Brake);hit(Start);assert(ch.boat==7&&!bag(103)&&!bag(104)&&!bag(105));
    restore();assert(ch.boat==7&&s.zone==40);load(s.zone,s.x,s.y);hit(Start);hit(Start);finish();
    assert(page==Voyage);hit(Start);assert(s.zone==41);
    assert(gateStory(48,105,41)&&s.zone==41);
    load(41,21,32);hit(Start);assert(ch.total==1);hit(Start);assert(ch.total==1);
    load(42,22,10);s.dir=2;hit(Start);assert(s.zone==43);finish();hit(Start);hit(Start);assert(ch.parrot&&available()==0);
    for(int j=1;j<20;j++){
        auto p=walnuts[j];load(p.z,p.x,p.y);s.dir=0;hit(Start);assert(ch.total==j+1);
    }
    load(43,7,9);assert(trigger());finish();assert(seen(1039573));
    for(int i=0;i<2;i++){s.day++;hit(Start);finish();}
    assert(bond(29)==20);s.day=10;s.time=600;
    load(41,0,11);hit(Left);assert(page==Project&&projectID==2);hit(Start);hit(Left);
    assert(s.zone==48);finish();assert(seen(6497423));
    load(48,18,59);hit(Start);finish();assert(ch.birdie==1);
    load(23,8,16);hit(Start);assert(ch.birdie==2);
    load(15,11,18);hit(Start);assert(ch.birdie==3);
    load(64,5,6);hit(Start);finish();hit(Start);assert(ch.birdie==4);
    load(3,55,65);hit(Start);assert(ch.birdie==5);
    load(28,8,18);hit(Start);assert(ch.birdie==6);
    load(14,5,4);s.dir=0;hit(Start);assert(ch.birdie==7);
    load(48,18,59);hit(Start);
    finish();assert(ch.birdie==8&&done(130)&&ch.total==25);
    bond(29)=40;load(45,40,26);assert(trigger());finish();assert(seen(6497421));
    bond(29)=60;load(41,21,39);assert(trigger());finish();assert(seen(6497428));
    bond(29)=90;load(7,16,8);assert(trigger());finish();assert(seen(8959199));
    load(45,40,21);hit(Gas);assert(s.zone==72);
    bool cooled=false;
    for(int j=0;j<4096&&!cooled;j++)if(pass(j%64,j/64)&&tile(j%64,j/64+1)&0x8000){
        s.x=j%64;s.y=j/64;s.dir=0;hit(Hand);assert(ch.count==1&&s.water==39&&pass(s.x,s.y+1));
        save();restore();load(s.zone,s.x,s.y);assert(pass(s.x,s.y+1));cooled=true;
    }
    assert(cooled);
    for(int j=0;j<10;j++){auto g=gates[area.first];assert(s.zone==72+j&&warp(g.x,g.y,false));}
    assert(s.zone==56&&bag(126)==20&&ch.total==37);load(56,22,24);hit(Start);hit(Start);assert(has(Forge));
    load(48,20,23);s.dir=2;hit(Start);assert(s.zone==48);islandRewards();
    load(33,54,36);assert(trigger());finish();assert(ch.witch==1);
    load(58,31,16);hit(Start);finish();assert(ch.witch==2);
    load(59,31,5);hit(Start);assert(ch.witch==3);
    load(60,20,25);hit(Start);finish();bag(122)=1;hit(Start);hit(Start);assert(ch.witch==4);
    load(61,4,10);hit(Start);assert(ch.witch==5);load(28,9,18);assert(trigger());finish();assert(has(Magic));
    load(33,24,36);s.dir=2;hit(Start);assert(s.zone==33);
    s.deep=120;s.harvest=160;s.kills=30;s.fish=25;s.animals=3;s.money=20000;s.day=224;
    morning();finish();assert(ch.candles==3);bond(27)=90;bag(69)=1;
    load(0,8,8);hit(Start);hit(Start);finish();assert(ch.candles==4&&!bag(69));
    assert(perfect());load(33,24,36);s.dir=2;hit(Start);assert(s.zone==62);
    load(62,10,16);hit(Start);finish();restore();assert(has(Master)&&s.zone==62);
    newGame();s.money=150000;load(32,21,26);hit(Start);hit(Start);assert(ch.joja);hit(Start);
    for(int i=0;i<5;i++){menu=i;hit(Start);}assert(restored());load(3,95,51);assert(trigger());finish();assert(seen(502261)&&!seen(191393));
    newGame();s.style=4;person=1;bond(1)=100;s.money=5000;enter(Dialog);hit(NextWeapon);hit(Start);finish();
    assert(ch.spouse==2&&!married(1)&&s.money==0);morning();morning();morning();
    assert(page==Scene&&s.zone==3);finish();assert(married(1)&&s.zone==0);s.style=0;
    s.money=5000;scene(3917587);finish();assert(answer(60007)&&!s.money);
    save();restore();assert(married(1)&&answer(60007));
    scene(44);finish();assert(answer(76)&&answer(20));
    beginScene(eventIndex(44),eventAt(eventIndex(44)).pc,3,true);
    while(page==Scene){if(optionCount)hit(Right);hit(Start);}
    assert(!answer(77)&&!answer(8820));
    for(int i=0;i<eventTotal;i++){
        beginScene(i,eventAt(i).pc,3,true);
        for(int j=0;j<300&&page==Scene;j++){storyControls(Start,0,0);assert(!failed);}
        assert(page==Book);
    }
    printf("Campaign: %d event entries, two town paths, boat, Leo, Birdie, volcano, island farming, witch, summit, v1 and interrupted save OK\n",eventTotal);
}
void test(){
    tick(0,.04f);hit(Start);assert(page==Title);
    hit(Start);hit(Start);hit(Start);
    assert(page==Scene);finish();assert(seen(60367)&&page==Play&&s.money==500&&s.inventory[31]==15);
    hit(Brake);assert(s.y==17);hit(Hand);tool(Seeds);hit(Hand);tool(Can);hit(Hand);
    auto p=findPlot(80*18+64);assert(p&&p->crop()==0&&p->wet());
    for(int j=0;j<4;j++){
        load(1,7,7);hit(Start);assert(page==Sleep);hit(Left);hit(Start);assert(page==Report);
        hit(Start);assert(page==Play&&s.day==j+2);load(0,64,17);
        if(j!=3&&!p->wet())hit(Hand);
    }
    hit(Start);assert(s.inventory[0]==1&&s.harvest==1);
    load(0,71,17);hit(Start);assert(page==Ship);hit(Start);hit(Pause);assert(s.shipped==35);
    morning();assert(s.money==635&&done(6));complete(6);assert(s.money==635);
    load(4,5,19);hit(Start);assert(page==Store);hit(Start);hit(Pause);assert(s.money==615&&s.inventory[31]==15);
    save();s.money=100;save();mock[s.seq&1][20]^=3;restore();assert(s.money==615);
    for(int c=0;c<31;c++){
        s.day=1+28*__builtin_ctz(crops[c].season);
        s.plots[0].set(1300,c,0,true);
        for(int j=0;j<mature(c);j++){s.plots[0].p[2]|=128;morning();}
        assert(phase(s.plots[0])==crops[c].count);
    }
    newGame();s.day=112;morning();assert(year()==2&&date()==1&&season()==0);
    for(int j=0;j<40;j++){
        load(j,3,7);assert(!failed);
        if(j==9)continue;
        for(int k=0;k<area.count;k++){
            auto g=gates[area.first+k];assert(g.zone<82);
        }
        draw();
    }
    for(int i=1;i<=120;i++){mine(i);assert(pass(s.x,s.y));draw();}
    newGame();load(0,79,17);hit(Right);assert(s.zone==2);load(2,43,23);hit(Right);assert(s.zone==3);
    load(3,43,57);hit(Gas);assert(s.zone==4);hit(Brake);assert(s.zone==3);
    load(7,54,5);hit(Gas);assert(s.zone==8);finish();load(8,23,10);hit(Start);assert(s.zone==9);
    for(int j=0;j<numField&&ladderX<0;j++){
        auto& t=field[j];
        for(int d=0;d<4;d++){
            int x=t.x-vx[d],y=t.y-vy[d];if(!pass(x,y)||thing(x,y))continue;
            s.x=x;s.y=y;s.dir=d;while(t.hp&&s.energy>=2&&s.zone==9&&page==Play)hit(Hand);
            break;
        }
    }
    assert(ladderX>=0&&s.zone==9);hit(Start);assert(s.level==2);
    newGame();load(0,72,27);s.dir=0;tool(Rod);hit(Hand);assert(page==Fishing);
    for(int i=0;i<500&&page==Fishing;i++)tick(hook+.25f*speed>fishPos?Hand:0,.04f);
    assert(s.fish==1);
    s.inventory[Wood]=200;s.inventory[Stone]=100;s.money=15000;
    startShop(12);trade();menu=1;trade();startShop(13);trade();menu=1;trade();morning();
    assert(s.animals==3&&s.produce==3);
    load(38,4,6);hit(Start);load(39,7,10);hit(Start);assert(s.inventory[Egg]&&s.inventory[Milk]);
    for(int j=0;j<6;j++){for(int k:needs[j])s.inventory[k]=1;menu=j;donate();}
    assert(page==Victory&&s.zone==11&&s.bundles==63);
    for(int j=0;j<4;j++){
        newGame();s.time=600;s.day=28*j+eventDays[j];
        load(j==1?3:2,j==1?54:43,j==1?109:23);hit(j==1?Brake:Right);
        assert(page==Festival&&s.event==1&&numLocal>=25);hit(Start);
        if(!j){
            for(int i=0;i<5;i++){s.x=field[i].x;s.y=field[i].y;hit(Start);}
        }else if(j<3){
            s.inventory[j==1?8:19]=1;hit(TimeKey);hit(Use);hit(Start);
        }else{
            s.x=locals[0].x;s.y=locals[0].y;hit(Start);assert(page==Dialog);hit(Use);hit(Brake);hit(Start);
        }
        assert(s.won);hit(Reset);assert(s.zone==0&&s.time==1320);
    }
    printf("PC: %zu byte save, recovery, harvest, shipping, trade, 31 crops, year rollover, 40 locations, 120 mine floors, fishing, animals, club, 4 festivals OK\n",sizeof s);
}
void demo(){
    memset(mock,0,sizeof mock);s={};s.fx=4;s.volume=4;enter(Splash);anim=0;last=0;track=-1;bed={};effect={};
    film=file("preview.raw");wave=file("preview.pcm");
    frames(91);snap("title");hit(Start);frames(24);snap("create");hit(Start);frames(48);snap("letter");hit(Start);
    frames(36);snap("grandpa");hit(Pause);frames(39);snap("robin");hit(Pause);
    frames(50);snap("farm");hit(Brake);hit(Hand);tool(Seeds);hit(Hand);tool(Can);hit(Hand);frames(18);
    hit(Map);frames(32);snap("bag");hit(Pause);hit(CameraKey);frames(34);snap("map");hit(Pause);
    frames(43,Right);frames(10);snap("road");frames(24,Right);frames(7);snap("bus");
    s.time=600;load(3,31,58);frames(48,Right);frames(22);snap("town");load(3,39,59);hit(Start);assert(page==Dialog);frames(48);snap("talk");hit(Pause);
    load(4,6,26);frames(25,Gas);frames(20);snap("pierre");hit(Start);assert(page==Store);frames(16);snap("shop");hit(Brake);hit(Start);frames(20);hit(Pause);
    load(5,38,25);frames(36,Brake);frames(30);snap("beach");
    load(0,72,27);s.dir=0;tool(Rod);hit(Hand);frames(84);snap("fish");
    for(int i=0;i<280&&page==Fishing;i++)frames(1,hook+.25f*speed>fishPos?Hand:0);
    frames(30);
    for(int j=0;j<35;j++)s.plots[j].set((18+j/7)*80+61+j%7,j%8,mature(j%8),j%3!=0);
    s.day=19;s.dir=0;load(0,64,17);s.tool=Hoe;frames(53);snap("harvest");hit(Start);frames(20);
    load(1,7,7);frames(44);snap("home");hit(Start);frames(25);hit(Left);hit(Start);frames(37);snap("report");hit(Start);
    for(int i=1;i<=3;i++){
        s.day=1+i*28;
        for(int j=0;j<35;j++){int c=i==3?30:i==2?17+j%8:8+j%8;s.plots[j].set((18+j/7)*80+61+j%7,c,mature(c),true);}
        load(0,64,17);frames(50);snap(i==1?"summer":i==2?"fall":"winter");
    }
    for(int j=0;j<4;j++){
        s.day=j*28+eventDays[j];s.event=1;s.time=660;
        load(j==1?5:3,j==0?27:j==1?35:j==2?30:28,j==0?65:j==1?13:j==2?61:66);
        frames(29);snap(j==0?"egg":j==1?"luau":j==2?"fair":"star");frames(15);
    }
    s.event=0;
    s.day=9;load(7,15,28);frames(35,Gas);snap("mountain");frames(20);load(8,18,12);frames(24,Gas);frames(26);snap("mine");
    mine(1);frames(30,Brake);frames(17);snap("cave");tool(Sword);hit(Hand);hit(Hand);mine(41);frames(41);snap("frost");mine(81);frames(46);snap("lava");
    s.animals=s.owned=3;load(38,4,7);frames(46);snap("coop");load(39,10,9);frames(48);snap("barn");
    load(3,43,56);scene(611439);frames(44);snap("lewis");hit(Pause);
    load(10,32,20);frames(42);snap("club");hit(Start);frames(24);hit(Pause);
    load(28,9,18);scene(112);frames(40);snap("wizard");hit(Pause);
    load(10,32,20);hit(Start);frames(44);snap("bundle");hit(Pause);
    s.day=12;s.time=660;s.bundles=63;load(3,52,21);scene(191393);frames(45);snap("ceremony");hit(Pause);
    load(14,4,4);s.dir=2;hit(Start);frames(45);snap("willy");hit(Pause);
    hit(Start);frames(42);snap("repair");bag(103)=200;bag(104)=bag(105)=5;s.money=4200;
    hit(Start);hit(Brake);hit(Start);hit(Brake);hit(Start);frames(26);hit(Start);hit(Start);frames(35);hit(Start);
    frames(47);snap("voyage");frames(50);assert(s.zone==41);frames(38);snap("pier");
    frames(32,Gas);frames(18);snap("island");hit(Start);hit(CameraKey);frames(43);snap("islandmap");hit(Pause);
    load(42,22,29);frames(30,Gas);frames(23);snap("jungle");
    load(43,7,9);ch.parrot=1;ch.total=15;frames(28);snap("hut");scene(1039573);frames(46);snap("leo");
    for(int j=0;j<20&&page==Scene&&!optionCount;j++)hit(Start);
    assert(optionCount);frames(32);snap("choice");hit(Right);hit(Start);frames(28);hit(Pause);
    ch.flags|=West|House|Resort;ch.total=75;ch.spent=51;
    load(41,21,24);frames(35,Right);frames(28);snap("resort");
    load(48,77,41);frames(38);snap("bungalow");hit(CameraKey);hit(Right);frames(25);snap("walnuts");hit(Pause);
    load(48,18,59);hit(Start);frames(49);snap("birdie");hit(Pause);
    load(45,40,29);frames(29,Gas);frames(23);snap("north");
    load(72,30,39);s.tool=Can;frames(46);snap("volcano");
    load(56,22,25);frames(45);snap("forge");load(53,7,6);ch.total=100;scene(10040609);frames(52);snap("qi");hit(Pause);
    load(60,20,24);frames(32);snap("swamp");load(63,8,8);frames(42);snap("desert");
    load(0,64,16);hit(NextWeapon);frames(36);snap("journal");hit(Right);frames(24);snap("quests");hit(Right);frames(24);snap("mail");hit(Pause);
    s.day=116;ch.spouse=1;ch.married=117;morning();frames(50);snap("wedding");hit(Pause);
    s.day=224;s.deep=120;s.harvest=160;s.fish=25;s.kills=30;s.money=10000;s.animals=3;
    morning();frames(36);snap("evaluation");hit(Pause);
    load(62,10,16);frames(42);snap("summit");hit(Start);frames(47);snap("ending");hit(Pause);
    load(0,64,16);s.time=1240;frames(52);snap("night");hit(Pause);frames(26);snap("pause");
    fclose(film);fclose(wave);wave=film=nullptr;
}
int main(int argc,char** argv){
    assert(argc==2);output=argv[1];test();campaign();demo();
}
