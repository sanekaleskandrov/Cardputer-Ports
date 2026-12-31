const char* out;
void snap(const char* name){
    assert(!failed);
    char path[512];snprintf(path,sizeof path,"%s/%s.rgb",out,name);
    auto fp=fopen(path,"wb");assert(fp&&fwrite(screen,1,sizeof screen,fp)==sizeof screen);fclose(fp);
}
void press(unsigned key){tick(key,.05f);tick(0,.05f);}
void wait(int n,unsigned key=0){while(n--)tick(key,.05f);}
void movie(int n,unsigned key=0){
    static int sequence;
    for(int i=0;i<n;i++){
        tick(key,.08f);char name[24];snprintf(name,sizeof name,"trip%03d",sequence++);snap(name);
    }
}
void catalogueTest(){
    show(Album);shown=-1;
    for(int k=0;k<4;k++){
        int frames=0;
        for(unsigned j=0;j<banks[k].count;j++){
            Row a;assert(record(k,j,a));
            for(int t=0;t<a.frames;t++){
                assert(frame(k,a,t,depth,sizeof depth));frames++;
                if(k==2)continue;
                auto p=(u16*)depth;auto f=p+2+p[0]*3;
                assert(a.bytes/a.frames<=28000);
                bool visible=false;
                for(int l=0;l<p[1];l++,f+=4){
                    assert(f[0]<p[0]&&f[1]<p[0]&&f[2]<p[0]);
                    if(visible)continue;
                    auto v=(int16_t*)(p+2);
                    auto a=v+f[0]*3,b=v+f[1]*3,c=v+f[2]*3;
                    for(int u=0;u<3;u++){
                        int w=(u+1)%3;
                        if(int64_t(a[u]-b[u])*(c[w]-b[w])!=int64_t(a[w]-b[w])*(c[u]-b[u]))visible=true;
                    }
                }
                assert(visible);
            }
        }
        printf("Bank %d: %u records / %d frames OK\n",k,banks[k].count,frames);
    }
    for(int i=0;i<nCars;i++){
        vehicle=i;show(Setup);anim=0;tick(0,.05f);assert(!failed);
        char shot[24];snprintf(shot,sizeof shot,"model%02d",i);snap(shot);
        if(i==1)snap("car02");
        if(i==23)snap("bus");
        s.vehicle=i;s.inside=0;s.engine=0;s.v=0;s.health=100;
        s.px=s.x-3.1f;s.pz=s.z-3.3f;s.look=.76f;s.door=s.hood=s.trunk=1;
        resumeGame();tick(0,.05f);
        if(i==1)snap("hinges");
        if(i){
            auto b=(u16*)vehicleCache.bytes;
            auto f=b+2+b[0]*3;
            for(int j=0;j<b[1];j++,f+=4){
                assert(rig.joint[f[0]]<24);
                assert(rig.joint[f[0]]==rig.joint[f[1]]&&rig.joint[f[1]]==rig.joint[f[2]]);
            }
        }
        press(Use);if(!s.inside){s.px=s.x-1;s.pz=s.z;press(Use);}
        s.cam=1;press(Reset);s.brake=0;wait(7,Gas);assert(s.v>0&&!failed);
    }
    printf("%d vehicle selections, external views and starts OK\n",nCars);
    vehicle=0;show(Album);albumIndex=scene_car02_full;albumKind=0;tick(0,.05f);snap("assembly");
    albumIndex=scene_head_light;tick(0,.05f);snap("lamp");
    albumIndex=scene_car01_fldoor;tick(0,.05f);snap("door");
    albumIndex=scene_bus01_full;tick(0,.05f);snap("coach");
    press(Map);assert(albumKind==1);snap("mesh");press(Map);assert(albumKind==2);snap("texture");
    press(Map);assert(albumKind==3);albumIndex=19;wait(7);snap("rabbit");
    for(int k=0;k<22;k++){albumIndex=k;wait(2);assert(!failed);}
    albumIndex=1;wait(6);snap("bat");
    press(Pause);
}
void testRoad(){
    goal=1;newGame();wait(9,Gas);press(Use);press(Reset);press(Hand);
    assert(s.inside&&s.engine&&!s.brake);
    float best=0;
    for(int i=0;i<8000&&page==Play;i++){
        float target=atan2f(road(s.z+24)-s.x,24);
        float error=target-s.angle-steer*.094f;
        unsigned input=(s.v<25?Gas:0)|(error>.025f?Right:error<-.025f?Left:0);
        drive(input,.05f);best=max(best,fabsf(s.x-road(s.z)));
        if(i%100==0){world();assert(!failed);}
    }
    printf("Trip: %d metres, %.2f litres, %.1f C, %.1f m max road offset\n",metres(),s.fuel,s.temp,best);
    assert(page==Finish&&s.health>0&&s.fuel<3&&s.base==5000);
    tick(0,.05f);snap("finish");
}
void physicsTest(){
    newGame();s.look=0;
    wait(9,AimKey);snap("ball");
    press(Action);assert(s.held==ballID);
    wait(8);snap("hold");
    int seq=0;
    auto film=[&](int count,unsigned keys){
        while(count--){
            tick(keys,.05f);char key[24];snprintf(key,sizeof key,"throw%03d",seq++);snap(key);
        }
    };
    film(12,Action);snap("charge");
    assert(power()>.30f&&power()<.33f);
    film(1,0);auto& ball=bodies[0];
    assert(!s.held&&ball.id==ballID&&ball.vy>0&&ball.vz>9);
    film(4,0);snap("flight");
    film(12,0);assert(ball.y>.11f&&ball.vy>0);
    film(24,0);
    // Drop straight down, then kick it and check a moving body's snapshot.
    newGame();s.look=0;press(Action);press(Action);
    assert(!s.held&&ball.y>1&&ball.vy<0&&ball.vz==0);
    wait(12);press(Duck);assert(ball.vz>8);
    float z=ball.localZ();assert(save());ball={};assert(load(true)&&ball.id==ballID);
    assert(fabsf(ball.localZ()-z)<.01f&&ball.vz>8);
    // A thrown ball rebounds from the parked car, then from a moving bonnet.
    newGame();s.look=0;press(Action);s.px=s.x;s.pz=-4.5f;
    wait(30,Action);assert(power()==1);tick(0,.05f);assert(ball.vz>21);
    tick(0,.05f);assert(ball.vz<0);
    ball.x=s.x;ball.z=1.94f;ball.vx=ball.vy=ball.vz=0;ball.y=.11f;
    s.v=10;s.inside=1;s.brake=0;drive(0,.02f);assert(ball.vz>10&&ball.vy>0);
    newGame();ball.x=-4;ball.z=0;ball.vx=8;
    auto& heavy=*place(firstSupply+Motor,-3.61f,0,0);
    pairContact(ball,heavy);
    assert(ball.vx<0&&heavy.vx>0&&heavy.vx<.1f);
    float unloaded=0;
    for(int j=0;j<2;j++){
        newGame();s.inside=1;s.engine=1;s.brake=0;
        if(j)for(auto& part:s.cargo)part=firstSupply+Motor;
        wait(10,Gas);
        if(!j)unloaded=s.v;else assert(s.v<unloaded*.6f);
    }
    // A rotated wheel keeps rolling while a tool box skids to rest.
    newGame();ball.id=0;
    auto& tire=*place(firstSupply+Spare,-2,0,0);
    auto& box=*place(firstSupply+Tools,-4,0,0);
    tire.vz=box.vz=4;wait(20);assert(tire.vz>3&&box.vz==0&&tire.spin!=0);
    s.px=-3;s.pz=-3.7f;s.look=0;
    place(firstSupply+Petrol,-2.5f,-.5f,1.1f);place(ballID,-3.35f,-.6f,0);
    wait(6,AimKey);snap("loose");
    for(int j=4;j<12;j++)assert(place(j,-10,j*1.5f,0));
    s.held=firstSupply+Motor;press(Action);assert(s.held==firstSupply+Motor);
    s.base=4999000;assert(save());memset(bodies,0,sizeof bodies);assert(load(true));
    s.base=0;assert(fabsf(bodies[11].localZ()-16.5f)<.01f);
    for(auto& b:bodies)assert(b.id);
    puts("Tap/drop, charged throw, bounce, kick, car impact, mass, rolling, load and 12 persistent bodies OK");
    newGame();s.px=lootX(0);s.pz=lootZ(0);press(Job);
    assert(s.held==firstSupply+Petrol&&site->taken&1);
    s.px=s.x-2.8f;s.pz=-1.85f;s.look=.95f;
    wait(20,DoorKey);snap("pour");int left=amount(s.held);
    assert(left>3600&&left<3900&&fabsf(s.fuel+left*.001f-8)<.001f);
    wait(5,CameraKey);assert(amount(s.held)>left);
    press(Collect);press(Action);int can=s.cargo[0];assert(amount(can)<5000&&!s.held);snap("can");
    press(Collect);assert(save());s.cargo[0]=0;assert(load(true)&&s.cargo[0]==can);
    press(Collect);press(Action);press(Collect);press(Job);assert(!s.held&&partial[0]==amount(can));
    s.fuel=29.75f;useItem(Petrol,false);assert(s.bag[0]==1&&partial[0]==amount(can)-250);
    press(Map);press(Job);assert(page==Play&&amount(s.held)==amount(can)-250&&!s.bag[0]);
    press(Action);wait(15);assert(!s.held);press(Action);assert(amount(s.held)==amount(can)-250);
    puts("Partial refuelling, drain, trunk, pack and thrown can retain the remaining liquid OK");
    // Inject an old sector with a held prop, a dropped prop and a distant stop.
    newGame();State old=s;old.held=37;old.dropped=23;old.dropX=-5.5f;old.dropZ=3.25f;
    old.visited[14]={3990,1031,1,0};old.cargo[3]=11;
    Legacy fixture{0x35444c54u,serial+1,old,0};fixture.sum=checksum(fixture);
    memcpy(mock+(fixture.serial&1)*512,&fixture,sizeof fixture);
    assert(load(true)&&rules==7&&s.held==37&&s.cargo[3]==11&&ball.id==23&&ball.x==-5.5f);
    assert(save()&&load(true)&&ball.localZ()==3.25f&&s.visited[14].taken==1031&&s.visited[14].dead);
    puts("Legacy sector upgrade, rules, dropped object and visited stops OK");
    newGame();s.inside=1;s.x=-6;s.z=10;s.v=32;s.brake=0;
    drive(0,.02f);assert(s.v<0&&s.condition<80&&!(s.installed&1));
    assert(bodies[1].id==firstSupply+Spare&&bodies[1].vy>0);
    s.cam=1;tick(0,.05f);snap("crash");
    newGame();s.inside=1;s.v=24;s.brake=0;steer=1;
    drive(Right,.02f);assert(lateral<-.08f);
    float drift=lateral;
    assert(save());lateral=0;assert(load(true)&&fabsf(lateral-drift)<.003f);
    puts("Chassis collision, loose wheel, lateral grip and skid persistence OK");
    newGame();s.px=s.x-2;s.pz=-1;s.look=1;
    for(int id=1;id<=cargoCount;id++)if(usable(id)==Motor){s.held=id;break;}
    assert(s.held);press(CameraKey);assert(s.held);
    togglePart(Motor);assert(!(s.installed&2));press(CameraKey);
    assert(!s.held&&(s.installed&2)&&s.bag[Motor]==1);
    assert(save());u32 first=serial;
    slot=1;newGame();slot=0;assert(load(true));s.fuel=7;assert(save());
    assert((serial&1)!=(first&1));
    mock[512*(serial&1)+50]^=1;assert(load(true)&&s.fuel==3);
    puts("Hand fitting, cross-slot alternation and recovery OK");
}
int main(int argc,char** argv){
    out=argv[1];setbuf(stdout,nullptr);
    tick(0,.05f);assert(page==Title&&!failed);wait(2);snap("title");
    s.lang=1;
    for(int j=0;j<5;j++){
        menuTime=j*20+7;tick(0,.05f);
        const char* shots[]={"garage","bike","desert","sunset","lake"};snap(shots[j]);
    }
    press(Right);assert(page==Rules);snap("rules");
    for(int j=0;j<3;j++){press(Action);press(Brake);}
    assert(selectedRules==7);press(Map);assert(page==Setup);press(Pause);
    press(Brake);press(Start);assert(page==Offline);press(Pause);
    press(Brake);press(Brake);press(Start);assert(page==Options);snap("settings");
    press(Pause);press(Brake);press(Start);assert(page==Credits);snap("credits");
    press(Collect);assert(page==Album);press(Pause);assert(page==Title);
    s.lang=0;menuTime=2;selectedRules=0;
    press(Start);assert(page==Setup);snap("setup");
    press(Start);assert(page==Slots);press(Start);assert(page==Play);snap("spawn");movie(6,Gas);movie(4);
    press(Pause);assert(page==Paused);snap("pause");press(Pause);assert(page==Play);
    press(CameraKey);press(PrevWeapon);press(NextWeapon);wait(10);snap("open");
    press(PrevWeapon);press(NextWeapon);press(Use);press(Reset);press(Hand);
    assert(s.inside&&s.engine&&!s.brake);
    movie(43,Gas);snap("cab");press(CameraKey);movie(38,Gas);snap("road");
    press(CameraKey);movie(27,Gas);snap("side");
    press(SaveGame);auto saved=s;wait(30,Gas);assert(save());mock[(serial&1)*512+18]^=1;
    assert(load(true)&&fabsf(s.z-saved.z)<3);resumeGame();
    printf("Drive, cameras, two-bank recovery, fuel %.2f, v %.2f OK\n",s.fuel,s.v);
    s.clock=18.4f;tick(0,.05f);snap("evening");s.clock=23;s.light=1;tick(0,.05f);snap("night");
    s.clock=10;s.v=0;s.cam=1;s.x=road(482);s.z=482;s.angle=heading(482);tick(0,.05f);snap("station");
    newGame();s.px=lootX(0);s.pz=lootZ(0);press(Action);assert(s.bag[0]==1);
    press(Action);assert(s.bag[0]==1);s.px=s.x-1;s.pz=s.z;press(Map);snap("pack");press(Action);assert(s.fuel==8);
    cursor=Motor;press(Reset|Reload);assert(s.bag[Motor]==1&&!(s.installed&2));press(Action);assert(s.installed&2);press(Map);
    for(int id=1;id<=cargoCount;id++)assert(found.get(id));
    s.px=looseX();s.pz=siteZ+5;press(Action);int souvenir=s.held;assert(souvenir&&!loose());
    s.px=s.x-1;s.pz=s.z;press(Collect);press(Action);assert(!s.held&&s.cargo[0]==souvenir);snap("cargo");
    press(Collect);assert(save());s.cargo[0]=0;assert(load(true)&&s.cargo[0]==souvenir);
    printf("%d roadside pickups, hold, cargo exchange, save and reload OK\n",cargoCount);
    press(Use);assert(s.inside);press(Reset);press(Hand);wait(20,Brake);assert(s.v<0);
    s.health=0;tick(0,.05f);assert(page==Dead);press(Start);
    puts("Pickup once, refill, engine removal / fitting, reverse and death OK");
    for(int i=1;i<3;i++){slot=i;seed=420+i;selectedRules=i==1?7:2;newGame();}
    for(slot=0;slot<3;slot++){
        assert(load(true)&&s.seed==unsigned(slot?420+slot:2412));
        assert(rules==unsigned(slot==0?0:slot==1?7:2));
        if(slot==1){fatigue(10);assert(s.food==100&&s.drink==100);}
    }
    selectedRules=0;
    slot=0;seed=2412;back=Title;show(Slots);tick(0,.05f);snap("slots");puts("Three independent save slots OK");
    catalogueTest();testRoad();physicsTest();
}
