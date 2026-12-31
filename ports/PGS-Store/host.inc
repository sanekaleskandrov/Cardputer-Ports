void press(unsigned key){tick(0,.04f);tick(key,.04f);assert(!fault);}
int main(int argc,char** argv){
    assert(argc==2);
    auto snap=[&](const char* name){
        char path[1024];snprintf(path,sizeof path,"%s/%s.rgb",argv[1],name);
        auto f=fopen(path,"wb");assert(f);
        assert(fwrite(screen,1,sizeof screen,f)==sizeof screen);fclose(f);
    };
    auto walkEvent=[&](int branch){
        int waits=0;
        while(state==Chapter||state==Credits){
            assert(++waits<100);
            if(state==Chapter&&ev.count>branch&&branch)press(Right);
            press(Start);
        }
    };
    tick(Start,.01f);assert(!fault&&!saveError&&state==Opening);
    auto compare=[](auto& bank,const char* original){
        auto f=fopen(original,"rb");assert(f);
        static u8 want[64800],got[64800];
        unsigned offset=0;
        while(size_t bytes=fread(want,1,sizeof want,f)){
            assert(readAt(bank,offset,got,bytes)&&!memcmp(want,got,bytes));
            offset+=bytes;
        }
        assert(feof(f)&&!readAt(bank,offset,got,1));fclose(f);
        printf("PASS random-access bank %s: %u bytes\n",original,offset);
    };
    compare(gallery,"../PukeyGoddess/BinDeck/Games/PGS/gallery.bin");
    compare(mixBank,"../PukeyGoddess/BinDeck/Games/PGS/mix.bin");
    auto intro=art[Img::movie_t_prerender_op_en];
    assert(intro.fps&&intro.frames>1);
    for(int i=1;i<intro.frames;i++){
        tick(0,1.f/intro.fps);assert(!fault&&state==Opening);
    }
    tick(0,1.f/intro.fps);assert(state==Title);snap("title");
    for(int i=0;i<36;i++){
        tick(0,1.f/12);char frame[20];snprintf(frame,sizeof frame,"anim%03d",i);snap(frame);
    }
    press(NextWeapon);assert(state==Title);
    enter(Opening);press(Start);assert(state==Title);
    puts("PASS intro on launch, automatic finish, skip and disabled G");
    press(Map);press(Left);assert(state==Help&&menu==7);snap("controls");press(Pause);
    for(int j=0;j<3;j++)press(Brake);
    press(Start);assert(state==Settings);snap("settings");
    press(Start);snap("general");press(Pause);press(Brake);press(Start);snap("sound");
    press(Left);press(Pause);press(Brake);press(Start);snap("language");
    press(Brake);press(Start);assert(english);
    press(Pause);assert(!english&&p.opt.master==5);
    for(int j=0;j<3;j++)press(Gas);
    press(Start);assert(state==Difficulty);snap("difficulty");
    press(Pause);press(Brake);press(Brake);press(Start);assert(state==Challenge);snap("challenge");
    press(Pause);press(Start);
    for(int branch=0;branch<2;branch++){
        if(branch)newRun(0,false);else press(Start);
        bool choice=false;
        for(int i=0;state==Chapter;i++){
            assert(i<45);
            if(ev.line==EVE_000_000)snap("comic");
            if(ev.line==EVE_000_030)snap("bar");
            if(ev.wait==2)snap("toast");
            if(ev.count){
                if(branch)press(Right);snap("choice");press(Start);
                assert(ev.line==(branch?EVE_000_120:EVE_000_130));choice=true;
            }else press(Start);
        }
        assert(state==Deal&&choice);
    }
    snap("deal");
    for(int i=0;i<24;i++){
        tick(0,1.f/12);char frame[20];snprintf(frame,sizeof frame,"idle%03d",i);snap(frame);
    }
    press(Start);
    auto animate=[&](const char* stem,int count){
        for(int i=0;i<count;i++){
            tick(0,1.f/12);assert(!fault);
            char frame[32];snprintf(frame,sizeof frame,"%s%03d",stem,i);snap(frame);
        }
    };
    animate("glass",12);snap("pick");
    press(Pause);assert(state==Paused);snap("pause");
    press(Start);snap("status");press(Pause);press(Brake);press(Start);snap("library");press(Pause);
    for(auto name:{"rules","souls","drinks","notes","help","trophies","endings"}){press(Brake);press(Start);snap(name);press(Pause);}
    press(Pause);
    assert(state==Pick&&selection==1);
    press(Start);animate("sip",40);assert(state==Reveal);
    int won=0;bool sawRule=false;
    for(int match=0;match<200;match++){
        p.level=0;p.round=0;p.zone=0;p.xp=0;duel();
        for(int n=0;state!=Finish;n++){
            assert(n<150&&state>=Deal);
            if(state==Rule&&!sawRule){animate("cut",23);snap("rule");sawRule=true;}
            if(state==Pick&&n%2)press(Left);
            press(Start);
            if(state==Reveal)assert(opponent!=selection);
        }
        assert(you>=limit||fam>=goal);won+=victory;
    }
    assert(won&&won<200&&sawRule);printf("PASS 200 duels: %d wins\n",won);
    for(int id=0;id<10;id++){
        duel();press(Start);you=12;cards[0]=id;cards[1]=Double;held=2;
        press(Map);assert(state==Cards);
        if(id==Check){animate("tilt",5);snap("cards");}
        press(Start);assert(state==TrickMovie);press(Start);
        if(id==Toss){assert(state==Coin);press(Start);assert(glassID[1]==2||glassID[1]==3);}
        if(id==Check){assert(known==2);snap("checked");}
        if(id==Cool)assert(you==4&&limit==12);
        if(id==Bless)assert(power[1]==strength(glassID[1])*2);
        if(id==Double){press(Start);press(Left);assert(selection!=first);}
        press(Start);assert(state==Reveal);
        if(id==Double){assert(opponent!=first&&opponent!=selection);snap("double");}
        if(id==Kiss)assert(you==12);
    }
    duel();drank=2;you=6;held=0;gain(Doping);press(Start);press(Map);press(Start);press(Start);
    assert(held==2&&passive()==-2);press(Map);snap("passive");press(Pause);
    press(Start);assert(passive()==-2);press(Start);
    while(state==Discard)press(Start);
    assert(state==Deal);press(Start);press(Start);assert(!passive());
    p={};p.opt=defaults;newRun(0,false);press(Map);assert(state==Deal);
    p.round=2;fam=goal;settle();press(Start);walkEvent(0);
    assert(state==Explore);tick(0,.04f);assert(spot==9);snap("explore");
    auto walk=[&](unsigned key,int count,int start){
        for(int i=0;i<count;i++){
            tick(key,1.f/12);assert(!fault&&state==Explore);
            char frame[32];snprintf(frame,sizeof frame,"walk%03d",start+i);snap(frame);
        }
    };
    walk(Brake,9,0);snap("doorway");
    walk(Left,4,9);walk(Gas,10,13);walk(Right,7,23);snap("side");
    walk(0,4,30);
    walk(Left,7,34);walk(Brake,10,41);walk(Right,4,51);walk(Gas,9,55);
    assert(spot==9);
    walk(Left,3,64);walk(Gas,2,67);
    assert(spot==11&&soulAt(spot)==0);
    for(int j=0;j<3;j++){
        int target=p.places[j];
        for(int i=0;spot!=target;i++){assert(i<32);press(Action);}
        assert(soulAt(spot)==j);
        if(!j){animate("wisp",14);snap("collect");}
        press(Start);assert(state==Soul);tick(0,.1f);if(!j)snap("soul");
        int id=p.spirits[spirit]-1;press(Start);assert(has(p.found,id)&&soulAt(target)<0);
        if(!j){snap("absorbed");press(Map);assert(state==Travel);snap("map");press(Pause);}
    }
    puts("PASS 3D walk and three soul pickups via keyboard");
    focusSpot(11);tick(0,.1f);snap("shelves");
    auto travelTo=[&](int target){
        assert(state==Explore&&visible(target));press(Map);
        for(int i=0;travel[menu]!=target;i++){assert(i<30);press(Brake);}
        press(Start);
    };
    for(int k=0;k<3;k++){
        if(k){
            assert(p.round==0&&state==Deal);
            for(int win=0;win<3;win++){
                if(k==2&&win==2){
                    assert(!visible(13));you=limit-2;fam=goal-1;gain(Kiss);press(Start);press(Map);
                    while(menu<held-1)press(Right);
                    press(Start);assert(state==TrickMovie);press(Start);press(Start);assert(state==Reveal&&kissed);
                }else fam=goal;
                settle();assert(state==Finish&&victory);press(Start);walkEvent(0);
                assert(state==Explore);
                if(win<2){travelTo(9);walkEvent(0);assert(state==Deal);}
            }
        }
        travelTo(k==0?22:k==1?10:13);walkEvent(0);
        assert(p.keys&(1<<k));assert(state==Explore);
        if(k<2){travelTo(9);walkEvent(0);assert(state==Deal&&p.zone==k+1);}
    }
    auto choose=[&](int key){
        for(int i=0;state==Chapter&&!ev.count;i++){assert(i<90);press(Start);}
        assert(state==Chapter&&ev.count);
        for(int i=0;ev.choices[menu]!=key;i++){assert(i<ev.count);press(Right);}
        press(Start);
    };
    auto gate=p;
    for(int escape=0;escape<3;escape++){
        p=gate;p.overkill=0;
        if(escape==1)absorb(32);
        explore(0,false);travelTo(9);
        if(escape==2){choose(EVE_120_CHOICE_CLOSE);choose(EVE_220_CHOICE_END08);}
        else choose(EVE_120_CHOICE_DOOR);
        walkEvent(0);assert(state==Ending&&endingID==(escape==2?7:2+escape));
    }
    p=gate;p.overkill=0;explore(0,false);travelTo(9);
    while(!ev.count&&state==Chapter)press(Start);
    assert(ev.count>=3);snap("gate");
    while(menu<ev.count-1&&ev.choices[menu]!=EVE_120_CHOICE_CLOSE)press(Right);
    assert(ev.choices[menu]==EVE_120_CHOICE_CLOSE);press(Start);walkEvent(0);
    assert(p.zone==3&&state==Deal);
    auto finalBattle=p;
    for(int i=0;i<2;i++){
        auto unlocked=p.endings;p=finalBattle;p.endings=unlocked;p.round=2;nextBattle();fam=goal;settle();press(Start);
        while(!ev.count&&state==Chapter)press(Start);
        assert(ev.count==2);snap("lastChoice");if(i)press(Right);press(Start);walkEvent(0);
        assert(state==Ending&&endingID==8+i);snap(i?"ending9":"ending8");
    }
    newRun(0,true);walkEvent(0);assert(challenge()&&goal==6);
    for(int i=0;i<99;i++){
        assert(p.round==i);nextBattle();assert(goal==challengeHP[i]);
        fam=goal;settle();assert(victory);
    }
    press(Start);walkEvent(0);assert(state==Ending&&endingID==10);snap("challengeEnd");
    int routes[]={CS_EVENT_020_00,CS_EVENT_100_00,CS_EVENT_END02_00,CS_EVENT_END03_00,
        CS_EVENT_END05_00,CS_EVENT_END06_00,CS_EVENT_END07_01,CS_EVENT_END08_00};
    for(int i=0;i<8;i++){
        run(routes[i],Ending);walkEvent(0);assert(state==Ending&&endingID==i);
    }
    assert((p.endings&2047)==2047);
    p={};p.opt=defaults;newRun(0,false);press(Map);p.room=0;explore(0,true);
    travelTo(p.rabbit);walkEvent(0);assert(p.coins==50&&p.rabbit==255&&has(p.awards,31));
    travelTo(9);walkEvent(0);assert(state==Deal);
    fam=goal+10;settle();press(Start);walkEvent(0);assert(state==Explore&&p.overkill);
    travelTo(16);choose(BAR_F_NEXTBATTLE_PHASE000_135);walkEvent(0);
    assert(state==Explore&&p.room==2&&p.nightSeen);tick(0,.1f);snap("room");
    travelTo(29);choose(SYS_BAR_FAMROOM_DOCUMENTS_READ);walkEvent(0);assert(p.memos&(1<<12));
    travelTo(21);walkEvent(0);assert(p.paintings==1);
    travelTo(17);choose(EVE_090_036);walkEvent(0);assert(p.room==2);
    travelTo(17);choose(EVE_090_033);walkEvent(0);assert(!p.room&&!p.overkill);
    travelTo(9);walkEvent(0);assert(state==Deal);
    p.lives=1;you=limit;settle();press(Start);walkEvent(0);
    assert(state==Explore&&p.room==1);tick(0,.1f);snap("toilet");
    travelTo(20);walkEvent(0);assert(p.paintings==2);
    travelTo(14);press(Start);assert(has(p.found,32));
    travelTo(15);walkEvent(0);assert(state==Deal);
    fam=goal;settle();press(Start);walkEvent(0);
    travelTo(19);walkEvent(0);assert(state==Ending&&endingID==6);
    press(Right);press(Start);assert(state==Explore&&p.room==0);
    travelTo(9);walkEvent(0);fam=goal+10;settle();press(Start);walkEvent(0);
    travelTo(16);choose(BAR_F_NEXTBATTLE_PHASE000_135);walkEvent(0);assert(state==Ending&&endingID==1);
    for(int i=0;i<3;i++){
        newRun(0,false);press(Map);p.lives=i==1;you=limit+10;forced=i==2?Double:-1;
        settle();press(Start);walkEvent(0);
        if(i==1){assert(state==Explore&&p.room==1);travelTo(15);walkEvent(0);}
        assert(state==Ending&&endingID==(i?3+i:0));
    }
    puts("PASS 11 ending routes with controlled duel outcomes, doors, paintings, rabbit, documents and passives");
    newRun(0,true);walkEvent(0);p.coins=1200;explore(0,true);spot=9;interact();
    while(!ev.count&&state==Chapter)press(Start);
    assert(ev.count==6);snap("skip");press(Right);press(Start);walkEvent(0);
    assert(p.round==5&&p.coins==800);
    // Exercise late-game skill pools via the normal input path. No frame I/O
    // needed for this part. The test player can see the hidden drink values.
    p.level=19;p.maxBonus=50;
    int total=0,proposals=0;
    for(int round=0;round<99;round++){
        p.round=round;duel();
        for(int steps=0;state!=Finish;steps++){
            assert(steps<1500&&!fault);
            unsigned action=Start;
            if(state==Pick){
                int best=0;
                for(int i=1;i<3;i++)if(power[i]<power[best])best=i;
                if(selection!=best)action=Right;
                else total++;
            }else if(state==Rule){
                proposals++;
                if((proposal[0]==14||proposal[1]==14)&&p.coins>=unsigned(price))action=Reload;
            }else assert(state==Deal||state==Discard||state==Reveal);
            input(action,action,.05f);
        }
        assert(victory==(you<limit));
    }
    printf("PASS 99 challenge duels, %d turns, %d rule proposals\n",total,proposals);
    home();press(Brake);press(Brake);press(Start);assert(state==Settings);
    press(Brake);press(Brake);press(Start);press(Brake);press(Start);
    press(Brake);press(Brake);press(Start);press(Left);press(Start);
    assert(state==Title&&english);p={};restore(fakeSave);assert(p.opt.lang==1);snap("en");
    press(SaveGame);assert(!english);
    newRun(1,false);press(Map);assert(goal==9);persist();
    u32 serial=p.serial;fakeSave[(serial&1)*512+70]^=1;p={};restore(fakeSave);
    assert(p.active&&p.serial==serial-1);
    home();tick(0,.05f);snap("continue");press(Start);walkEvent(0);assert(state==Deal&&goal==9);
    home();enter(Title,5);press(Start);press(Start);assert(p.active);
    press(Start);press(Left);press(Start);assert(!p.active);p={};restore(fakeSave);assert(!p.active);
    puts("PASS menus, RU/EN, prologue branches, ten tricks, key route, two final choices, 99 thresholds and save recovery");
}
