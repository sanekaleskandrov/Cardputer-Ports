#ifdef NDEBUG
#error Host tests require active assertions
#endif
void capture(const char* label){
    char path[1024];
    snprintf(path,sizeof path,"%s/opencode/br3d-host/%s.rgb",getenv("TEMP"),label);
    FILE* f=fopen(path,"wb"); assert(f);
    for(auto& row:screen) for(auto pixel:row){
        u16 c=flip(pixel);fwrite(&c,sizeof c,1,f);
    }
    fclose(f);
}
void press(unsigned key){
    tick(key,.016f);tick(0,.016f);
}
void viewShot(const char* label){
    for(int i=0;i<5;i++)tick(0,.1f);
    assert(world::faces>0);
    printf("%s: %u visible triangles\n",label,world::faces);
    capture(label);
}
void sample(State phase,float time,const char* label){
    state=phase;age=time;world::active=-1;render();
    assert(!error && world::faces>0);
    capture(label);
}
void showcase(){
    char path[1024];
    snprintf(path,sizeof path,"%s/opencode/br3d-host/preview.raw",getenv("TEMP"));
    FILE* f=fopen(path,"wb");assert(f);
    auto play=[&](State phase,float duration,bool record=true,float offset=0.f){
        if(!offset)enter(phase,duration);
        unsigned changed=0,previousHash=0;
        for(int i=0;i<duration*12.5f;i++){
            age=offset+i*.08f;timer=duration+offset-age;frameDt=.08f;clockTime+=frameDt;
            if(phase==Signed)punched=std::clamp(int((age-.08f)/.17f),0,int(strlen(name)));
            render();postProcess();assert(!error);
            unsigned hash=1;
            for(auto& row:screen){
                u16 line[240];
                for(int x=0;x<240;x++){line[x]=flip(row[x]);hash=hash*31+line[x];}
                if(record)assert(fwrite(line,2,240,f)==240);
            }
            if(i && hash!=previousHash)changed++;
            previousHash=hash;
        }
        if(phase==Walk || phase==Door || phase==Raise || phase==Loading)
            assert(changed>duration*7);
    };
    game=Match{};game.reload(art.campaign,true);
    actor=0;target=1;inspect=inspectHealth=false;strcpy(name,"ASK");
    focus=0;play(Title,2);play(Settings,1.2f);play(Video,2);play(Bath,.8f);play(Walk,4.32f);play(Lobby,1.2f);play(Door,5.5f);
    memset(name,0,sizeof name);play(Sign,motion::waiver.duration);
    for(char c:{'A','S','K'}){machineType(c);play(Sign,.4f,true,motion::waiver.duration);}
    machineKey=7;play(Signed,printTime()+motion::putAway.duration);counterEvent=StartRound;play(Counter,5.55f);
    play(Deal,1.1f);play(Loading,2.88f);
    play(Human,.8f);play(Raise,shotClip(false).duration);
    liveShot=false;cutBarrel=false;cutShot=false;
    play(Result,shotClip(true).duration);
    actor=1;target=0;play(Think,.8f);play(Raise,shotClip(false).duration);play(Result,shotClip(true).duration);
    actor=0;target=1;shown=Saw;game.saw=true;play(ShowItem,itemClip().duration);
    play(Revival,3.47f);
    fclose(f);
    game.saw=false;
    for(actor=0;actor<2;actor++){
        for(int it=1;it<=9;it++){
            shown=Item(it);play(ShowItem,itemClip().duration+.55f,false);
        }
        target=actor;play(Raise,shotClip(false).duration,false);
        play(Result,shotClip(true).duration,false);play(Release,1.4f,false);
    }
    actor=0;play(Unhook,.8f,false);play(Pass,3,false);
}
void checkAudio(){
    music=false;
    audioStart(65);cue(64);
    audio();
    assert(soundAt==offsets[65]+1024 && cueAt==offsets[64]+1024);
    auto& m=world::mix;
    bool overlap=false;
    for(int i=0;i<1024;i++){
        overlap|=m.effect[i] && m.cue[i];
        assert(m.block[2*i]==m.block[2*i+1]);
        assert(m.block[2*i]==m.effect[i]*120+m.cue[i]*105);
    }
    assert(overlap);
    muted=true;audio();assert(soundAt==soundEnd && cueAt==cueEnd);
    muted=false;music=true;
    state=Title;
    FILE* file=fopen(DATA_DIR "M7.PCM","rb");assert(file);
    int8_t expected[1024];
    bool audible=false;
    for(int j=0;j<20;j++){
        audio();
        assert(fread(expected,1,1024,file)==1024);
        for(int i=0;i<1024;i++){
            assert(m.block[2*i]==expected[i]*43);
            audible|=expected[i]!=0;
        }
    }
    fclose(file);assert(audible);
}
void checkItems(){
    Profile test{};
    memcpy(test.magic,"BR-ADV-SAVE1",12);
    test.serial=1;test.slot=1;test.checkpoint=2;test.checksum=crc(test);
    assert(valid(test,1) && !valid(test,0));
    test.checkpoint=3;assert(!valid(test,1));
    Match m;
    m.mode=Double;
    m.reload(art.campaign,true);
    m.count=3; m.live=2; m.shells=5; m.limit=4;
    m.p[0].hp=2;m.p[1].hp=4;
    auto apply=[&](Item it){m.p[0].bag[0]=it;assert(m.use(0,0,1));};
    apply(Glass);assert(m.infoLive && m.infoIndex==0);
    apply(Phone);assert(m.infoIndex>0 && m.infoIndex<3);
    apply(Smoke);assert(m.p[0].hp==3);
    apply(Beer);assert(m.infoLive && m.count==2 && m.live==1);
    apply(Invert);assert(m.shells==3 && m.live==2);
    apply(Cuffs);apply(Saw);
    assert(m.shoot(1) && m.p[1].hp==2 && m.turn==0 && !m.saw);
    assert(!m.legal(Cuffs,1));
    apply(Pills);assert(m.p[0].hp==2 || m.p[0].hp==4);
    m.p[1].bag[0]=Glass;
    apply(Adrenaline);assert(m.use(1,0,1) && m.p[1].bag[0]==Empty);
    m.mode=Classic;m.stage=2;m.reload(art.campaign,true);
    m.p[1].hp=3;m.shells=3;m.count=2;m.live=2;
    assert(m.shoot(1) && m.p[1].hp==1 && m.p[1].cut);
    assert(m.shoot(1) && m.survivors()==1);
    m.mode=Double;m.elapsed=300;m.score();assert(m.money==50000);
    m.score();assert(m.money==100000);
    m.count=3;m.live=1;m.shells=4;m.p[1].known=0;assert(m.knowledge()==-1);
    m.p[1].known=4;assert(m.knowledge()==0);
}
void simulate(){
    int total=0;
    for(int trial=0;trial<500;trial++){
        game=Match{};
        game.seed=trial+1;
        game.mode=Mode(trial%3);game.stage=trial/3%3;
        game.players=game.mode==Local?2+trial/9%3:2;
        deal(true);
        for(int step=0;step<1500;step++){
            if(state==Lose || state==Heaven || state==RoundWon || state==LocalWin || state==Case || state==DoubleOffer){
                assert(game.survivors()==1); ++total;break;
            }
            assert(game.count>=0 && game.count<=8 && game.live==__builtin_popcount(game.shells));
            for(int i=0;i<game.players;i++) assert(game.p[i].hp>=0 && game.p[i].hp<=game.limit);
            if(state==Human){
                if(game.random(2)) shoot(game.next(actor));
                else {
                    int i=game.random(8);
                    if(game.legal(game.p[actor].bag[i],other)) useItem(actor,i);
                    else shoot(actor);
                }
            }else update(Start,8);
        }
    }
    assert(total==500);
}
int main(){
    checkAudio();
    tick(0,.02f);assert(!error && state==Intro);age=3;tick(0,.01f);capture("splash");
    press(Start);assert(state==Title);viewShot("menu");
    press(Brake);press(Start);assert(state==Multiplayer);press(Right);assert(localPlayers==3);capture("local");
    press(PrevWeapon);press(Brake);press(Start);assert(state==Settings);capture("options");
    press(Start);assert(state==Video);press(Left);assert(prefs.volume==9);capture("video");
    press(Brake);press(Start);assert(!music);press(Start);press(PrevWeapon);
    press(Brake);press(Start);assert(state==Language);capture("languages");
    focus=0;press(Start);assert(!prefs.lang);capture("english");
    press(Start);focus=13;press(Start);assert(prefs.lang==13);
    press(Brake);press(Start);assert(state==Controller);capture("controller");
    press(Start);assert(state==Bindings);capture("bindings");press(Start);
    assert(rebinding && typeKey(31) && prefs.keys[1]==16 && boundKeys(1ULL<<31)==Gas);
    focus=9;press(Start);assert(!memcmp(prefs.keys,defaults,sizeof defaults));
    press(PrevWeapon);press(PrevWeapon);press(PrevWeapon);press(Brake);press(Start);
    assert(state==Credits);age=8.2f;tick(0,.01f);capture("credits");press(PrevWeapon);
    press(Brake);press(Start);assert(state==ExitGame);press(Start);assert(state==Title && !exitRequested);
    press(Brake);assert(focus==0);
    profileReady=true;save();assert(valid(profile,profile.slot));
    prefs.volume=1;loadProfile();assert(prefs.volume==9);profileReady=false;
    press(Start);assert(state==Bath);viewShot("bath");
    press(Action);assert(state==CheckPills);sample(CheckPills,2.6f,"pills");
    press(PrevWeapon);press(TimeKey);assert(state==CRT);sample(CRT,4.4f,"boot");
    press(Start);capture("crt");press(Right);capture("statistics");press(Start);
    sample(Revival,1.3f,"rescue");sample(Bath,0,"bathroom");
    press(Start);assert(state==Walk);sample(Walk,1.48f,"kick");
    press(Start);assert(state==Lobby);viewShot("lobby");
    press(Start);assert(state==Door);sample(Door,3.55f,"door");
    sample(Door,4.35f,"entry");press(Start);assert(state==Sign);
    sample(Sign,1.65f,"waiverPickup");sample(Sign,2.77f,"form");
    press(Hand);assert(!strcmp(name,"A"));
    press(Right);press(Hand);assert(!strcmp(name,"AB"));
    press(Right);press(Hand);assert(!strcmp(name,"A"));
    press(Left);press(Left);
    for(int i=0;i<5;i++)press(Brake);
    press(Left);press(Hand);assert(!strcmp(name,"AS"));
    press(Gas);press(Gas);press(Hand);assert(!strcmp(name,"ASK"));
    sample(Sign,3.8f,"typing");press(Gas);assert(keypad[machineKey]=='>');
    press(Hand);assert(state==Signed);
    for(int i=0;i<7;i++){
        tick(0,.1f);
        if(i==2){assert(punched==1);capture("punch");}
    }
    assert(punched==3);capture("printed");
    sample(Signed,printTime()+.45f,"closing");
    sample(Signed,printTime()+.92f,"signedPage");
    enter(Sign);
    strcpy(name,"GOD");press(Start);assert(state==BloodForm);
    sample(BloodForm,.9f,"rejected");press(Start);assert(!*name);
    press(Start);assert(state==Sign);
    press(Start);assert(state==Sign && !*name);
    for(char c:"DEALERX")if(c)machineType(c);
    assert(!strcmp(name,"DEALER"));
    assert(typeKey(13) && !strcmp(name,"DEALE"));
    assert(typeKey(18) && !strcmp(name,"DEALER"));
    press(Start);assert(state==BloodForm && !*name);press(Start);
    assert(state==Sign);
    assert(typeKey(30) && typeKey(31) && typeKey(37));
    press(Start);assert(state==Signed);press(Start);assert(state==Counter && counterEvent==StartRound);
    assert(!strcmp(profile.signature,"ASK") && !strcmp(playerName(0),"ASK"));
    sample(Counter,2.1f,"round1");sample(Counter,4.35f,"counterBoot");
    press(Start);assert(state==Deal && game.count==3 && game.live==1);viewShot("deal");
    press(Start);assert(state==Loading);sample(Loading,1.72f,"loading");
    press(Start);assert(state==Human);viewShot("table");
    press(Gas);viewShot("dealer");
    press(Brake);viewShot("health");press(Brake);
    press(Left);assert(target==actor);
    game.shells=2;press(Start);assert(state==Aim);viewShot("target");
    press(PrevWeapon);assert(state==Human && game.count==3);press(Start);press(Start);
    for(int i=0;i<55;i++) tick(0,.1f);
    assert(state==Human && game.turn==0 && game.count==2);
    game.stage=2;deal(true);assert(state==Counter);sample(Counter,2.1f,"round3");
    sample(Counter,5.15f,"six");press(Start);assert(state==Supply);sample(Supply,2.4f,"supply");
    for(int i=0;i<8 && state==Supply;i++)press(Start);
    assert(state==Withdraw);press(Start);assert(state==Defib);sample(Defib,5.25f,"console");
    sample(Defib,8.25f,"defib");press(Start);
    assert(state==Deal);press(Start);sample(Loading,.92f,"insert");press(Start);
    viewShot("full");press(Action);assert(state==Bag);viewShot("items");
    press(TimeKey);assert(zoomItem && state==Bag);
    auto inventory=game.p[actor];
    for(int id=1;id<=9;id++){
        game.p[actor].bag[slot]=Item(id);
        char file[24];snprintf(file,sizeof file,"detail-%d",id);
        sample(Bag,1.1f,file);
    }
    game.p[actor]=inventory;
    press(TimeKey);assert(!zoomItem);
    press(PrevWeapon);press(Start);press(Start);sample(Raise,2.1f,"aim");
    actor=1;target=0;sample(Raise,1.05f,"enemy");
    shown=Beer;sample(ShowItem,.54f,"aiBeer");
    actor=0;shown=Saw;sample(ShowItem,1.1f,"saw");
    shown=Beer;sample(ShowItem,.64f,"beer");
    shown=Glass;sample(ShowItem,2.95f,"glass");
    shown=Phone;game.infoIndex=1;sample(ShowItem,2.4f,"phone");
    shown=Invert;sample(ShowItem,1.05f,"inverter");
    shown=Smoke;sample(ShowItem,.38f,"smoke");
    shown=Pills;sample(ShowItem,.72f,"medicine");
    shown=Cuffs;sample(ShowItem,1.15f,"cuffs");
    shown=Adrenaline;sample(ShowItem,1.1f,"syringe");
    game.turn=actor=0;game.p[1].hp=3;game.shells=3;game.count=2;game.live=2;
    shoot(1);update(0,5);assert(state==Result && cutShot);
    update(0,5);assert(state==Counter && counterEvent==Damage && oldCharge==3);
    sample(Counter,.56f,"beforeCut");sample(Counter,.97f,"interference");sample(Counter,1.63f,"broken");
    press(Start);assert(state==Think);
    game.stage=1;deal(true);assert(state==Counter);sample(Counter,2.1f,"round2");
    sample(Counter,5.15f,"four");press(Start);
    game.p[0].hp=1;game.p[0].bag[0]=Smoke;enter(Human);inspectHealth=true;
    sample(Human,1.f,"lastCharge");inspectHealth=false;useItem(0,0);press(Start);
    assert(state==Counter && counterEvent==Healing && game.p[0].hp==2);
    sample(Counter,1.2f,"healed");press(Start);assert(state==Human);
    game.p[1].hp=4;game.shells=3;game.count=2;game.live=2;
    shoot(1);update(0,5);update(0,5);
    assert(state==Counter && !cutShot && oldCharge==4 && game.p[1].hp==3);
    sample(Counter,1.1f,"hit");press(Start);assert(state==Think);
    game.stage=2;deal(true);
    press(Reset);press(Start);assert(state==Continue);press(Start);
    assert(state==Counter);press(Start);
    assert(state==Supply && game.stage==2 && !strcmp(name,"ASK"));
    game.mode=Double;game.money=145000;game.stats.wins=2;
    sample(DoubleOffer,1.3f,"offer");
    caseBits=0;enter(Case);press(Left);press(Start);assert(state==Case);
    press(Right);sample(Case,7.6f,"case");press(Start);assert(state==OpenLid);
    sample(OpenLid,.6f,"cash");press(Start);assert(state==Drive);viewShot("car");
    press(Start);assert(state==Payout && profile.best==145000 && profile.checkpoint==3);
    capture("statement");
    press(Start);assert(state==Title);
    game.mode=Classic;game.stage=0;enter(Lose);game.p[0].cut=false;press(Start);
    assert(state==Revival);press(Start);assert(returning && state==Bath);
    press(Start);press(Start);press(Start);press(Start);assert(!returning && state==Counter);
    press(Start);assert(state==Deal);
    enter(Heaven);age=3.1f;tick(0,.01f);capture("birds");press(Start);capture("heaven");
    press(Start);assert(state==Flight);age=2.2f;tick(0,.01f);capture("gateway");
    age=8.1f;tick(0,.01f);capture("flight");press(Start);capture("retry");
    press(Right);press(Start);assert(state==Title);
    game=Match{};game.mode=Local;game.players=4;deal(true);
    press(Start);press(Start);assert(state==Pass);press(Start);press(Brake);
    assert(inspectHealth && actor!=other && game.players==4);
    sample(Human,1,"localHealth");press(Brake);
    game=Match{};game.mode=Double;strcpy(name,"ORANGE");deal(true);
    assert(state==Counter && counterEvent==StartRound);
    sample(Counter,1.8f,"doubleHealth");
    update(0,2.2f);assert(state==Supply);
    checkItems();showcase();simulate();
    puts("PASS: audio mix, typewriter, input, round data, items, AI memory, scoring, 500 simulated matches");
}
