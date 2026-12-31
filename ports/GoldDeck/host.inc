const char* dest;
void snap(const char* label){
    char name[512];snprintf(name,sizeof name,"%s/%s.rgb",dest,label);
    auto fp=fopen(name,"wb");assert(fp);
    auto written=fwrite(screen,1,sizeof screen,fp);assert(written==sizeof screen);fclose(fp);
}
void portrait(Actor& a,const char* label){
    // Choose a reachable camera point with a clear view of the actual map entity.
    auto old=p;int from=-1;float best=10000;
    for(unsigned j=0;j<nodes;j++){
        float x=nx(j)-a.x,y=ny(j)-a.y,z=nav[j].z-a.z;
        float cost=fabsf(distance(x,y)-128)+fabsf(z)*2;
        if(cost>=best||fabsf(z)>30||distance(x,y)<88)continue;
        if(!trace({a.x,a.y,a.z+10},{x,y,z+18}))continue;
        best=cost;from=j;
    }
    if(from>=0){
        p.id=from;p.x=nx(from);p.y=ny(from);p.z=nav[from].z;eye=p.z+28;
        p.yaw=atan2f(a.y-p.y,a.x-p.x);p.pitch=-.18f;
        assert(page());render();hud(0);snap(label);
    }
    p=old;eye=p.z+28;assert(page());
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IONBF,0);
    assert(argc==2);dest=argv[1];
    tick(0,.05f);assert(mode==Menu);snap("menu");
    loading(20);loading(78);snap("loading");title();
    {
        u8 raw[1024]={};
        Save old={0x47533230+CS,17,8,CS,7,10,1u<<8,0,0};
        old.check=old.magic+31*old.version+47*old.level+101*old.side+103*old.wins+107*old.losses+109*old.complete;
        memcpy(raw,&old,32);
        Save recent=old;recent.version++;recent.level=mapCount-1;recent.extra=CS?0:1u<<28;recent.check=checksum(recent);
        memcpy(raw+512,&recent,sizeof recent);
        saved={};readSave(raw);assert(saved.version==18&&saved.level==mapCount-1);
        raw[512+32]^=1;saved={};readSave(raw);assert(saved.version==17&&saved.level==8&&saved.side==CS);
        saved={};
        if(!CS){
            bool visited[mapCount]={};
            for(int i=0;i<mapCount;i++){
                assert(!visited[level]);visited[level]=true;
                int last=level;level=nextSector();assert(nextSector(-1)==last);
            }
            assert(level==26);
        }
    }
    if(CS){
        tick(Start,.05f);assert(mode==Menu&&menuPage==1);snap("setup");
        tick(0,.05f);
    }
    tick(Start,.05f);assert(mode==Playing);snap("start");
    tick(0,.05f);tick(Pause,.05f);assert(mode==Paused);snap("pause");
    tick(0,.05f);tick(Start,.05f);assert(mode==Playing);
    float x=p.x,y=p.y;
    for(int i=0;i<12;i++)tick(Gas,.04f);
    assert(distance(p.x-x,p.y-y)>10);
    int total=0,ladders=0,chargers=0,helpers=0;
    for(int i=0;i<mapCount;i++){
        level=i;start();
        total+=zones;
        printf("%s %u nodes %u zones %d enemies\n",maps[i],nodes,zones,alive);
        assert(mode==Playing&&(alive>0||tram()||story()||ending()));
        if(CS){
            assert(alive==5&&friendsAlive()==5&&botCount==9);
            for(int j=0;j<9;j++){
                assert(teamOf(j)==(j<5?1-side:side));
                for(int k=0;k<j;k++)assert(bots[j].id!=bots[k].id);
                assert(bots[j].id!=p.id);
            }
        }
        for(int j=0;j<botCount;j++)assert(modelSlot[bots[j].kind]<modelCount);
        for(int j=0;j<civilianCount;j++)assert(modelSlot[civilians[j].kind]<modelCount);
        if(!tram()){
            assert(makePath(p.id)==int(nodes));
            if(CS)for(unsigned j=1;j<entities;j++)assert(makePath(ent[j].id)==int(nodes));
            if(story())assert(makePath(taskNode())==int(nodes));
        }
        tick(0,.05f);
        char name[32];snprintf(name,sizeof name,"level%02d",i);snap(name);
        if(i==(CS?15:1)){tick(Map,.05f);assert(mode==Playing);snap(CS?"scoreboard":"radar");}
        if(ending()){
            tick(Action,.05f);assert(mode==Won&&stage==1);snap("accepted");
            start();tick(Hand,.05f);assert(mode==Won&&stage==2);start();
        }
        if(tram()){
            int visits=0;
            for(unsigned k=0;k<nodes;k++){
                rideTime=(k+.01f)*rideSeconds[level-26]/(nodes-1);trainCamera();
                int lastZone=zone;assert(page());
                if(zone!=lastZone||k%8==0){render();visits++;assert(mode==Playing);}
                if(k==nodes/2){snprintf(name,sizeof name,"train%d",i);snap(name);}
            }
            assert(visits>0);ride(0,Action,.05f);assert(level==(i==31?20:i+1));continue;
        }
        auto place=[](int j){p.id=j;p.x=nx(j);p.y=ny(j);p.z=nav[j].z;assert(page());};
        for(unsigned j=1;j<entities;j++){
            auto e=ent[j];
            if(e.type==30){
                for(int end:{int(e.id),int(e.angle)}){
                    place(end);int target=neighbor(end,4);assert(target>=0&&neighbor(target,4)==end);
                    assert(ladder()==end);
                    makePath(target);assert(nav[end].path==4);
                    move(Collect,Collect,.05f);
                    for(int t=0;t<200&&climbTo>=0;t++){move(0,0,.1f);assert(page());}
                    assert(p.id==target&&climbTo<0);
                }
                ladders++;
            }
            if(e.type==33||e.type==34){
                place(e.id);p.hp=p.armor=10;
                int k=station();assert(k>=0);int n=ent[k].angle;
                support(Action,Action,.1f);
                assert(p.hp+p.armor==21&&ent[k].angle==n-1);chargers++;
            }
        }
        if(combat()&&civilianCount){
            auto& a=civilians[0];place(a.id);p.armor=100;p.hp=a.kind==13?50:100;
            if(station()<0){
                support(Action,Action,.05f);assert(a.hp==1);
                if(a.kind==13)assert(p.hp==75);
                if(i==1)portrait(a,"scientist");
                helpers++;
            }
        }
        for(unsigned j=0;j<zones;j++){
            auto& a=pages[j];unsigned k=0;
            while(k<nodes&&(floorf(nx(k)/384)!=a.x||floorf(ny(k)/384)!=a.y||floorf(nav[k].z/256.f)!=a.z))k++;
            assert(k<nodes);p.id=k;p.x=nx(k);p.y=ny(k);eye=nav[k].z+28;
            assert(page());render();assert(mode==Playing);
        }
    }
    level=0;side=0;start();tick(0,.05f);
    if(CS){tick(AimKey,.05f);assert(shop==1);snap("buy");tick(Start,.05f);assert(p.gun==1&&money==1000);}
    for(int i=0;i<5;i++)tick(0,.05f);
    tick(Hand,.05f);assert(p.clip[p.gun]<guns[p.gun].clip);snap("fire");
    tick(Reload,.05f);assert(p.reload>0);
    for(int i=0;i<33;i++)tick(0,.1f);
    assert(!p.reload&&p.clip[p.gun]==guns[p.gun].clip);
    if(CS){
        for(int team=0;team<=1;team++){
            side=team;start();int k=ent[2].id;
            if(side){
                assert(!kit&&interactionTime()==10);
                buy(slots+1);assert(kit&&money==3300);
            }
            p.x=nx(k);p.y=ny(k);p.z=nav[k].z;p.id=k;
            if(side)bomb=k;
            for(int i=0;i<(side?52:32)&&mode==Playing;i++)tick(Action,.1f);
            assert(side?mode==Won:bomb==k);
            if(!side){snap("planted");timeLeft=.01f;tick(0,.05f);assert(mode==Won);}
        }
        start(true);assert(kit);finish(false);start(true);assert(!kit);
        bomb=p.id;botCount=0;alive=1;
        for(int i=0;i<99;i++)objectives(Action,.1f);
        assert(mode==Playing);
        objectives(Action,.11f);assert(mode==Won);
    }
    side=0;start();tick(0,.05f);
    int far=p.id,dir=0;
    for(int j=0;j<4;j++){
        int id=p.id;
        for(int k=0;k<6;k++){int b=neighbor(id,j);if(b<0)break;id=b;}
        if(range(id)>range(far)){far=id;dir=j;}
    }
    assert(far!=p.id);p.yaw=(dir==0?0:dir==1?180:dir==2?90:-90)*rad;
    botCount=0;spawn(0,far);alive=1;
    if(CS)buy(1);
    bots[0].angle=p.yaw+180*rad;bots[0].attack=.2f;hintTime=0;
    tick(0,.05f);snap("encounter");
    for(int i=0;i<80&&mode==Playing;i++)tick(Hand,.05f);
    assert(frags==1&&mode==Won);snap("victory");
    start();
    for(int id=0;id<slots;id++){
        owns|=1<<id;switchGun(id);p.cycle=0;shot={};
        shoot();render();assert(mode==Playing&&view/10==id);
        if(!meleeWeapon())assert(p.clip[id]==guns[id].clip-1);
        if(hasScope()){scoped=true;render();assert(focal>80);scoped=false;}
        if(shot.t>0){for(int k=0;k<30&&shot.t>0;k++)projectiles(.1f);assert(shot.t<=0);p.hp=100;}
    }
    if(!CS){
        level=20;start();
        for(int i=20;i<=25;i++){
            assert(level==i&&story()&&stageCount>0);
            while(stage<stageCount){
                assert(route==taskNode());int steps=0;
                while(p.id!=taskNode()){
                    int dir=nav[p.id].path;assert(dir<4&&steps++<int(nodes));
                    p.id=neighbor(p.id,dir);assert(p.id>=0);
                }
                p.x=nx(p.id);p.y=ny(p.id);p.z=nav[p.id].z;
                tick(0,.05f);tick(Action,.05f);
                if(level==24&&cutscene>0){
                    for(int i=0;i<22;i++)tick(0,.1f);
                    snap("cascade");
                }
            }
            lab(0,8);
        }
        assert(level==0&&mode==Playing);
        switchGun(2);tick(CameraKey,.1f);tick(CameraKey,.1f);
        assert(launcher==2&&shot.kind==2&&shot.t>0&&view/10==slots);
        switchGun(3);tick(0,.1f);tick(CameraKey,.1f);
        assert(p.clip[3]==6&&view/10==slots+1);
        level=59;start();tick(0,.04f);
        for(int i=0;i<8;i++)tick(Hand,.1f);
        assert(bots[0].hp<npcHP[12]);
        switchGun(8);p.pitch=.38f;
        for(int i=0;i<130&&mode==Playing;i++)tick(Hand,.1f);
        assert(mode==Won&&(saved.extra&(1u<<27)));
        tick(Start,.05f);assert(ending()&&mode==Playing);
    }else{
        for(int id:{0,13}){
            start();owns|=1<<id;switchGun(id);tick(0,.1f);tick(CameraKey,.1f);
            assert(triple());tick(0,.1f);tick(0,.1f);tick(0,.1f);tick(Hand,.05f);
            for(int k=0;k<6;k++)tick(0,.06f);
            assert(!burstLeft&&p.clip[id]==guns[id].clip-3);
        }
        for(int id:{2,3}){
            start();owns|=1<<id;switchGun(id);tick(0,.1f);tick(CameraKey,.1f);
            assert(silenced()&&view/10==slots+id-2);
            if(id==3)snap("silencer");
        }
        for(int i=15;i<24;i++){
            side=1;level=i;start();assert(civilianCount>=3);
            assert(page());
            if(i==15)portrait(civilians[0],"hostage");
            for(int j=0;j<civilianCount;j++){
                auto& a=civilians[j];
                p.id=a.id;p.x=a.x;p.y=a.y;p.z=a.z;
                escort(Action,.05f);assert(a.hp!=100);
            }
            p.id=site;p.x=nx(site);p.y=ny(site);p.z=nav[site].z;
            makePath(site);
            for(int k=0;k<1000&&mode==Playing;k++)escort(0,.1f);
            assert(mode==Won&&rescued==civilianCount);
            // Let the opposing CT bots complete the same mission with no interference.
            side=0;start();p.x=p.y=12000;botCount=5;
            for(int k=0;k<1801&&mode==Playing;k++){
                pathTime-=.1f;objectives(0,.1f);if(mode==Playing)think(.1f);
            }
            if(mode!=Lost)printf("CT rescue failed on %s: %d/%d goal %d route %d first waiting %d leader %d/%d civilian %d time %.2f\n",
                maps[level],rescued,civilianCount,botGoal(),route,firstWaiting(),bots[2].id,bots[2].target,civilians[0].id,timeLeft);
            assert(mode==Lost&&rescued==civilianCount);
        }
        level=24;side=1;start();p.id=site;escort(0,.05f);assert(mode==Won);
        side=0;start();bots[0].hp=0;escort(0,.05f);assert(mode==Won);
        start();p.x=p.y=12000;botCount=5;
        for(int k=0;k<1200&&mode==Playing;k++){
            pathTime-=.1f;objectives(0,.1f);if(mode==Playing)think(.1f);
        }
        assert(mode==Lost);
        level=0;side=0;mode=Menu;menuPage=selection=0;
        auto press=[](unsigned key){tick(0,.05f);tick(key,.05f);};
        press(Brake);press(Start);assert(training&&mode==Menu);press(Start);
        assert(mode==Playing&&money==16000&&lesson==0);snap("training");
        press(Gas);press(LookLeft);assert(lesson==2);
        press(AimKey);press(Start);assert(p.gun==1&&lesson==3);
        for(int i=0;i<6;i++)tick(0,.05f);
        press(Hand);press(Reload);assert(lesson==5&&p.reload>0&&timeLeft==120);
        auto version=saved.version;finish(true);assert(saved.version==version);
        press(Pause);press(Start);press(TimeKey);assert(side==1&&!training);snap("setup-ct");
        press(Start);assert(p.hp==100&&money==3500&&!guided());
        int botFrags[2]={},played=0;
        for(int i=0;i<25;i++)for(int team=0;team<=1;team++){
            level=i;side=team;start();
            assert(botCount==9&&mode==Playing&&friendsAlive()==5&&alive==5);
            assert(modelSlot[0]!=modelSlot[2]&&bots[8].kind/4==side);
            hurtBot(bots[8],1000,false);assert(bots[8].hp==100&&frags==0);
            if(!vip()||!side){
                p.hp=0;death(playerId,0);spectate(0);
                assert(watch>=5&&mode==Playing&&friendsAlive()==4);
                if(demolition()&&!team)assert(dropped==ent[0].id);
            }
            for(int k=0;k<2000&&mode==Playing;k++){
                clockSec+=.1f;objectives(0,.1f);
                if(mode==Playing)think(.1f);
                spectate(0);assert(page());
                int enemies=0;
                for(int n=0;n<5;n++)enemies+=bots[n].hp>0;
                assert(alive==enemies);
                if(!i&&!team&&k==60){render();hud(0);snap("spectator");}
            }
            assert((mode==Won||mode==Lost)&&score[0]+score[1]==1);
            for(int n=0;n<9;n++)botFrags[teamOf(n)]+=kills[n];
            int previous=score[0]+score[1];start(true);assert(score[0]+score[1]==previous&&roundNo==2);
            played++;
        }
        assert(botFrags[0]>25&&botFrags[1]>25);
        printf("PASS %d full 5v5 rounds, T/CT bot kills %d/%d; practice, spectator, friendly fire, team score\n",played,botFrags[0],botFrags[1]);
        mode=Menu;menuPage=selection=0;level=0;side=0;
        press(Start);press(Brake);press(Brake);assert(selection==2);
        press(Right);assert(selectedSkin()==2);snap("choose");
        press(Brake);press(Left);press(Left);press(Left);press(Left);assert(quota==5);
        press(Start);assert(playerSkin==2&&botCount==5&&friendsAlive()==3&&alive==3);
        press(Map);snap("small");
        int checks=0,last=-1,changes=0;
        for(int map:{0,15,24})for(int team=0;team<=1;team++)for(int n=0;n<=9;n++){
            quota=n;level=map;side=team;skinChoice[team]=n%4;start();
            assert(botCount==n&&alive==opponents&&friendsAlive()+alive==n+1);
            assert(playerSkin==(vip()&&side?8:4*team+n%4));
            int seen[2]={};
            for(int j=0;j<n;j++){
                int skin=bots[j].kind,t=teamOf(j);assert(modelSlot[skin]<modelCount);
                if(vip()&&!side&&!j){assert(skin==8);continue;}
                assert(skin/4==t);
                if(seen[t]!=15)assert(!(seen[t]&(1<<(skin%4))));
                seen[t]|=1<<(skin%4);
            }
            if(map==0&&n<4){
                mode=Paused;render();hud(0);snap(skins[playerSkin]);mode=Playing;
            }
            if(n==9&&!vip()){
                if(last>=0&&last!=bots[0].kind)changes++;
                last=bots[0].kind;
            }
            tick(0,.1f);tick(Map,.1f);assert(mode==Playing);
            p.hp=0;death(playerId,0);spectate(0);
            if(n>opponents)assert(watch>=opponents&&watch<n);
            else assert(watch==-1);
            if(mode==Playing)objectives(0,.1f);
            if(n==opponents)assert(mode==Lost);
            checks++;
        }
        assert(changes>0);
        printf("PASS %d quota/side/scenario cases, eight player skins and VIP\n",checks);
    }
    assert(ladders>0&&(CS||(chargers>0&&helpers>0)));
    printf("PASS %d maps / %d zones / %d weapons / %d ladders / %d chargers / %d maps with helpers tested\n",mapCount,total,slots,ladders,chargers,helpers);
}
