#include <string>
std::string output;
void videoFrame(FILE* file){
    u16 pixels[135][240];
    for(int y=0;y<135;y++)for(int x=0;x<240;x++)pixels[y][x]=lcd(screen[y][x]);
    assert(fwrite(pixels,1,sizeof pixels,file)==sizeof pixels);
}
void frame(const char* name){
    auto file=fopen((output+"/"+name+".rgb").c_str(),"wb");assert(file);
    for(auto& row:screen)for(auto p:row){u16 c=lcd(p);fwrite(&c,2,1,file);}
    fclose(file);
}
void press(unsigned key){
    tick(0,.04f);tick(key,.04f);assert(!fault);
}
// Exercise the real controls and combat loop without changing health, enemy
// states or stock. Follow the shortest walkable route until a shot is clear.
void playHome(){
    difficulty=1;seed=7123;diary(0);loadLevel();
    auto movie=fopen((output+"/home-run.raw").c_str(),"wb");assert(movie);
    recording=fopen((output+"/home-run.pcm").c_str(),"wb");assert(recording);
    int step[]={0,1,-1,gw,-gw};
    int lastHit=0,misses=0;
    for(int f=0;f<6000 && state==Playing && kills<required;f++){
        if(shotsHit!=lastHit){lastHit=shotsHit;misses=0;}
        if(flowCell!=routeCell(hero.x,hero.y))flow();
        int next=-1,best=N;
        bool aim=false;
        for(int i=0;i<population;i++){
            auto& e=npc[i];
            if(!hostile(e) || e.hp<=0)continue;
            if((misses<50 || dist(hero,e)<100) && sq(hero.x-e.x)+sq((hero.y-e.y)/tilt)<145*145 && clearLine(hero,e)){aim=true;break;}
            int p=routeCell(e.x,e.y),len=0,prev=p;
            while(p!=flowCell && len<best){
                int d=layers[p]>>4;assert(d>0 && d<5);
                prev=p;p+=step[d];len++;
            }
            if(len<best){next=prev;best=len;}
        }
        unsigned key=Hand;
        if(aim)misses++;
        else{
            if(++misses>=64)misses=0;
            assert(next>=0);
            float dx=next%gw*6+3-hero.x,dy=next/gw*6+3-hero.y;
            // Line up with the opening before turning through a narrow gate.
            bool horizontal=next/gw==flowCell/gw;
            bool alongX=horizontal?fabsf(dy)<=.86f:fabsf(dx)>1.21f;
            key=alongX?(dx>0?Right:Left):(dy>0?Brake:Gas);
            if(f && f%600==0)printf("Route %d: %.2f %.2f to %.2f %.2f, %d kills\n",f,hero.x,hero.y,dx,dy,kills);
        }
        tick(key,.04f);
        videoFrame(movie);
        assert(!fault);
    }
    printf("Home via controls: %d/%d, health %d, %.1f seconds\n",kills,required,hero.hp,elapsed);
    assert(kills>=required && hero.hp>0);
    tick(Start,.04f);assert(state==Complete);frame("clear");videoFrame(movie);
    for(int f=0;f<50;f++){tick(0,.04f);videoFrame(movie);}
    fclose(movie);fclose(recording);recording=nullptr;
    press(Start);assert(state==Diary && level==1);
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IONBF,0);
    assert(argc==2);output=argv[1];
    tick(0,.04f);if(fault){puts(fault);return 1;}
    frame("title");press(Start);frame("menu");
    press(Start);assert(state==Choose);press(Start);press(Start);press(Start);
    assert(state==Diary);frame("diary");press(Start);
    assert(state==Playing && hostiles==20 && required==18 && hero.hp==500);
    assert(population==24 && plan.num==4);
    frame("home");press(Map);assert(state==Overview);frame("map");press(Map);
    press(Pause);assert(state==PauseMenu);press(Pause);assert(state==Playing);
    // Home: the 8-source-pixel fence used to vanish at the 12px cell seam.
    // Hold into it, slide left and exit via the real opening.
    for(int i=0;i<14;i++)tick(Brake,.1f);
    assert(hero.y>305 && hero.y<312 && !clearLine(hero,{199,332}));
    frame("fence");
    for(int i=0;i<14;i++)tick(Left,.04f);
    assert(clearLine(hero,{hero.x,333}));
    for(int i=0;i<6;i++)tick(Brake,.1f);
    assert(hero.y>326 && hero.y<340);frame("gate");
    Entity probe={};probe.x=199;probe.y=331;
    move(probe,0,-52);assert(probe.y>=323);
    move(probe,22,-45);assert(probe.y>=323);
    printf("Home: fence stops movement and knockback, gate passed at x=%.1f y=%.1f\n",hero.x,hero.y);
    diary(0);loadLevel();
    auto movie=fopen((output+"/preview.raw").c_str(),"wb");assert(movie);
    recording=fopen((output+"/preview.pcm").c_str(),"wb");assert(recording);
    play(18,2);
    for(int i=0;i<180;i++){
        unsigned move=i<8?0:i<25?Brake:i<39?Left:i<64?Brake:i<116?Right:i<138?Brake:Left;
        tick(move|(i>7?Hand:0)|(i>=57 && i<61?Action:0),.04f);
        assert(!fault);
        if(i==92)frame("combat");
        videoFrame(movie);
    }
    fclose(movie);fclose(recording);recording=nullptr;
    printf("Home replay: %d kills, hp %d, position %.1f %.1f\n",kills,hero.hp,hero.x,hero.y);
    assert(profile.check==checksum(profile));
    int total=0,spawners=0,possible=0,posts=0,towerCount=0;
    for(difficulty=0;difficulty<3;difficulty++)for(int l=0;l<23;l++){
        diary(l);loadLevel();
        if(fault){printf("%s at %d/%d\n",fault,l,difficulty);return 1;}
        flow();
        for(int i=0;i<gw*gh;i++)if(nav[i]!=255){
            assert(layers[i]&240);
            Position pos{float(i%gw*6+3),float(i/gw*6+3)};
            assert(freeAt(pos.x,pos.y));
            if(nav[i+1]!=255)assert(clearLine(pos,{pos.x+6,pos.y}));
            if(nav[i+gw]!=255)assert(clearLine(pos,{pos.x,pos.y+6}));
        }
        assert((hostiles==0)==(level==22));
        int maxPop=population;
        for(int i=0;i<plan.num;i++)maxPop+=plan.gen[i].count;
        assert(maxPop<=maxActors);
        towerCount+=plan.towers;
        possible+=maxPop;spawners+=plan.num;posts+=plan.zones;
        total+=realm.people;
        for(int i=0;i<population;i++){
            assert(freeAt(npc[i].x,npc[i].y) && npc[i].hp>0);
        }
        for(int f=0;f<80;f++){
            unsigned move=(1u<<((f/20+l)%4))|Hand;
            if(f%15==0)move|=Action;
            tick(move,.05f);assert(!fault && freeAt(hero.x,hero.y));
            if(state==Dead)break;
        }
        if(difficulty==1){
            render();frame(("level"+std::to_string(l+1)).c_str());
        }
    }
    printf("Loaded 69 realms, %d actor records, %d potential spawns, %d dispensers, %d posts, all walkable cells connected\n",total,possible,spawners,posts);
    assert(total==3499 && spawners==310 && posts==735 && towerCount==113);
    printf("%d sentries, including late levels and both add-ons\n",towerCount);
    int frames=0;
    for(auto& m:models)for(auto c:m.clip)for(int f=0;f<c.count;f++){
        getPose(m,c,f);assert(!fault);frames++;
    }
    assert(frames==1434);
    // A very small corner intersection must block sight from both directions.
    u16 corner[50]={};
    for(int y=12;y<24;y++){
        int i=26+(y-12)*2;
        corner[y]=i;corner[i]=12;corner[i+1]=y<18?18:24;
    }
    corner[24]=50;
    rows=corner;
    Position a{13,13},b{23,22.9f};
    assert(!clearLine(a,b) && !clearLine(b,a));
    b.y=23.1f;
    assert(clearLine(a,b) && clearLine(b,a));
    // Isolate one fixed turret on an open line of sight. It must rotate
    // before firing, then respect the level's cooldown and ammo count.
    difficulty=1;diary(15);loadLevel();
    int index=population-plan.towers;
    auto& tower=npc[index];assert(tower.type==turret);
    bool found=false;
    for(int n=0;n<36 && !found;n++){
        float angle=n*.17453293f;
        Position p{tower.x+cosf(angle)*51,tower.y+sinf(angle)*51*tilt};
        if(!freeAt(p.x,p.y) || !clearLine(tower,p))continue;
        hero.x=p.x;hero.y=p.y;tower.angle=angle-2;found=true;
    }
    assert(found);
    int roundsLeft=towers[0].rounds;
    for(int f=0;f<31;f++)track(tower,index,2601,hero.x-tower.x,(hero.y-tower.y)/tilt,.05f);
    assert(towers[0].rounds==roundsLeft-1 && tower.delay>0);
    render();frame("sentry");
    difficulty=1;diary(0);loadLevel();
    int beforePop=population;
    hero.x=realm.entries[plan.gen[0].source].x;hero.y=realm.entries[plan.gen[0].source].y;
    dispense();int firstWave=population;
    assert(firstWave==beforePop+2);
    elapsed=.999f;dispense();assert(population==firstWave);
    elapsed=1;dispense();assert(population==firstWave+2);
    elapsed=3;dispense();assert(population==firstWave+2);
    diary(0);loadLevel();
    int beforeThrow=stock[11];
    for(int n=0;n<7;n++)tick(n?0:Action,.04f);
    assert(pending==3 && stock[11]==beforeThrow);
    tick(0,.04f);assert(pending<0 && stock[11]==beforeThrow-1 && shots[0].kind==3);
    frame("throw");
    for(int n=0;n<36;n++)tick(0,.04f);
    assert(shots[0].time>0);tick(0,.04f);assert(shots[0].time<=0);
    diary(0);loadLevel();
    grace=0;hurt(hero,2000);assert(state==Dead);
    age=1;press(Start);press(Start);assert(state==Playing && hero.hp==500);
    for(auto& s:stock)s=50;
    for(int i=0;i<10;i++){
        choose(i);int before=stock[ammo[i]];shoot(i);
        assert(stock[ammo[i]]==before-(i!=0));
        projectiles(.03f);
    }
    doubleBarrel=true;int shells=stock[16],rounds=shotsFired;
    shoot(1);assert(stock[16]==shells-2 && shotsFired==rounds+14);
    diary(0);loadLevel();
    choose(9);mineMode=3;shoot(9);
    tick(Use,.04f);assert(shots[0].time>0);
    for(int j=0;j<125;j++)projectiles(.04f);
    tick(0,.04f);tick(Use,.04f);assert(shots[0].time<=0);
    playHome();
    press(Start);assert(profile.stage==1 && state==Playing);
    diary(22);loadLevel();assert(required==0);
    for(int t=0;t<480 && state==Playing;t++){
        tick(0,.1f);assert(!fault);
        if(t==120)assert(state==Playing && demoIndex>180 && demoIndex<186);
    }
    assert(state==Ending && demoIndex==481 && !profile.active);
    age=6;tick(0,.04f);frame("ending");
    age=clips[63].size/16000.f;tick(0,.04f);assert(state==Credits);
    age=7;tick(0,.04f);frame("credits");
    press(Start);assert(state==Menu);
    puts("Menus, weapons, restart, checkpoint, level transition and ending passed");
    return 0;
}
