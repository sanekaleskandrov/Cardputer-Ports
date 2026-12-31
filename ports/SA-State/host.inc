void check(){
    if(fault){
        printf("ERROR %s @%d mission %d stage %d, %.1f %.1f %.1f\n",fault,vm.pc,vm.base,stage,px,py,pz);
        exit(1);
    }
}
void frame(unsigned keys=0){tick(keys,.06f);check();}
void capture(const char* name){
    char path[1024];snprintf(path,sizeof path,"%s/opencode/sa-state-build/%s.rgb",getenv("TEMP"),name);
    FILE* f=fopen(path,"wb");assert(f);
    for(auto& row:screen)for(u16 color:row){u16 c=swap(color);fwrite(&c,2,1,f);}
    fclose(f);
}
void useDoor(bool photo=false){
    int from=room;
    frame(DoorKey);
    assert(passage.time&&room==from);
    bool black=false;
    for(int i=0;i<30&&passage.time;i++){
        if(photo){char name[20];snprintf(name,sizeof name,"door-%02d",i);capture(name);}
        if(photo&&i==5)capture("opening-door");
        if(passage.time==.8f){
            black=true;
            for(auto& row:screen)for(auto pixel:row)assert(!pixel);
        }
        frame();
    }
    assert(black&&!passage.time&&room!=from);
}
void atGoal(float z){
    warp(goal.x,goal.y,z);check();
    int expected=stage==HOME?2:stage==RYDER?4:stage==SWEET?5:stage==HOOD?6:stage==BDUP?7:stage==DRIVE_THRU?8:stage==NINES?10:-1;
    if(stage==DRIVE_BY)expected=15;
    if(stage==SWEETS_GIRL)expected=16;
    if(stage==CESAR)expected=17;
    if(stage==OG_LOC)expected=19;
    if(stage==RUNNING)expected=21;
    for(int i=0;i<32;i++){
        frame();
        if(movie){
            assert(sceneIndex==expected);expected=-1;
            frame(Pause);assert(!movie);
        }
    }
    assert(expected==-1);
}
void cheats(const char* s){
    const char* keys=" 1234567890   " " QWERTYUIOP   " "  ASDFGHJKL   " "   ZXCVBNM    ";
    typeKey(41);
    while(*s){const char* q=strchr(keys,*s++);assert(q&&typeKey(int(q-keys)));}
    assert(!typing);
}
void movies(){
    constexpr int at[]={27,363,688,615,137,215,295,437,210,526,375,231,275};
    constexpr const char* shots[]={"airport","tenpenny","smoke","kendl","ryder","sweet","hood","bdup","order","takeout","nines","emmet","ride"};
    int n=0;
    while(movie){
        int id=sceneIndex,level=0,captions=0;
        while(movie&&id==sceneIndex){
            frame();
            if(!movie||sceneIndex!=id)break;
            for(int i=0;i<1280;i++)level=max(level,abs(int(samples[2*i])));
            for(int i=1280;i<3840;i++)if(reinterpret_cast<u16*>(depth)[i]){captions++;break;}
            if(id>=17){
                const char* names[]={"kitchen","cesar","og","jail","dog","vagos"};
                if(sceneFrame==(id==17?345:sceneCount/2))capture(names[id-17]);
            }else if(id==16){if(sceneFrame==188)capture("sweetgirl");}
            else if(id==15){if(sceneFrame==215)capture("driveby");}
            else if(sceneFrame==at[id])capture(shots[id]);
            n++;
        }
        assert(level>5000&&captions>70);
        if(!movie&&id==12)playScene(2,11);
        if(!movie&&id==11)playScene(15,22);
    }
    assert(n==14814);printf("Played %d frames, 21 scenes with audio and captions\n",n);
    options[3]=true;playScene(9,9);
    for(int i=0;i<526;i++)frame();
    capture("takeout-en");frame(Pause);frame();
}
void speechTest(){
    int total=0;
    for(int i=0;i<432;i++){
        startLine(i);assert(talking==i);
        auto current=line;
        u8 english[5120];memcpy(english,words,sizeof words);
        options[3]=false;startLine(i);assert(memcmp(english,words,sizeof words));
        options[3]=true;startLine(i);
        int peak=0;
        while(talking==i){
            audio(0,.08f);
            for(int j=0;j<1280;j++)peak=max(peak,abs(int(samples[j*2])));
        }
        assert(peak>1000);
        if(current.left>1)assert(talking==i+1);
        total++;
    }
    printf("Mission dialogue: %d lines\n",total);assert(total==432);
    options[3]=false;
}
void lightingTest(){
    stage=FREE;talking=-1;msgTime=0;stars=0;active.id=0;
    warp(2495,-1660,12.4f);yaw=-pi*.5f;
    float clock=minutes;
    const char* shots[]={"dawn","noon","sunset","midnight"};
    int i=0;
    for(float h:{6.f,12.f,20.f,0.f}){
        minutes=h*60;drawWorld(0);hud();check();capture(shots[i++]);
        assert((night>.9f)==(h==0));
    }
    minutes=12*60;
    for(int w=0;w<20;w++){
        forcedWeather=w;sky();assert(fogDepth>0&&fogRate>0&&std::isfinite(fogRate));
    }
    cheats("AUIFRVQS");drawWorld(0);assert(rain==1);capture("rain");
    cheats("CWJXUOC");drawWorld(0);assert(sand==1&&!rain);capture("sand");
    cheats("ICIKPYH");minutes=1439.99f;drawWorld(0);assert(night==1&&!rain&&!sand);
    forcedWeather=-1;minutes=clock;
}
void crashTest(){
    warp(2495,-1660,12.4f);park(492,px,py,pz,-pi*.5f);yaw=heading;driving=true;
    stage=FREE;minutes=720;speed=16;msgTime=0;talking=-1;
    u8 intact[sizeof active.mesh];memcpy(intact,active.mesh,sizeof intact);
    auto shot=[](const char* name){
        drawWorld(LookRight);check();capture(name);
    };
    shot("car-intact");minutes=0;drawWorld(0);capture("headlights");minutes=720;
    impact(16,2);assert(damageMask==2&&vehicleHP<maxVehicleHP&&memcmp(intact,active.mesh,sizeof intact));
    impact(18,4);impact(14,1);assert(damageMask==7);shot("car-damage");
    impact(12,4);assert((damageMask>>16)==4&&wreck.parts==4);
    for(int k=0;k<22;k++){
        char name[24];snprintf(name,sizeof name,"panel-%02d",k);
        timeGame+=.08f;shot(name);
        if(k==4)capture("car-flying");
    }
    shot("car-missing");
    unsigned broken=damageMask;
    saveGame();cheats("HESOYAM");assert(!damageMask&&vehicleHP==maxVehicleHP&&!memcmp(intact,active.mesh,sizeof intact));
    restoreGame();assert(damageMask==broken&&vehicleHP<maxVehicleHP);check();
    int cash=money;stars=2;speed=0;
    physics(Action,Action,.06f);assert(money==cash&&damageMask==broken);
    auto garage=logic.garage[0];warp(garage[0],garage[1],garage[2]);driving=true;
    physics(Action,Action,.06f);check();
    assert(money==cash-100&&!damageMask&&vehicleHP==maxVehicleHP&&!stars&&paintJob==1);
    assert(memcmp(intact,active.mesh,sizeof intact));
    memcpy(intact,active.mesh,sizeof intact);
    impact(16,1);cheats("HESOYAM");assert(!memcmp(intact,active.mesh,sizeof intact));
    saveGame();park(411,px,py,pz,0);restoreGame();assert(paintJob==1&&!memcmp(intact,active.mesh,sizeof intact));
    park(492,2495,-1660,12.4f,-pi*.5f);warp(carX,carY,carZ);yaw=heading;driving=true;
    paintJob=1;repaint();shot("respray");
    // Both sides of a traffic collision must retain the hit, even on theft.
    crowd[0]={px-3.85f,py,pz,0,0,1,8,411,trafficHP,true};
    speed=12;ambient(.06f);
    assert(damageMask==1&&crowd[0].dents==8&&crowd[0].hp<trafficHP);
    physics(Use,Use,.06f);assert(!driving);
    yaw=atan2f(crowd[0].x-px,crowd[0].y-py);
    int hp=crowd[0].hp;giveGun(346,20);attack=0;fight(Action,Action);
    assert(crowd[0].hp<hp);
    carX+=10;enterCar();assert(driving&&active.id==411&&damageMask&&vehicleHP<maxVehicleHP);
    saveGame();
    Save legacy;
    memcpy(&legacy,testSave[sequence&1],sizeof legacy);
    legacy.version=3;legacy.condition=735;legacy.respect=6;legacy.check=checkData(legacy);
    memcpy(testSave[sequence&1],&legacy,sizeof legacy);
    restoreGame();assert(stage==HOOD&&vehicleHP==1470&&!damageMask&&goal.x==logic.coords[9]);
    int count=0,panels=0;
    for(int id=400;id<=611;id++){
        u32 row[16];assert(readAt(damageFile,(id-400)*64,row,sizeof row));
        if(!row[15])continue;
        active.id=0;assert(vehicle(active,id));damageMask=0;
        panelDamage(1);
        unsigned parts=reinterpret_cast<u16*>(active.mesh)[5978];
        for(unsigned bit=1;bit<=1024;bit*=2)if(parts&bit){
            for(unsigned mask:{bit,bit|(bit<<16)}){
                panelDamage(mask);drawVehicle(active,px,py,pz,yaw);check();
            }
            panels++;
        }
        count++;
    }
    printf("Damage mesh tests: %d vehicles, %d dented / detached pairs\n",count,panels);
    assert(count==136&&panels>=850);
}
void driveTo(Stage current,float cutoff){
    assert(driving&&stage==current&&path.n);
    int stalled=0;
    for(int k=0;k<12000;k++){
        if(stage!=current||range(goal.x,goal.y)<sq(cutoff)){
            printf("Driven stage %d -> %d, %.1f s, %.1f %.1f, hp %d car %d\n",current,stage,k*.06f,px,py,health,vehicleHP);
            return;
        }
        bool reverse=current==BACK;
        int next=closest+(reverse?-1:1);
        auto p=at(next);
        if(range(p.x,p.y)<sq(3))p=at(next+(reverse?-1:1));
        if(current!=TAIL&&current!=BIKE_CHASE&&range(goal.x,goal.y)<64)p=goal;
        float error=remainderf(atan2f(p.x-px,p.y-py)-yaw,2*pi);
        float desired=fabsf(error)>.48f?2.8f:current==TAIL?10.f:current==BIKE_CHASE?clamp(7.f+(pursuit-closest-2)*1.5f,1.f,10.f):range(goal.x,goal.y)<49?3.f:8.f;
        if(current==BURGER)desired=min(desired,5.5f);
        unsigned command=speed<desired?Gas:speed>desired+2?Hand:0;
        if(current==ESCAPE&&k==192)command|=AimKey;
        if(fabsf(error)>.055f)command|=error>0?Right:Left;
        if(k%48==0){frame(command);if(current==UNDERPASS&&k==240)capture("riders");}
        else{
            timeGame+=.06f;hurt-=.06f;attack-=.06f;msgTime-=.06f;
            auto before=stage;
            physics(command,0,.06f);ambient(.06f);mission(.06f,0,command);
            conversation(before);audio(command,.06f);guidance(.06f);check();
        }
        if(current==ESCAPE&&k==192)capture("pursuit");
        if(current==BIKE_CHASE&&k==48)capture("freddy");
        stalled=fabsf(speed)<.05f?stalled+1:0;
        if(stalled>18){
            printf("Blocked: stage %d pos %.2f %.2f h %.2f speed %.2f target %.2f %.2f waypoint %d\n",
                   current,px,py,pz,speed,p.x,p.y,closest);
            printf("yaw %.2f grade %.2f\n",yaw,motorState.grade);
            for(int j=0;j<trafficCount;j++){
                auto& q=crowd[j];
                printf("traffic %d hp%d %.2f %.2f %.2f dir %.2f wait %.2f v%.1f\n",j,q.hp,q.x,q.y,q.z,q.angle,drivers[j].wait,drivers[j].velocity);
            }
            break;
        }
    }
    assert(false);
}
unsigned turnTo(Point p,unsigned advance){
    float error=remainderf(atan2f(p.x-px,p.y-py)-yaw,2*pi);
    unsigned buttons=fabsf(error)>.067f?(error>0?Right:Left):0;
    return buttons|(fabsf(error)<.32f?advance:0);
}
void walkTo(Stage current,float cutoff,bool toCar=false){
    for(int k=0;k<2200;k++){
        Point dest=toCar?Point{carX,carY}:goal;
        if(stage!=current||range(dest.x,dest.y)<sq(cutoff)){
            printf("Walked stage %d, %.1f s, %.1f %.1f\n",current,k*.06f,px,py);
            return;
        }
        Point p=toCar||range(dest.x,dest.y)<100?dest:at(closest+1);
        frame(turnTo(p,Gas|Hand));
    }
    printf("Walk blocked %d at %.2f %.2f, goal %.1f %.1f waypoint %d\n",stage,px,py,goal.x,goal.y,closest);
    assert(false);
}
void brawl(Stage encounter){
    for(int i=0;i<520&&stage==encounter;i++){
        frame(Action|turnTo(goal,range(goal.x,goal.y)>4?Gas:0));
        if(i==10)capture(encounter==DEALER?"dealer":"den");
    }
    printf("Brawl %d -> %d, health %d, Ryder %d\n",encounter,stage,health,crew[0].hp);
    if(stage==encounter){
        printf("CJ %.2f %.2f %.2f looking %.2f\n",px,py,pz,yaw);
        for(auto& c:crew)printf("NPC %d HP %d at %.2f %.2f %.2f\n",c.model,c.hp,c.x,c.y,c.z);
    }
    assert(stage==(encounter==DEALER?DEN:HOMEWARD));
}
void travelTest(){
    stage=FREE;warp(2495,-1660,12.4f);yaw=-pi*.5f;minutes=720;
    cheats("CAR585");assert(active.id==585);
    cheats("CAR586");assert(active.id==586&&active.kind==1);
    cheats("OHDUDE");frame(Use);assert(driving&&active.id==425);
    float z=pz;
    for(int i=0;i<38;i++)frame(Jump);
    assert(pz>z+12);frame(Gas);capture("hunter");
    frame(Use);assert(driving);
    for(int i=0;i<70;i++)frame(Hand);
    assert(pz<z+2);
    warp(1490,-2510,13);yaw=pi*.5f;check();cheats("JUMPJET");frame(Use);
    assert(driving&&active.id==520);z=pz;
    for(int i=0;i<66;i++)frame(Gas|Jump);
    printf("Hydra altitude %.1f / runway %.1f speed %.1f\n",pz,z,speed);
    assert(pz>z+6);capture("hydra");
    cheats("CAR446");float y=py;
    for(int i=0;i<90;i++)frame(Gas);
    assert(active.id==446&&driving&&py>y+18&&fabsf(pz)<.1f);capture("boat");
    for(const char* code:{"CAR538","CAR449"}){
        cheats(code);assert(driving&&active.kind==6);float x=px,y0=py;
        for(int i=0;i<100;i++)frame(Gas);
        assert(sq(x-px)+sq(y0-py)>sq(20));
        frame();capture(active.id==449?"tram":"train");
        int segment=railIndex;float along=railDistance;
        languageMode=English;applyLanguage();saveGame();railIndex=0;sequence=0;options[3]=false;restoreGame();loadLanguage();
        assert(railIndex==segment&&railDistance==along&&options[3]);
    }
    warp(2495,-1660,12.4f);yaw=-pi*.5f;cheats("CAR403");frame(Use);
    cheats("CAR435");assert(towModel==435);frame(Gas);capture("truck");
    frame(Horn);assert(!towModel);
    puts("PASS: 212 meshes, helicopter, plane, boat, rail loops, trailer, language restore");
}
void roadTests(){
    emptyRoads=false;
    stage=FREE;active.id=0;armed=false;talking=-1;stars=0;msgTime=0;forcedWeather=0;minutes=740;camMode=0;
    int shots=0;
    auto film=[&](unsigned keys){
        char name[24];snprintf(name,sizeof name,"drive-%03d",shots++);
        timeGame+=.08f;drawWorld(keys);check();capture(name);
    };
    warp(1594,-1685,5);yaw=0;
    assert(fabsf(pz-5)<.2f);
    for(int i=0;i<60;i++)physics(Gas,0,.08f);
    assert(py>-1675&&pz<6);
    warp(1594,-1685,27.5f);yaw=0;
    assert(pz>27);
    physics(Gas|WTap,Gas,.08f);assert(speed==2.3f);
    physics(0,0,.08f);physics(Gas|WTap,Gas,.08f);assert(speed>7);
    for(int i=0;i<28;i++){
        physics(Gas,i==12?Jump:0,.08f);film(LookLeft);
        if(i==6)capture("sprint");
        if(i==16){assert(jump>.7f);capture("leap");}
    }
    assert(py>-1670&&pz>27&&speed>7&&!jump);
    physics(0,0,.08f);physics(Gas|WPair,0,.08f);assert(speed>7);
    physics(0,0,.08f);
    for(int i=0;i<7;i++)physics(0,0,.08f);
    physics(Gas|WTap,Gas,.08f);assert(speed<3);
    warp(1594,-1685,27.5f);park(492,px,py,pz,0);driving=true;yaw=0;
    for(int i=0;i<35;i++)physics(Gas,0,.08f);
    assert(py>-1660&&pz>27);
    printf("Bridge: lower and upper walk, car on deck at %.1f %.1f %.1f\n",px,py,pz);
    for(auto& bike:bikes){
        warp(1594,-1685,27.5f);park(bike.id,px,py,pz,0);driving=true;yaw=0;
        bool cycle=active.kind==2;
        for(int i=0;i<32;i++){
            unsigned cmd=Gas|(i?0:WPair)|(i>=19&&i<24&&!cycle?Right:0)|(i>23&&!cycle?Kick:0);
            physics(cmd,i==13&&cycle?Jump:0,.08f);
            if(bike.id==481||bike.id==461){
                film(i<23&&!cycle?0:LookLeft);
                if(i==17&&cycle)capture("bunny");
                if(i==22&&!cycle)capture("bank");
                if(i==30&&!cycle)capture("wheelie");
            }
            if(i==17&&cycle)assert(jump>.38f);
            if(i==22&&!cycle)assert(motorState.roll<-.2f&&yaw>0);
            if(i==30&&!cycle)assert(motorState.pitch>.2f);
        }
        float v=speed;assert(v>4&&!jump);
        physics(Brake,Brake,.1f);assert(speed<v);
        drawWorld(LookRight);check();
    }
    warp(1594,-1630,27.5f);active.id=0;yaw=pi;
    bool found=false;
    for(auto& c:cells)for(unsigned j=0;j<c.lines&&!found;j++){
        auto r=c.roads[j];
        if(r[7]!=2)continue;
        float x=X+int(c.id%N)*S+24+(r[0]-128)*.5f,y=Y+int(c.id/N)*S+24+(r[1]-128)*.5f;
        if(sq(x-1594)+sq(y+1635)>1||r[4]>r[1])continue;
        for(int k=0;k<2;k++){
            auto& p=crowd[k];p.vehicle=true;p.model=k?492:411;p.hp=160;
            drivers[k]={0,0,6,0,k};
            assert(lane(p,drivers[k],c,r,0,true));
        }
        found=true;
    }
    assert(found&&fabsf(crowd[0].x-crowd[1].x)>3);
    for(int i=0;i<30;i++){
        for(int k=0;k<2;k++)driveTraffic(crowd[k],k,.08f);
        assert(!Body(crowd[0]).touches(Body(crowd[1])));
        film(0);if(i==2)capture("lanes");
    }
    assert(crowd[0].y<-1648&&crowd[1].y<-1648);
    auto& a=crowd[0];auto& b=crowd[1];
    b=a;b.y-=16;b.hp=1;
    for(int i=0;i<60;i++){
        driveTraffic(a,0,.08f);
        assert(!Body(a).touches(Body(b)));
    }
    assert(a.y<b.y&&fabsf(a.x-b.x)>3);
    b=a;b.y-=11;b.hp=1;drivers[0].velocity=17;drivers[0].twoLanes=false;
    for(int i=0;i<20;i++){driveTraffic(a,0,.14f);assert(!Body(a).touches(Body(b)));}
    assert(drivers[0].velocity<.1f);
    b.angle=pi*.5f;b.x=a.x+3;b.y=a.y;assert(Body(a).touches(Body(b)));
    b.z+=5;assert(!Body(a).touches(Body(b)));
    warp(1594,-1640,27.5f);park(411,px,py,pz,pi);driving=true;yaw=pi;speed=48;
    crowd[0]={px,py-7,pz,pi*.5f,1,0,30,492,160,true};
    physics(Gas,0,.14f);
    assert(speed<=0&&damageMask&&crowd[0].dents&&!Body(px,py,pz,yaw,411).touches(Body(crowd[0])));
    active.id=0;
    int pairs=0,moving=0;
    for(Point pt: {Point{2342,-1520},Point{1594,-1650},Point{2495,-1660},Point{-1966,137},Point{2052,1353}}){
        warp(pt.x,pt.y,12.5f);
        for(int i=0;i<800;i++){
            timeGame+=.08f;ambient(.08f);
            for(int j=0;j<trafficCount;j++)if(crowd[j].hp){
                moving+=drivers[j].velocity>2;
                for(int l=0;l<j;l++)if(crowd[l].hp){
                    assert(!Body(crowd[j]).touches(Body(crowd[l])));pairs++;
                }
            }
        }
    }
    printf("Traffic: %d clear pairs, %d moving samples\n",pairs,moving);
    assert(pairs>10000&&moving>4000);
    check();puts("PASS: W/WPair, 13 bikes, real highway lanes, braking, crossing, 48 m/s impact");
}
void effectsTest(){
    Channel test{};
    int block[1280]={};
    for(int id=1;id<=83;id++){
        test.play(id);check();
        int peak=0;
        do{
            memset(block,0,sizeof block);test.mix(block,1280,1);check();
            for(int v:block)peak=max(peak,abs(v));
        }while(test.id);
        assert(peak>400);
        if(id>=27){
            test.play(id);test.pos=256*(test.len-2);test.mix(block,1280,1,428,true);
            assert(test.id==id&&test.pos/256<test.len);check();
        }
    }
    effect=6;options[1]=false;audio(0,.08f,true);
    for(int i=0;i<2560;i++)assert(!samples[i]);
    options[1]=true;oneShot={};
    puts("PASS: 83 PCM clips, loop wrap, menu mute");
}
int main(){
    setbuf(stdout,nullptr);
    if(getenv("SA_ROADS")){init();check();roadTests();return 0;}
    loading(16);capture("title");loading(76);capture("loading");
    frame();assert(screenId==0);frame(Start);assert(movie&&sceneIndex==13);
    int played=0;
    while(movie){
        int id=sceneIndex;frame();
        if(movie&&sceneIndex==id){
            played++;if(id==14&&sceneFrame==331)capture("opening");
        }
    }
    assert(played==1302);frame();assert(menuPage==1);capture("menu");
    frame(Gas);frame();frame(Start);assert(menuPage==3);capture("options");
    frame();frame(Start);assert(!options[0]);frame();frame(Start);frame();
    for(int i=0;i<3;i++){frame(Brake);frame();}
    capture("system-ru");
    frame(Right);assert(options[3]);capture("english");frame();
    frame(Right);assert(!options[3]);capture("russian");frame();
#ifndef DECK_LOCALE_PROBE
    mockLocale=English;loadLanguage();assert(!options[3]&&languageMode==Russian&&!sequence);
    frame(Start);frame();assert(languageMode==Automatic&&options[3]);capture("system-en");
    mockLocale=Russian;loadLanguage();assert(languageMode==Automatic&&!options[3]);
    mockLocale=0;loadLanguage();assert(!options[3]);
    for(auto& pair:translations){
        assert(!strcmp(tr(pair.en),pair.ru)&&strlen(pair.ru)<=37);
        for(const char* c=pair.ru;*c;c++)assert(u8(*c)<96||(u8(*c)>=128&&u8(*c)<160));
    }
    puts("PASS: Deck automatic, RU/EN override before first save, labels");
#endif
    frame(Pause);frame(Gas);frame();frame(Gas);frame(Start);assert(movie);
    movies();speechTest();effectsTest();
    // The mission waypoint follower steers along a fixed line, without
    // overtaking. Exercise random traffic independently in roadTests().
    emptyRoads=true;
    for(int i=0;i<90;i++)frame();
    printf("INTRO: %.2f %.2f %.2f, %s, %d dollars, pc %d\n",px,py,pz,active.name,money,vm.pc);
    assert(stage==INTRO&&active.id==481&&money==350&&fabsf(px-2239.37f)<.1f);
    capture("intro");
    for(int i=0;i<14;i++)frame(Gas|Hand);
    frame(Use);assert(driving);
    for(int i=0;i<16;i++)frame(Gas|(i==5||i==6||i==7?Right:0));
    printf("Mounted at %.2f %.2f facing %.2f, stage %d\n",px,py,yaw,stage);
    assert(stage==HOME);capture("bmx");
    driveTo(HOME,2.4f);
    printf("BMX ride: %.2f %.2f, %d script steps\n",px,py,scriptSteps);
    assert(range(goal.x,goal.y)<9);
    frame(Pause);capture("pause");frame(Map);capture("map");frame();
    frame(Action);frame();assert(zoomMap);capture("district");
    frame(Use);frame();assert(mapFilter==1);capture("food");
    int col=mapCol;frame(Left);frame();assert(mapCol==col-1);frame(Brake);frame();capture("food");frame(Pause);
    frame();frame(Pause);
    for(int i=0;i<3;i++){frame(Brake);frame();}
    frame(Start);assert(menuPage==5);capture("stats");frame(Pause);frame(Gas);frame(Start);
    assert(menuPage==4);capture("briefs");frame(Pause);frame();frame(Pause);
    frame(Use);assert(!driving);
    frame(SaveGame);float oldX=px;money=1;frame();frame(SaveGame);
    testSave[sequence&1][20]^=1;frame(Reload);
    assert(px==oldX&&money==350&&stage==HOME);
    // Position fixtures only for on-foot contacts and individual shop actions.
    atGoal(12.5f);assert(stage==BIKES);capture("cemetery");
    frame(Use);driveTo(UNDERPASS,0);driveTo(GROVE,0);
    assert(stage==RYDER&&respect==3);
    atGoal(12.5f);assert(stage==PICADOR&&active.id==600);
    warp(carX,carY,carZ);frame(Use);assert(stage==BARBER&&talking>=0);capture("picador");
    driveTo(BARBER,6);frame(Use);assert(stage==HAIR);
    warp(2073,-1794,12.5f);yaw=-1.38f;frame();capture("barber-arrow");
    useDoor(true);assert(room>=0);capture("shop");
    frame(Action);assert(stage==PIZZA);useDoor();
    warp(2103,-1806,12.5f);frame();useDoor();assert(room>=0);capture("pizza");
    frame(Action);assert(stage==BACK);useDoor();
    warp(carX,carY,carZ);frame(Use);driveTo(BACK,0);assert(stage==SWEET);
    atGoal(12.75f);assert(stage==GREENWOOD);
    warp(carX,carY,carZ);frame(Use);assert(stage==IDLEWOOD);
    atGoal(12.5f);assert(stage==TAG1);
    for(int i=0;i<5;i++){
        if(stage==EAST)atGoal(23);
        assert(spraying());auto t=logic.tags[nearestTag(goal)];
        warp(t[0]-1,t[1],t[2]-1);
        for(int j=0;j<24;j++)frame(Action);
    }
    assert(tagCount==6&&stage==RETURN);
    atGoal(12.5f);assert(stage==HOOD&&respect==6);
    atGoal(13);assert(stage==BDUP&&active.id==492);
    walkTo(BDUP,1.8f,true);frame(Use);driveTo(BDUP,4);
    if(!movie)frame();
    assert(movie&&sceneIndex==7);frame(Pause);frame();assert(stage==DEALER);
    walkTo(DEALER,5);
    brawl(DEALER);
    walkTo(DEN,.85f);useDoor();assert(room>=0&&stage==CLEAR_DEN);
    brawl(CLEAR_DEN);useDoor();assert(room<0);
    walkTo(HOMEWARD,0);assert(stage==DRIVE_THRU&&respect==9);
    atGoal(13);assert(stage==ORDER);walkTo(ORDER,1.8f,true);frame(Use);driveTo(ORDER,0);
    assert(movie&&sceneIndex==9);frame(Pause);frame();assert(stage==TAIL);capture("ballas");
    driveTo(TAIL,0);assert(stage==DROP_CREW);driveTo(DROP_CREW,0);driveTo(DROP_SMOKE,0);
    assert(stage==NINES&&respect==14);printf("Drive Thru passed, cash %d\n",money);
    atGoal(13);assert(stage==EMMET);walkTo(EMMET,1.8f,true);frame(Use);driveTo(EMMET,0);
    assert(movie&&sceneIndex==11);frame(Pause);frame();assert(stage==RANGE1);
    for(int i=0;i<900&&atRange();i++){
        if(i==6){frame(SaveGame);frame(Reload);assert(armed);capture("range");}
        int b=0;while(!(targets&(1<<b)))b++;
        auto t=stage==TANK?tank:bottles[b];
        unsigned command=turnTo({t.x,t.y},0);frame(command?command:Action);
        if(stage==TANK)capture("tank");
    }
    assert(stage==LEAVE_RANGE);capture("blast");walkTo(LEAVE_RANGE,2,true);frame(Use);driveTo(SMOKE_HOME,0);
    walkTo(BINCO,0);assert(stage==CHANGE);walkTo(CHANGE,3);useDoor();
    assert(room==25);frame(Action);assert(greenShirt);useDoor();assert(stage==DRIVE_BY&&respect==18);
    frame(SaveGame);frame(Reload);assert(greenShirt);capture("binco");
    printf("Nines and AKs passed, respect %d\n",respect);
    atGoal(13);assert(stage==ROLLIN);walkTo(ROLLIN,2,true);frame(Use);driveTo(ROLLIN,0);
    for(int i=0;i<4;i++){
        assert(stage==WAVE1+i);driveTo(stage,0);
    }
    assert(stage==RESPRAY&&stars==2);driveTo(RESPRAY,4);
    for(int i=0;i<30&&speed>1;i++)frame(Hand);
    int paid=money;frame(Action);assert(stage==GETAWAY&&!stars&&money==paid);
    driveTo(GETAWAY,0);assert(stage==SWEETS_GIRL&&respect==24&&money>=paid+500);
    printf("Drive-By passed, cash %d respect %d\n",money,respect);
    atGoal(13);assert(stage==SEVILLE&&fourDoors(492)&&!fourDoors(411));
    walkTo(SEVILLE,2,true);frame(Use);driveTo(SEVILLE,0);
    assert(stage==SIEGE);driveTo(SIEGE,9);
    frame(Use);assert(!driving);
    for(int i=0;i<500&&stage==SIEGE;i++){
        if(i==6){frame(SaveGame);frame(Reload);capture("seville");}
        unsigned action=turnTo(goal,0);
        frame(action?action:Action);
    }
    printf("Seville stage %d, targets %d ammo %d health %d Sweet %d\n",stage,targets,ammo,health,enemyHP);
    assert(stage==FOUR_DOORS);
    frame(Use);driveTo(FOUR_DOORS,0);assert(stage==BOARDING);
    frame();capture("pickup");
    for(int i=0;i<68;i++)frame();
    assert(crew[2].x>2769&&crew[3].x>2762);
    capture("intercept");
    frame();
    assert(stage==ESCAPE);driveTo(ESCAPE,0);assert(stage==CESAR&&respect==31);
    printf("Sweet's Girl passed, respect %d\n",respect);
    atGoal(13);assert(stage==WILLOW);
    walkTo(WILLOW,2,true);frame(Use);driveTo(WILLOW,0);assert(stage==SAVANNA);
    walkTo(SAVANNA,2,true);frame(Use);driveTo(UNITY,0);assert(stage==BET);
    int purse=money;
    frame(Action);assert(stage==BOUNCE);
    for(int i=0;i<700&&stage==BOUNCE;i++)frame();
    assert(stage==BET&&money==purse-50);
    frame(Right);frame(Action);assert(stage==BOUNCE&&exchange==100);
    for(int k=0;k<700&&stage==BOUNCE;k++){
        if(k==70){frame(SaveGame);frame(Reload);capture("bounce");}
        frame(targets<32&&pursuit/16>=cues[targets].ms?arrows[cues[targets].key]:0);
    }
    assert(stage==OG_LOC&&movie&&sceneIndex==18&&money==purse+50);
    frame(Pause);frame();printf("Cesar Vialpando passed, score %d, cash %d\n",enemyHP,money);
    atGoal(12.55f);assert(stage==LSPD);walkTo(LSPD,2,true);frame(Use);
    driveTo(LSPD,0);assert(stage==FREDDY&&movie&&sceneIndex==20);
    frame(Pause);frame();driveTo(FREDDY,0);assert(stage==PCJ);
    walkTo(PCJ,4.7f,true);frame(Use);driveTo(BIKE_CHASE,0);assert(stage==VAGOS);
    frame(Use);
    for(int k=0;k<1000&&stage==VAGOS;k++){
        if(k==6){frame(SaveGame);frame(Reload);capture("gang");}
        unsigned action=turnTo(goal,0);
        frame(action?action:range(goal.x,goal.y)>sq(armed?22:2)?Gas|Hand:Action);
    }
    assert(stage==BURGER);walkTo(BURGER,2,true);frame(Use);driveTo(BURGER,0);
    assert(stage==RUNNING&&respect==36);puts("OG Loc passed");
    atGoal(12.55f);assert(stage==JEFFERSON);
    walkTo(JEFFERSON,2,true);frame(Use);driveTo(JEFFERSON,0);assert(stage==RUNNER&&movie&&sceneIndex==22);
    frame(Pause);frame();frame(SaveGame);frame(Reload);
    for(int k=0;k<1500&&stage==RUNNER;k++){
        unsigned action=turnTo(goal,0);
        frame(action?action:range(goal.x,goal.y)>sq(armed?22:2)?Gas|Hand:Action);
        if(k==21)capture("running");
    }
    assert(stage==FREE&&respect==39);puts("Running Dog passed, respect 39");
    // Approach the Johnson house on foot; holding W across the transition
    // must not immediately take CJ back through the doorway.
    auto& house=doors[26];assert(house.kind==2);
    warp(house.x,house.y+1.6f,house.z);yaw=pi;frame();
    for(int i=0;i<20&&!passage.time;i++)frame(Gas);
    assert(passage.time&&passage.index==26);
    for(int i=0;i<28;i++)frame(Gas);
    assert(room==26&&!passage.time);frame();useDoor();assert(room<0);
    puts("PASS: Johnson house auto-entry and manual exit");
    printf("Adapters: %d doors, %d indexed generators and pickups\n",doorCount,objectIndex[1024]);
    int covered=0,entered=0;
    for(int i=0;i<doorCount;i++){
        auto& d=doors[i];warp(d.x,d.y,d.z);doorsNear(DoorKey);
        while(passage.time)doorStep(.06f);
        check();
        if(room>=0){
            entered++;
            if(fabsf(ground(d.u,d.v)-24)<1.6f)covered++;
            doorsNear(DoorKey);while(passage.time)doorStep(.06f);
            check();assert(room==-1);
        }
    }
    printf("Interior entry and exit: %d, original floor: %d\n",entered,covered);
    assert(entered==doorCount);
    for(int id=400;id<=611;id++){
        assert(vehicle(active,id));model(active.mesh,sizeof active.mesh,0,0,0,0);check();
    }
    for(int j=1;j<N-1;j++)for(int i=1;i<N-1;i++){
        warp(X+i*S+24,Y+j*S+24,12);check();
    }
    msgTime=0;talking=-1;
    for(auto p:{Point{2495,-1660},Point{-1966,137},Point{2052,1353},Point{-2353,2387}}){
        warp(p.x,p.y,12);pz=ground(px,py);yaw=-pi*.5f;
        printf("world %.1f %.1f floor %.1f\n",px,py,pz);
        assert(pz>-80);frame();capture(px>2400?"grove":px>0?"vegas":py>2000?"country":"sf");
    }
    frame(Pause);frame(Reset);assert(movie);frame(Pause);assert(!movie);frame(Map);frame(Start);assert(stage==FREE&&!paused);
    frame();cheats("HESOYAM");assert(armor==100&&money>=250000);
    cheats("LXGIWYL");assert(armed&&weapon==346&&ammo==100);
    cheats("BRINGITON");assert(stars==6);frame();capture("cheat");
    cheats("AEZAKMI");crime(1);assert(!stars);cheats("AIWPRTON");assert(active.id==432);
    cheats("FULLCLIP");frame(Action);assert(ammo==100);frame(NextWeapon);assert(weapon==349);
    frame(SaveGame);frame();frame(Reload);assert(rounds[1]==100&&!endless);
    warp(2495,-1660,12.4f);park(411,px,py,pz,0);driving=true;
    for(int i=0;i<250;i++)transmission(Gas,0,1,.02f);
    assert(motorState.gear>=2&&speed>18);
    float v=speed;transmission(Hand,1,0,.02f);assert(speed<v&&motorState.slide<0);
    lightingTest();crashTest();travelTest();roadTests();
    puts("PASS: INTRO, INT, vehicles, save recovery, mission adapters, interior and state streaming");
    return 0;
}
