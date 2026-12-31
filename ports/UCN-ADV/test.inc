const char* output;
void snap(const char* name){
    draw();char path[512];snprintf(path,sizeof path,"%s/%s.rgb",output,name);
    auto f=fopen(path,"wb");assert(f&&fwrite(screen,1,sizeof screen,f)==sizeof screen);fclose(f);
}
void press(unsigned key){tick(key,.05f);tick(0,.05f);}
void emptyNight(){
    memset(s.levels,0,50);challenge=-1;begin();
}
int main(int argc,char** argv){
    assert(argc==2);output=argv[1];
    tick(0,.02f);assert(art&&pics[3199].off&&clips[311].size);
    snap("intro");press(Start);assert(page==Grid);
    press(NextWeapon);assert(s.levels[0]==1);
    press(Action);snap("profile");press(Pause);
    press(Map);press(Gas);press(Gas);press(Start);assert(page==Challenges);
    snap("challenges");press(Start);assert(challenge==0&&score(s.levels)==450);
    age=3;snap("grid");press(Start);assert(page==Ready);press(Start);assert(page==Night);
    snap("office");press(Left);assert(g.doors==1);press(Left);assert(!g.doors);
    press(Collect);assert(g.mask);tick(0,.21f);snap("mask");press(Collect);
    press(Map);tick(0,.24f);assert(g.view==1);snap("camera");press(NextWeapon);
    assert(g.view==2);press(Action);assert(g.snare==0);snap("vent");
    press(NextWeapon);press(Right);press(Action);assert(g.lure==1);snap("duct");
    press(Pause);float tm=g.time;tick(0,.2f);assert(g.time==tm);press(Pause);assert(page==Night);
    for(int j=0;j<4;j++){s.office=j;emptyNight();char name[]="room0";name[4]+=j;snap(name);}
    s.office=0;emptyNight();
    for(int i=0;i<2710&&page==Night;i++)simulate(i%350?0:Reset,0,.1f);
    assert(page==Won&&s.won==1);age=1;snap("win");
    emptyNight();g.ai[0]=20;
    for(int i=0;i<1000&&page==Night;i++)simulate(0,0,.1f);
    assert(g.kill==0&&page==Scare);age=.45f;snap("scare");gameOver();snap("loss");
    emptyNight();g.ai[5]=20;trigger(5);snap("toy");simulate(Collect,0,.1f);assert(!active(5));
    g.ai[7]=20;trigger(7);g.snare=g.a[7].lane;simulate(0,0,.1f);assert(!active(7));
    g.ai[12]=20;g.box=1;g.view=1;g.cam=4;simulate(Gas,Gas,.1f);assert(g.box>1);snap("kitchen");
    g.ai[27]=20;trigger(27);g.cam=7;g.coins=10;g.coin[7]=false;snap("shop");interact();assert(!active(27)&&!g.coins);
    g.ai[29]=20;g.cam=6;g.show=45;g.time=44.96f;simulate(0,0,.1f);assert(g.show>45);
    g.time=g.show-.04f;g.cam=4;simulate(0,0,.1f);assert(page==Scare&&g.kill==29);
    emptyNight();g.ai[13]=s.levels[13]=1;g.points=10;g.death=true;g.a[13].limit=1;spendDeath();assert(g.kill==56);
    emptyNight();s.levels[26]=1;g.ai[26]=1;g.points=10;trigger(26);g.fish=.7f;simulate(AimKey,0,.1f);assert(page==Lake);
    s.high=5000;save();s.high=8000;save();restore();assert(s.high==8000);mock[s.seq&1][8]^=1;restore();assert(s.high==5000);
    enter(Offices);snap("offices");enter(Options);snap("options");enter(Power);snap("power");enter(Unlocks);snap("unlocks");
    for(int i=0;i<15;i++){cut(i,Unlocks);draw();if(i==1)snap("samurai");if(i==2){sceneAge=24;snap("chica");}}
    emptyNight();g.ai[54]=10;trigger(54);typeKey(38);typeKey(23);typeKey(38);simulate(0,0,.1f);assert(!g.ai[54]);
    // Play a full 20-AI Freddy night with actual door and reset inputs.
    emptyNight();g.spawn=999;g.ai[0]=s.levels[0]=20;g.points=200;resetEnemy(0);
    for(int k=0;k<2710&&page==Night;k++){
        unsigned key=k%330?0:Reset;
        if((g.a[0].step==4)!=bool(g.doors&1))key|=Left;
        simulate(key,key,.1f);
    }
    assert(page==Won&&g.coins>5);
    printf("Freddy 20: 6 AM, %d attacks blocked, %d%% power\n",g.coins,int(g.energy));
    // One complete preset. Responses are based on visible warnings.
    memcpy(s.levels,preset,50);challenge=0;begin();g.spawn=999;
    for(int k=0;k<2710&&page==Night;k++){
        unsigned t=k%370?0:Reset;
        if((active(20)||g.a[0].step==4)!=bool(g.doors&1))t|=Left;
        if(active(21)!=bool(g.doors&2))t|=Right;
        if((g.a[45].step==4)!=bool(g.doors&4))t|=Gas;
        if(active(32))t|=Action;
        if(active(16))t|=Jump;
        if(g.device!=2&&(active(38)||g.a[36].step==4))number=2;
        else if(g.device==2)number=6;
        else if(active(48))number=5;
        else if(g.device==5)number=6;
        simulate(t,t,.1f);number=-1;
    }
    assert(page==Won&&s.stars&1);
    // Sample the renderer at 12 Hz through real input transitions.
    emptyNight();g.ai[5]=20;g.a[5].next=5.1f;
    for(int k=0;k<96;k++){
        unsigned key=k<8?LookLeft:k==9||k==22?Left:k==26||k==51?Map:
                     k==34?Right:k==40||k==46?NextWeapon:k==72||k==87?Collect:0;
        tick(key,1.f/12);
        char name[16];snprintf(name,sizeof name,"night%02d",k);snap(name);
    }
    assert(page==Night&&!active(5));
    for(int i=0;i<50;i++){
        emptyNight();g.ai[i]=20;resetEnemy(i);
        for(int k=0;k<2710&&page==Night;k++){
            simulate(k%360?0:Reset,0,.1f);
            if(k%160==0)draw();
        }
        assert(page==Scare||page==Won);
    }
    for(int i=0;i<16;i++){
        memcpy(s.levels,preset+50*i,50);begin();
        assert(g.points>0&&g.points<=10000);
        for(int k=0;k<2701&&page==Night;k++)simulate(0,0,.1f);
        assert(page!=Night);
    }
    memset(s.levels,20,50);begin();assert(g.points==10000);
    mainMenu();age=2;snap("max");s.en=1;snap("english");enter(Profile);snap("en-info");
    printf("UCN: 50 solo shifts, 16 presets, win/loss, camera/duct/vent, mask, shop, showtime, secrets, save fallback OK\n");
}
