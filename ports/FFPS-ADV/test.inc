const char* output;
FILE* file(const char* name){
    char path[512];snprintf(path,sizeof path,"%s/%s",output,name);
    FILE* f=fopen(path,"wb");assert(f);return f;
}
void snap(const char* name){
    draw();char path[128];snprintf(path,sizeof path,"%s.rgb",name);
    FILE* f=file(path);assert(fwrite(screen,1,sizeof screen,f)==sizeof screen);fclose(f);
}
void press(unsigned key){tick(key,.05f);tick(0,.05f);}
void campaign(){
    press(Start);assert(page==Title);
    press(Start);assert(page==MainMenu);press(Start);assert(page==Retro);
    press(Start);press(Start);assert(page==Design);press(Hand);press(Start);press(Start);assert(page==Feed);
    press(Action);assert(page==Intro);press(Start);press(Start);assert(page==Day&&r.day==1);
    press(Start);press(Right);press(Start);assert(r.cash==70);
    press(Map);press(Start);press(Start);assert(r.slots[0]==2);
    press(Hand);assert(page==Arcade);
    for(int j=0;j<3;j++){press(Hand);tick(0,.2f);tick(0,.2f);}
    assert(page==Score&&r.tokens==9);press(Start);
    press(TimeKey);press(Start);assert(r.ads==1);
    press(Map);press(Gas);press(Start);assert(r.items[11]==1);
    press(Map);
    int total=0;
    for(int day=1;day<=6;day++){
        if(page==Day){press(Start);press(Map);}
        assert(page==Plan&&r.day==day);press(Use);press(Start);assert(page==Office);
        press(Pause);auto tm=age;tick(0,.2f);assert(paused&&tm==age);press(Pause);
        press(Job);int warnings=0;
        // Use the onscreen vent indicators only. Alternate when both light up.
        for(int frame=0;frame<3000&&page==Office;frame++){
            unsigned k=0;
            if(g.warn[0]>0||g.warn[1]>0){
                k=g.warn[0]<=0?Right:g.warn[1]<=0?Left:(frame/8)%2?Right:Left;
                warnings++;
            }else if(frame%2==0&&(g.ad>=0?g.adTime>3:g.task<0))k=Start;
            tick(k,.125f);
        }
        printf("Day %d: %d tasks, %d warning frames, page %d\n",day,count(g.done),warnings,page);
        assert(page==Report&&g.done==2047);total+=count(g.done);tick(0,.1f);press(Start);
        if(page==Court){press(Start);press(Start);}
        if(page==Alley){
            press(Start);press(Start);assert(page==Tape);
            for(int j=1;j<=5;j++){
                assert(rec.step==j);
                for(int n=0;n<200&&channels[1].size;n++)tick(0,.25f);
                assert(!channels[1].size);
                if(rec.danger>500)press(Jump);
                press(Brake);press(Start);
            }
            assert(page==Result&&r.profit>0);press(Start);
        }
    }
    assert(page==Ending&&ending==2&&total==66&&(s.certs&4));
    printf("Completed %d tasks, all four animatronics present\n",total);
}
void checks(){
    mainMenu(2);press(Start);press(Right);press(Start);press(Pause);
    restore();assert(s.en==1&&page==MainMenu);
    press(Brake);press(Start);press(Right);press(Start);press(Pause);
    restore();assert(s.settings&16);s.settings=s.en=0;
    r={};r.day=4;r.phase=1;r.robots=15;r.cash=2000;save();
    r.cash=3000;save();restore();assert(r.cash==3000);
    mock[s.seq&1][8]^=1;restore();assert(r.cash==2000);resumeRun();
    press(Use);assert(!g.fan);press(Duck);assert(!g.on);
    g.temp=120;for(int n=0;n<100&&page==Office;n++)tick(0,.1f);
    assert(page==Scare&&killer<0);
    for(int j=0;j<4;j++){
        beginNight();g.loc[j]=11;g.face=-1;moveEnemy(j);assert(page==Office&&g.loc[j]==6);
        for(int n=0;n<50&&page==Office;n++){g.face=0;g.loc[j]=12;moveEnemy(j);}
        assert(page==Scare&&killer==j);
        age=.8;draw();
        r.phase=3;beginSalvage();press(Start);press(Start);rec.danger=1201;tick(0,.1f);
        assert(page==Scare);age=2;tick(0,.1f);assert(page==Result&&!r.profit);
    }
    r.phase=1;r.items[49]=1;r.slots[0]=50;beginNight();press(Duck);press(Duck|Reset);
    assert(page==Ending&&ending==3);
    r.day=6;r.cash=3000;r.robots=0;r.rating=0;r.spent=0;afterCourt();assert(ending==4);
    r.day=6;r.spent=15;afterCourt();assert(ending==5);
    r.cash=-1;afterCourt();assert(ending==0);
    r={};r.day=6;r.space=2;r.cash=999999;r.spent=5000;
    int list[]={55,51,33,47,32,1,11,27,35,41,42,43};
    for(int j=0;j<12;j++){item=list[j];r.sale[4]=item+1;buy();r.slots[j]=item+1;}
    afterCourt();assert(ending==1);
    int games=0;
    for(int j=0;j<60;j++)if(gameItem(j)){
        beginArcade(j);for(int k=0;k<330&&page==Arcade;k++){
            tick(k%8==6?Hand:0,.2f);
            if(k==5){char id[16];snprintf(id,sizeof id,"play%d",j);snap(id);}
        }
        if(page!=Score)printf("Unfinished game: %s, page %d, time %.2f\n",goods[j].name,page,a.time);
        assert(page==Score);games++;
    }
    printf("Save fallback, heat, attacks, salvage failure, endings, %d play tests OK\n",games);
}
FILE* film;
void frames(int n,unsigned keys=0){
    for(int i=0;i<n;i++){tick(keys,.04f);fwrite(screen,1,sizeof screen,film);}
}
void hit(unsigned key){frames(2,key);frames(3);}
void demo(){
    s={};s.vol=4;s.music=3;s.subs=1;samplesDue=0;music(-1);speak(-1);play(7);
    film=file("preview.raw");wave=file("preview.pcm");
    enter(Warning);frames(45);hit(Start);frames(65);snap("title");
    hit(Start);frames(34);snap("menu");hit(Start);frames(38);snap("retro");hit(Start);frames(28);snap("recipe");
    hit(Start);hit(Hand);hit(Brake);hit(Hand);hit(Brake);hit(Hand);snap("pizza");frames(35);hit(Start);hit(Start);
    hit(Hand);frames(23);frames(8,Brake);hit(Hand);frames(12);snap("feed");frames(18);
    hit(Action);frames(53);snap("intro");frames(40);hit(Start);frames(80);snap("film");
    hit(Start);frames(60);snap("day");hit(Start);hit(Job);speak(-1);frames(40);hit(Right);snap("catalog");
    frames(25);hit(Start);frames(35);hit(Map);frames(17);hit(Start);frames(17);snap("parts");hit(Start);frames(40);hit(Hand);frames(36);
    hit(Hand);frames(23);hit(Hand);frames(20);hit(Hand);frames(32);hit(Start);hit(TimeKey);snap("sponsor");frames(33);hit(Start);
    r.day=4;r.cash=4910;r.spent=3100;r.space=1;
    int list[]={18,19,29,25,26,27,34,8,35};
    for(int i=0;i<9;i++){r.items[list[i]]=1;r.slots[i]=list[i]+1;}
    r.items[31]=2;cell=1;frames(48);snap("plan");hit(Map);item=55;frames(42);snap("rare");hit(Map);
    hit(Hand);frames(24);frames(10,Gas);snap("drive");frames(16,Brake);frames(14);hit(Use);hit(Start);
    hit(Left);hit(Hand);frames(17,Right);frames(19,Brake);snap("maze");frames(17,Right);hit(Use);hit(Start);
    r.robots=7;hit(Use);frames(27);hit(Start);frames(26);snap("office");hit(Start);frames(18);hit(CameraKey);frames(12);snap("orders");hit(Start);frames(24);hit(CameraKey);
    hit(Map);hit(Start);frames(31);snap("scan");frames(17);hit(Map);hit(PrevWeapon);hit(Start);frames(39);snap("lure");
    frames(37,Left);snap("vent");frames(24);frames(33,Right);frames(14);hit(Use);hit(Map);hit(Start);frames(36);snap("fan");
    totals();frames(54);snap("report");r.claim=450;hit(Start);frames(26);snap("court");hit(Start);frames(20);
    r.phase=3;r.day=1;beginSalvage();frames(54);snap("alley");hit(Start);hit(Start);
    frames(47);snap("tape");frames(20);hit(Brake);frames(31);snap("form");hit(Gas);rec.danger=780;frames(41);hit(Jump);
    frames(46);r.phase=1;beginNight();frames(27);scare(0);frames(17);snap("scare");frames(49);
    s.certs=63;title();frames(43);snap("certs");enter(Options);frames(34);snap("options");enter(Gallery,2);frames(36);snap("unlocks");
    cut(2);frames(52);hit(Start);frames(45);snap("ending");hit(Start);frames(30);age=30;frames(32);snap("credits");
    fclose(film);fclose(wave);wave=nullptr;
}
int main(int argc,char** argv){
    assert(argc==2);output=argv[1];setbuf(stdout,nullptr);tick(0,.03f);assert(art&&audio&&lines);
    campaign();checks();demo();puts("FFPS host OK");
}
