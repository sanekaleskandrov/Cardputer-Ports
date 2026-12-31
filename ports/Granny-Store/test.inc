const char* output;
void snap(const char* name){
    paint();assert(!failed);
    char path[512];snprintf(path,sizeof path,"%s/%s.rgb",output,name);
    auto file=fopen(path,"wb");assert(file);fwrite(screen,1,sizeof screen,file);fclose(file);
}
void press(unsigned key){tick(key,.05f);tick(0,.05f);assert(!failed);}
void sceneAt(int id,float yaw,const char* name){
    g.loc=id;g.pos=centerOf(id);g.yaw=yaw;g.pitch=-.13f;focus=nearby();snap(name);
}
int walked,usedBridges;
bool travelTo(V target){
    for(int k=0;k<200;k++){
        V v=target-g.pos;v.y=0;float len=v.len();
        if(len<.002f)return true;
        g.yaw=atan2f(v.x,v.z);
        V old=g.pos;
        simulate(Gas,0,min(.027f,len/5.95f),false);walked++;
        if((g.pos-old).len()<.0001f){
            int id=nearby();
            if(id<NI||id>=NI+ND)return false;
            simulate(0,Action,.05f,false);
            for(int j=0;j<5;j++)simulate(0,0,.1f,false);
        }
    }
    return false;
}
bool walkRoute(int goal){
    for(int k=0;k<NP;k++){
        int loc=g.loc;
        if(loc==goal)return travelTo(destination());
        int next=route(loc,goal,true);if(next<0)return false;
        bool bridge=false;
        for(auto& b:bridges)if((b[0]==loc&&b[1]==next)||(b[1]==loc&&b[0]==next))bridge=true;
        if(bridge){
            if(!travelTo(centerOf(loc)))return false;
            simulate(0,Action,.05f,false);usedBridges++;
            if(g.loc!=next)return false;
        }else{
            V mid=portal(loc,next);
            if(!travelTo(mid)||!travelTo(centerOf(next)))return false;
        }
    }
    return false;
}
int main(int argc,char** argv){
    output=argv[1];tick(0,.02f);snap("menu");press(Start);snap("options");
    opt.en=1;menu=1;snap("english");press(Start);press(Brake);snap("list");
    press(Pause);assert(opt.level==2&&dropdown<0);
    opt.en=0;menu=0;
    press(Start);snap("info");press(Start);assert(mode==Day);age=.9f;snap("day");press(Start);
    assert(mode==Game);snap("bedroom");V origin=g.pos;
    for(int i=0;i<7;i++)tick(Gas,.06f);
    assert((g.pos-origin).len()>2);tick(0,.05f);snap("first");assert(focus==0);
    press(Action);assert(g.held==0);snap("hammer");
    press(Pause);snap("pause");press(Left);press(Start);assert(mode==Leave);snap("leave");press(Start);
    assert(mode==Paused);press(Brake);press(Brake);press(Start);assert(!opt.music);
    press(Start);press(Brake);press(Right);assert(opt.speed==4);press(Left);press(Pause);assert(mode==Game);
    press(SaveGame);auto previous=data;press(Use);store();fake[(data.seq%2)*512+20]^=1;
    data={};restore(fake);assert(data.seq==previous.seq&&g.held==0);
    g.pitch=-.22f;notice=0;focus=-1;snap("standing");
    press(Duck);assert(g.crouch);snap("crouch");press(Duck);
    g.pitch=-.89f;snap("prethrow");simulate(0,Use,.02f,false);
    assert(g.held<0&&bodies[0].flying);
    for(int k=0;k<30;k++){
        char name[24];snprintf(name,sizeof name,"fall%02d",k);
        simulate(0,0,.033f,false);snap(name);
    }
    Body landed=bodies[0];
    assert(landed.impact&&!landed.flying&&(landed.floor-g.pos).len()>.4f);
    assert(fabsf(landed.lift-landed.surface)<.001f);
    assert(fabsf(landed.floor.y+landed.surface-20.09f)<.03f);
    store();placeItems();restore(fake);
    assert((bodies[0].floor-landed.floor).len()<.01f);
    simulate(0,Duck,.02f,false);g.pitch=-.65f;snap("floor");
    assert(focus==0);simulate(0,Action,.02f,false);assert(g.held==0);
    simulate(0,Duck,.02f,false);
    for(int id=0;id<NP;id++){
        assert(route(359,id,true)>=0);assert(route(id,359,true)>=0);
        V p=centerOf(id);assert(floorAt(id,p).y>0);
        assert(block(world,id,memory,sizeof memory));
    }
    page=-1;notice=0;
    sceneAt(610,-1.7f,"door");sceneAt(619,0,"hall");sceneAt(591,.18f,"exit");
    sceneAt(424,-.8f,"car");sceneAt(329,2.3f,"yard");sceneAt(151,-.6f,"attic");
    sceneAt(505,1.3f,"cellar");sceneAt(729,1.7f,"tunnel");sceneAt(580,1.8f,"bed");
    g.held=-1;g.loc=359;g.pos=centerOf(359);g.yaw=-pi*.5f;g.pitch=-.12f;
    g.enemy=363;g.foe=g.pos+V{-5.5f,0,0};aiYaw=pi*.5f;chasing=true;focus=-1;
    snap("visitor");enter(Hit);age=.45f;snap("hit");age=.98f;snap("blood");
    enter(Game);moving=false;
    for(int k=0;k<48;k++){
        char name[24];snprintf(name,sizeof name,"walk%02d",k);
        clockTime=k/12.f;g.foe=g.pos+V{-8.f+.124f*k,0,0};snap(name);
    }
    for(int k=0;k<32;k++){
        char name[24];snprintf(name,sizeof name,"turn%02d",k);
        g.yaw=-pi*.5f+.045f*k;g.foe=centerOf(115);chasing=false;snap(name);
    }
    enter(Opening);cutID=107;age=7;snap("wake");enter(Outro);cutID=212;age=6;snap("outside");
    enter(Gallery);spin=pi;tab=3;indexID=1;snap("granny");
    for(tab=0;tab<4;tab++)for(indexID=0;indexID<total();indexID++){
        gallery();assert(!failed);
        if(tab==2&&indexID==178)snap("walk");
        if(tab==0&&indexID==333)snap("model");
    }
    for(int l=0;l<=4;l++)for(int n=0;n<3;n++){
        opt.level=l;startGame();enter(Game);g.route=n;
        int j=0;
        while(mode==Game&&++j<=24){
            falling(1);
            guide();assert(routeTarget>=0);
            g.loc=routeTarget;g.pos=destination();
            int id=nearby();
            if(id<0){printf("no focus %d\n",g.loc);return 1;}
            interact(id);
        }
        if(mode!=Outro||g.outcome!=n+1){printf("stuck %d %d loc %d focus %d held %d need %d\n",l,n,g.loc,nearby(),g.held,need(n));return 2;}
    }
    for(int layout:{0,2})for(int n=0;n<3;n++){
        opt.level=layout;opt.extra=1;startGame();enter(Game);g.route=n;
        for(int k=0;k<32&&mode==Game;k++){
            guide();
            if(!walkRoute(routeTarget)){
                printf("blocked route %d goal %d loc %d next %d position %.3f %.3f %.3f focus %d held %d\n",n,routeTarget,g.loc,route(g.loc,routeTarget,true),g.pos.x,g.pos.y,g.pos.z,nearby(),g.held);return 3;
            }
            simulate(0,Action,.05f,false);
        }
        if(mode!=Outro||g.outcome!=n+1){
            printf("walk loop %d loc %d goal %d focus %d held %d need %d\n",n,g.loc,routeTarget,nearby(),g.held,need(n));return 4;
        }
    }
    printf("Walking: %d motion steps, %d passages\n",walked,usedBridges);
    opt.level=0;startGame();enter(Game);interact(60);focus=60;snap("locked");
    for(int id=0;id<NI;id++){
        g.crouch=id%2;g.yaw=id*.87f;g.held=id;drop();
        for(int k=0;k<15;k++)falling(.12f);
        auto b=bodies[id];
        assert(b.impact&&!b.flying&&fabsf(floorAt(g.items[id],b.floor).y-b.floor.y)<.01f);
        falling(.1f);assert((b.floor-bodies[id].floor).len()==0&&b.yaw==bodies[id].yaw);
    }
    // Load the legacy layout without the placement extension.
    Save legacy=data;legacy.reserved=0;legacy.crc=checksum(legacy);
    u8 oldSectors[1024]={};memcpy(oldSectors,&legacy,sizeof legacy);
    data={};restore(oldSectors);
    assert(data.seq==legacy.seq&&g.live&&(bodies[0].floor-centerOf(g.items[0])).len()<.05f);
    printf("Props: 34 drops, contact, rest, pickup, save and legacy load OK\n");
    startGame();enter(Game);
    for(int i=27;i<=29;i++){interact(i);interact(68);}
    assert(g.held==gun&&g.ammo==2);g.ammo=1;drop();falling(1);
    assert(fullGun(27)&&g.items[27]>=0&&g.items[28]<0&&g.items[29]<0);
    interact(68);assert(g.held<0);g.pitch=-.9f;focus=nearby();notice=0;snap("gunfloor");
    assert((bodies[0].floor-bodies[27].floor).len()>.5f);
    interact(27);assert(g.held==gun&&g.ammo==1);focus=nearby();snap("gun");
    opt.level=2;startGame();enter(Game);
    interact(0);drop();assert(g.hunt==0);
    falling(.2f);assert(g.hunt==0&&bodies[0].flying);
    falling(.8f);assert(g.goal==g.items[0]&&g.hunt>0&&!bodies[0].flying);
    g.enemy=g.loc;g.foe=g.pos;g.hidden=1;g.seen=0;enemy(.1f);assert(mode==Game);
    g.hidden=0;g.held=15;g.foe=g.pos+V{-1,0,0};simulate(0,Hand,.03f);assert(g.stun>0&&!g.ammo);
    g.loc=g.beastNode;g.pos=g.beast;animals(.1f);assert(mode==Hit&&attacker==1);
    opt.level=2;startGame();enter(Game);
    for(int i=1;i<=5;i++){
        assert(g.day==i);g.enemy=g.loc;g.foe=g.pos;simulate(0,0,.1f);assert(mode==Hit);
        age=2;handle(0,0,.1f);if(i<5)enter(Game);
    }
    assert(mode==Outro&&!g.outcome);
    puts("GRN: 745 pages and routes; 3 exits x 5 difficulties; five days; gallery; backup save OK");
}
