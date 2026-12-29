#include <sys/stat.h>
using namespace wc;
static void snap(const char* name){
    render();assert(!bad);
    char n[80];snprintf(n,sizeof n,"%s.rgb",name);
    FILE* f=fopen(n,"wb");assert(f);
    assert(fwrite(frame,sizeof frame,1,f)==1);fclose(f);
}
static void tap(unsigned k){
    update(k,.025f);update(0,.025f);
    assert(!bad);
}
static void loop(unsigned k,int count){
    for(int i=0;i<count&&page==Run&&!bad;++i)update(k,.025f);
    assert(!bad);
}
static void dynamicsTrace(int argc,char** argv){
    profile.model=atoi(argv[2])-1;profile.track=atoi(argv[3]);profile.freeMode=1;
    loadBike();resetRace(true);
    for(int k=4;k<argc&&page==Run;k++){
        char* action=argv[k];int frames=atoi(action);
        unsigned keys=0;
        if(strchr(action,'w'))keys|=Up;
        if(strchr(action,'s'))keys|=Down;
        if(strchr(action,'a'))keys|=Left;
        if(strchr(action,'d'))keys|=Right;
        if(strchr(action,'g'))keys|=Space;
        if(strchr(action,'j'))keys|=Jump;
        if(strchr(action,'m'))profile.assist=0;
        if(strchr(action,'b'))profile.freeMode=0;
        for(int i=0;i<frames&&page==Run;i++){
            int was=run.contact;
            update(keys,.025f);
            if((i%8==0&&frames<=500)||i==frames-1||was!=run.contact||page!=Run)
                printf("%s %d: x %.1f y %.2f speed %.1f pitch %.1f w %.2f wheels%d%d tail%d sparks%d back %.3f game%d springs %d %d mm arm %.2f\n",
                    action,i,run.x,run.y,run.v,chassisAngle()*180/pi,run.omega,run.rear,run.front,run.contact,
                    run.nextSpark,run.backGap,int(page),rnd(run.shock[0].travel*1000),rnd(run.shock[1].travel*1000),
                    armAngle(run.shock[0].hub)*180/pi);
        }
        char b[20];snprintf(b,sizeof b,"trace%d",k);snap(b);
    }
}
static void checkHubs(){
    auto rear=run.shock[0].hub,front=run.shock[1].hub,p=pivot();
    assert(fabsf(sq(p.x-rear.x)+sq(p.y-rear.y)-armLength2())<.00001f);
    // The local pivot painted on the arm must remain at the frame pivot
    // after rendering the moving assembly from the new wheel centre.
    Transform link(rear.x,-rear.y,armAngle(rear),1);
    assert(fabsf(link.X(p.x-axle(0),p.y-axle(1))-p.x)<.00001f);
    assert(fabsf(link.Y(p.x-axle(0),p.y-axle(1))+p.y)<.00001f);
    FramePose pose;
    assert(fabsf(pose.x(front.x,front.y)-run.x-run.base*cosf(run.pitch))<.0001f);
    assert(fabsf(pose.y(front.x,front.y)-run.y-run.base*sinf(run.pitch))<.0001f);
}
static void testSuspension(){
    profile.track=0;profile.freeMode=1;
    int arms=0,forks=0,tails=0;
    for(int id=0;id<82;id++){
        profile.model=id;loadBike();resetRace(true);
        assert(!bad&&rig.layers[0].w);
        arms+=rig.layers[1].w!=0;forks+=rig.layers[2].w!=0;
        bool tail=false;
        for(unsigned j=0;j<bikes[id].len-offsetof(Rig,pixels);++j)tail|=rig.pixels[j]/8==22;
        assert(tail==spec().hasTail);tails+=tail;
        assert(spec().hz==((id==28||id==29||id==33||id==77)?12:6));
        assert(!spec().progressive==(rig.pedals&&id!=45));
        assert(spec().minHz2==((id==24||id==49)?10:7));
        assert(springHz(0)==spec().hz&&suspensionIndex(false,1)==-2);
        for(int i=0;i<2;++i){
            for(int j=0;j<2;++j){
                int old=suspensionIndex(j,i),other=suspensionIndex(j,1-i);
                int count=j?(spec().hz==12?13:12)-(spec().minHz2-7):1+spec().height[2+i]-spec().height[i];
                for(int n=0;n<count;++n){
                    tuneSuspension(j,i,1);
                    assert(suspensionIndex(j,1-i)==other);
                    assert((suspensionIndex(j,i)==old)==(n+1==count));
                    assert(suspensionCode(tune())>=0&&suspensionCode(tune())<suspensionCount);
                }
            }
        }
        checkHubs();
        auto idle=run.shock[0].hub;
        float base=run.shock[0].frequency;
        run.shock[0].travel+=.16f;resolveHubs();checkHubs();
        assert(fabsf(armAngle(run.shock[0].hub)-armAngle(idle))>.05f);
        if(spec().progressive)assert(frequency(run.shock[0],0,true)>base);
        assert(frequency(run.shock[0],0,false)==springHz(0));
        run.shock[1].travel+=.17f;resolveHubs();checkHubs();
        defaultTune(id);
    }
    assert(arms==78&&forks==80&&tails==49);
    printf("82 pivots, %d swingarm layers, %d sliding forks, %d active tails, spring ranges and hub transforms OK\n",arms,forks,tails);
    defaults();loadBike();openPage(Tracks);
}
static void checkSag(){
    auto measure=[](int change){
        defaultTune(0);
        for(int i=0;i<abs(change);++i)tuneSuspension(true,0,change<0?-1:1);
        held=0;resetRace(true);
        float parked=run.shock[0].travel,maxTravel=parked;
        auto fork=run.shock[1].hub;
        assert(parked>0&&fabsf(springHz(1)-6)<.001f);
        for(int i=0;i<60;++i){
            simulate(Up);checkHubs();
            if(run.shock[0].travel>maxTravel)maxTravel=run.shock[0].travel;
        }
        assert(maxTravel>parked&&run.shock[1].hub.y<fork.y);
        printf("rear %.1f Hz, parked %.0f mm, peak launch compression %.0f mm\n",springHz(0),1000*parked,1000*maxTravel);
        return maxTravel;
    };
    float soft=measure(-5),stock=measure(0),firm=measure(6);
    assert(soft>stock&&stock>firm);
    defaultTune(0);
    float base=motorSpeed();
    tune().size[0]=5;float small=motorSpeed();
    tune().size[0]=17;assert(small==motorSpeed()&&small<base);
    defaultTune(0);openPage(Tracks);
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IONBF,0);
    remove(saves[0]);remove(saves[1]);
    init();assert(!bad&&page==Tracks&&profile.model==0);
    if(argc>4&&!strcmp(argv[1],"--ride")){dynamicsTrace(argc,argv);return 0;}
    testSuspension();checkSag();
    printf("cache %zu, profile %zu, rider %zu\n",sizeof cache,sizeof profile,sizeof(Suit));
    assert(decode((1ULL<<16)|(1ULL<<55)|(1ULL<<1))==(Up|Space|One));
    assert(decode((1ULL<<39)|(1ULL<<52)|(1ULL<<41))==(Up|Left|OK));
    snap("tracks");tap(Tab);snap("tracks2");tap(Tab);tap(Right);tap(OK);assert(page==Garage);
    snap("garage");tap(Two);snap("pax");tap(Two);
    tap(Paint);assert(page==Bike);snap("paint");tap(Down);auto initial=paint();
    tap(Right);assert(paint()!=initial);snap("colors");tap(Left);assert(paint()==initial);
    tap(Tab);assert(tab==1);snap("wheels");
    tap(Tab);tap(Tab);assert(tab==3);tap(Right);tap(Down);tap(Left);
    tap(Down);tap(Right);tap(Down);tap(Left);snap("suspension");
    assert(springHz(0)==6.5f&&springHz(1)==5.5f);
    assert(suspensionIndex(false,0)==-1&&suspensionIndex(false,1)==-3);
    tap(Right);tap(Up);tap(Left);tap(Up);tap(Right);tap(Up);tap(Left);tap(Back);
    tap(Riders);assert(page==Rider);tap(Down);tap(Right);snap("rider");tap(Right);tap(Back);
    tap(Engine);assert(page==Sound);update(Space,.08f);snap("motor");tap(Back);
    tap(Next);assert(page==TrackSetup);snap("setup");tap(Back);tap(OK);
    assert(page==Run);tap(Right);assert(profile.freeMode&&run.start);snap("free");
    loop(Space|Left,20);assert(!profile.freeMode&&run.start&&!run.clock&&run.x<0&&run.front);
    float parkedFront=run.shock[1].travel;
    snap("start");loop(Up|Space,74);assert(page==Run&&run.chain>4&&run.x>10);
    checkHubs();
    assert(run.shock[0].normal>0&&run.shock[0].travel>.01f);
    assert(run.shock[1].normal==0&&fabsf(run.shock[1].travel)<.001f&&parkedFront>.01f);
    auto& head=bodies[0].joint[6];
    assert(fabsf(head.x-head.homeX)>.01f);
    update(Up|Space|Mode,.025f);assert(!profile.freeMode&&!run.start);
    snap("lift");float before=run.clock;
    update(Up|Space|Pause,.025f);assert(page==Paused);update(0,.05f);assert(run.clock==before);
    snap("pause");tap(Pause);loop(Up|Right,120);assert(page==Failed&&!run.fell);
    float sitting=head.x;
    for(int i=0;i<10;i++)update(0,.025f);
    assert(head.x==sitting);snap("front");
    tap(Retry);loop(Up|Space,80);loop(Up|Left,64);
    assert(page==Run&&run.contact==2&&run.nextSpark&&run.backGap>0);
    snap("scrape");
    loop(Up|Space|Left,150);assert(page==Failed&&run.fell&&run.backGap<=0);snap("impact");
    float thrown=head.x,impactPitch=run.pitch;
    for(int i=0;i<20;i++)update(0,.025f);
    snap("fall");assert(head.x>thrown&&run.pitch!=impactPitch&&run.x!=run.fallX);
    for(int i=0;i<50;i++)update(0,.025f);
    for(auto j:order){
        auto& p=bodies[0].joint[j];auto& q=bodies[0].joint[parent[j]];
        assert(isfinite(p.x)&&isfinite(p.y)&&p.y>=height(run.fallX+p.x)-run.fallY);
        assert(fabsf(sqrtf(sq(p.x-q.x)+sq(p.y-q.y))-p.span)<.16f);
    }
    snap("fail");tap(Retry);assert(page==Run);tap(Mode);assert(profile.freeMode);
    loop(Up,26);checkHubs();float loadedArm=armAngle(run.shock[0].hub);
    update(Up|Jump,.025f);assert(!run.rear);loop(Up,9);snap("jump");
    checkHubs();
    assert(fabsf(run.shock[0].travel)<.005f&&fabsf(run.shock[1].travel)<.005f);
    assert(fabsf(armAngle(run.shock[0].hub)-loadedArm)>.015f);
    float peak=0;
    for(int i=0;i<120;i++){
        loop(Up,1);if(run.shock[0].travel>peak)peak=run.shock[0].travel;
    }
    assert(run.landed&&peak>.10f);tap(Back);assert(page==Garage);
    printf("fork, rear spring, body inertia, joint constraints, landing peak %d mm OK\n",rnd(peak*1000));
    tap(Back);tap(Help);snap("help");tap(Back);tap(Options);snap("settings");tap(Back);
    dirty=true;save();assert(!saveError);auto first=profile;
    profile.model=70;dirty=true;save();assert(valid(profile));restore();assert(profile.model==70);
    int fd=open(saves[profile.seq&1],O_WRONLY|O_TRUNC);assert(fd>=0);close(fd);
    restore();assert(!memcmp(&profile,&first,sizeof first));
    printf("controls, retry, pause, two-slot save recovery OK\n");
    profile.passenger=1;
    int poses=0;
    for(int i=0;i<82;i++){
        profile.model=i;openPage(Garage);assert(loaded==i&&!bad);
        char name[16];snprintf(name,sizeof name,"bike%02d",i+1);snap(name);
        for(int p=0;p<rig.driver;p++){
            vehicle(80,100,0,21,0,p,p%rig.passenger);++poses;
        }
    }
    for(int i=0;i<58;++i){
        auto& a=profile.people[0];a.sex=i/29;a.head=i%29;a.top=i%7;a.leg=i%5;a.hat=i%12;a.shoe=i%5;
        dress(0);assert(!bad);render();
    }
    printf("82 vehicles, %d driver poses, both outfits OK\n",poses);
    defaults();loadBike();dress(0);dress(1);
    profile.passenger=1;profile.freeMode=1;
    for(int i=0;i<82;i++){
        profile.model=i;loadBike();held=0;
        tune().softness=i%5;tune().rideHeight=(i/3)%5;
        resetRace(true);
        loop(Up,34);assert(page==Run);
        update(Up|Jump|Three,.025f);assert(run.pillion==1&&!run.rear);
        loop(Up,18);render();
        endRun(true);
        for(int j=0;j<175;j++)fallStep();
        for(auto& body:bodies)for(auto& node:body.joint){
            assert(isfinite(node.x)&&isfinite(node.y)&&fabsf(node.x)<25&&fabsf(node.y)<12);
        }
        render();assert(!bad);
    }
    printf("passenger jump and fall simulation on all 82 models OK\n");
    defaults();profile.track=0;profile.freeMode=1;loadBike();held=0;resetRace(true);
    assert(spec().speed==2200&&spec().center==20&&fabsf(topSpeed()-37.444f)<.01f);
    loop(Up|Left,100);assert(run.contact==2&&profile.freeMode&&run.nextSpark>30&&run.backGap>0);
    float speed=run.v;
    loop(Down,25);assert(!run.contact&&run.v<speed&&run.backGap>0);
    unsigned sparks=run.nextSpark;
    loop(Down,100);assert(run.v==0&&run.nextSpark==sparks);
    for(auto& p:run.sparks)assert(p.life<=0);
    for(int hide=1;hide<=7;hide+=2){
        tune().hide=hide;held=0;resetRace(false);loop(Up|Left,96);
        assert(page==Run&&run.rear&&run.contact==(hide&2?hide&4?1:2:3));
        assert(fabsf(tailGap().gap)<.025f&&run.nextSpark>20);
        loop(Up|Right,110);assert(page==Run&&!run.contact&&run.front);
    }
    printf("drive, brake, tilt recovery, fender, rack and chassis contacts OK\n");
    held=0;resetRace(false);run.y+=10;run.rear=run.front=false;run.pitch=2.6f;
    loop(Up,4);assert(page==Run&&run.backGap>0&&!run.contact&&!run.nextSpark);
    float low=backClearance();run.y-=low-.005f;assert(backClearance()>0);
    run.y-=.01f;assert(backClearance()<0);
    defaults();profile.track=0;profile.freeMode=1;
    int touches=0,falls=0;
    for(int i=0;i<82;i++){
        held=0;profile.model=i;loadBike();resetRace(true);
        loop(Up|Space,70);assert(page==Run&&!run.front&&!run.nextSpark);
        loop(Up|Left,60);
        touches+=run.nextSpark!=0;
        if(page==Run)assert(run.backGap>0);
        loop(Up|Space|Left,240);
        if(page==Failed){assert(run.fell&&run.backGap<=0);++falls;}
        if(page!=Failed||!run.nextSpark)printf("model %d: tail%d sparks%u back %.2f angle %.2f\n",i+1,run.contact,run.nextSpark,run.backGap,run.pitch);
    }
    printf("82 assisted wheelies: %d scraped, %d fell after pushing farther back\n",touches,falls);
    assert(touches==82&&falls==82);
    int stoppies=0;
    for(int id=0;id<82;++id){
        held=0;profile.model=id;loadBike();resetRace(true);
        loop(Up,200);assert(page==Run&&run.rear&&run.front&&run.v>4);
        float speed=run.v;
        bool raised=false;
        for(int i=0;i<240;i++){
            loop(Down,1);
            assert(page==Run&&run.front);
            if(!run.rear){
                assert(run.brakeTime>.45f);
                raised=true;
            }
        }
        assert(run.v==0&&run.rear&&run.v<speed&&run.shock[0].travel>0);
        stoppies+=raised;
        if(!id)assert(raised);
        profile.assist=0;held=0;resetRace(false);loop(Up|Space,80);
        assert(page==Run&&!run.front&&run.backGap>0);
        profile.assist=1;
    }
    printf("82 hard braking runs, %d rear lifts, 82 manual wheelies OK\n",stoppies);
    defaults();loadBike();
    int wins=0,all=0,races=0,completed=0;
    for(int i=0;i<14;i++){
        held=0;
        profile.track=i;profile.freeMode=1;profile.clear=0;profile.night=i==13;
        resetRace(true);assert(!bad);
        for(int k=0;k<75000&&page==Run;k++){
            simulate(Up);assert(!bad&&isfinite(run.y)&&isfinite(run.pitch));
            if(k%240==0)render();
            if(k==265){
                char n[16];snprintf(n,sizeof n,"map%02d",i);snap(n);
            }
        }
        printf("map %d, %d / %d, %s\n",i,int(run.x),int(finish()),page==Finished?"finish":"stop");
        wins+=page==Finished;
        if(i==0){assert(page==Finished);snap("win");}
        for(int c=0;c<=1;++c){
            profile.clear=c;resetRace(true);
            for(unsigned id=0;id<tiles[i].len/24;id++){
                int n=limit((int(id)-2)/20,0,int(finish())/256);
                window(n*256);assert(!bad&&needTile(id));all++;
            }
        }
        held=0;profile.clear=profile.freeMode=0;resetRace(true);
        loop(Up|Space,30000);
        races+=page==Finished;
        if(page==Finished)completed|=1<<i;
        if(page!=Finished)printf("Race stop: track %d, x=%d, pitch=%d\n",i,int(run.x),rnd(run.pitch*100));
    }
    printf("%d / 14 completed in free mode with gas only\n",wins);
    printf("%d / 14 completed in Race with wheelie assist; %d terrain pages read OK\n",races,all);
    for(int track=1;track<=7;track++){
        if(track>2&&track<7)continue;
        held=0;profile.track=track;profile.freeMode=0;resetRace(true);
        unsigned gas=Up|Space;
        int launch=0;
        for(int i=0;i<30000&&page==Run;++i){
            constexpr int points[]={1549,2616,2663};
            bool jump=run.rear&&run.jumpLock<=0&&(track==7?
                launch<3&&run.x>points[launch] : !launch&&run.x>3052);
            if(jump)printf("launch %.2f at %.2f m/s\n",run.x,run.v);
            update(gas|(jump?unsigned(Jump):0u),.025f);launch+=jump;
        }
        printf("Track %d Race, jumps %d: %d / %d, page %d\n",track,launch,int(run.x),int(finish()),page);
        assert(page==Finished);completed|=1<<track;
    }
    assert(completed==0x3fff&&wins==14);
    update(Up|Retry,.025f);loop(Up,12);assert(run.start&&run.clock==0);
    tap(Left);assert(!profile.freeMode);loop(Up|Space,6);assert(!run.start);
    held=0;defaults();profile.track=4;profile.freeMode=1;resetRace(true);
    run.x=1333;window(run.x);run.y=run.camY=height(run.x)+radius(0);snap("bridge");
    profile.track=1;resetRace(true);
    run.x=2493;window(run.x);run.y=run.camY=height(run.x)+radius(0);snap("barrels");
    defaults();profile.track=13;profile.night=1;profile.passenger=1;profile.freeMode=1;
    resetRace(true);loop(Up|Space,130);snap("winter");
    held=0;profile.track=8;profile.night=0;resetRace(true);loop(Up|Space,52);
    update(Up|Space|One,.025f);snap("trick");assert(run.pose==1);
    openPage(Garage);
    for(int i=0;i<15000;i++){
        unsigned b=1u<<(rand()%30);tap(b);exiting=false;
        if(!(i%10))render();
    }
    printf("15000 navigation events OK\n");
    close(file);close(terrainFile);return 0;
}
