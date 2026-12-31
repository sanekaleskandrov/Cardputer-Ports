const char* path;
void snap(const char* label){
    char file[1024];snprintf(file,sizeof file,"%s/%s.rgb",path,label);
    auto fp=fopen(file,"wb");assert(fp);
    assert(fwrite(screen,1,sizeof screen,fp)==sizeof screen);fclose(fp);
    assert(!ioError);
}
void press(unsigned key){tick(0,.04f);tick(key,.04f);}
void sceneFrame(int i){
    char name[32];snprintf(name,sizeof name,"view%03d",i);snap(name);
}
void itemTests(){
    stats.wins=4;
    for(int id=0;id<15;id++){
        start();turn=0;roundNo=0;total=2;resetQuest();
        auto& p=patient[0];auto& bot=patient[1];
        p.res=2;p.add(gear(id));if(id==Lobotomy)p.add(gear(Hammer));
        bot.add(gear(Test));
        pills[0]={0,1,true,false,0};pills[1]={1,1,false,false,0};
        assert(canUse(id));beginAction(0,0);apply();
        switch(id){
        case Spin:assert(!pills[0].bad);break;
        case Copy:assert(p.count==2&&p.items[1].id==Test&&bot.count==1);break;
        case Boost:assert(pills[0].mult==2);break;
        case Test:assert(killer(0)&&pills[0].known==1);break;
        case Spider:assert(p.hp==3&&bot.resMax==5);break;
        case Clamp:assert(mode==Swallow);takePill();assert(bot.hp==4&&p.hp==4);break;
        case Hammer:assert(total==1&&pills[0].type==1);break;
        case Serum:p.hp=2;takePill();assert(p.hp==3&&!p.cure);break;
        case Lobotomy:assert(p.resMax==6);break;
        case Pliers:assert(bot.res==5&&changes[1].missing);break;
        case Rx:assert(total==3&&pills[2].type==goal[0]&&!pills[2].bad);break;
        case Shock:assert(p.res==5);break;
        case Mint:advance();assert(turn==1);break;
        case Swap:assert(bot.items[0].id==Swap&&bot.items[0].lives==1&&p.items[0].id==Test);break;
        case Vaccine:chosen=1;takePill();assert(p.hp==3&&p.res==5&&!p.invert);break;
        }
    }
    start();turn=0;roundNo=0;total=1;resetQuest();
    patient[0].progress=2;patient[0].hp=1;pills[0]={goal[2],1,true,false,0};
    beginAction(-1,0);takePill();
    assert(completed&&patient[0].hp==1&&patient[0].progress==0);
    // Serum converts the heart loss from pliers to healing. Only a lost
    // heart resets resistance in the source implementation.
    auto& p=patient[0];p.hp=2;p.res=1;p.cure=true;
    resistance(0,-1);assert(!p.cure&&p.hp==3&&p.res==0);
    resistance(0,-1);assert(p.hp==2&&p.res==p.resMax);
    start();turn=1;roundNo=0;total=2;ai={0,-1,-1};
    pills[0]={0,1,true,false,0,0};pills[1]={0,1,false,false,0,1};
    patient[1].add(gear(Clamp));patient[1].add(gear(Test));patient[1].add(gear(Spider));
    botMove();assert(used==Spider);apply();advance();botMove();assert(used==Test);
    apply();advance();botMove();
    assert(used==Clamp||(!pills[chosen].bad&&used<0));
    puts("PASS all 15 items and last-heart quest");
}
int main(int argc,char** argv){
    assert(argc==2);path=argv[1];
    tick(0,.05f);assert(mode==Title&&!ioError);snap("title");
    press(Start);assert(mode==Accept&&currentSet==Reception);snap("entry");
    for(int i=0;i<20;i++){tick(0,.1f);sceneFrame(i);}
    age=3;paint();snap("terminal");press(Start);assert(mode==Offer);age=1;paint();snap("offer");
    press(Right);press(Start);press(Start);assert(mode==Retract);press(Start);assert(mode==Dispense);age=2.5f;paint();snap("dispenser");
    press(Start);assert(total==4&&mode==Drop);press(Start);assert(mode==Choose&&turn==0);snap("table");
    // Both the tabletop and the back wall must hit the depth buffer in metres.
    room(tableCam);
    float tableDepth=depthScale/depth[67][120];
    assert(tableDepth>3.64f&&tableDepth<3.72f);
    room(enemyCam);
    float wallDepth=depthScale/depth[49][120];
    assert(currentSet==TrialRoom&&wallDepth>9&&wallDepth<9.5f);
    press(PrevWeapon);
    for(int i=0;i<10;i++){tick(0,.05f);if(i==3)snap("tilt");sceneFrame(20+i);}
    snap("across");
    auto oldChoice=chosen;
    for(int i=0;i<38;i++){
        tick(i<10?Left:i<28?Right:0,.05f);sceneFrame(30+i);
        if(i==9)snap("leanL");
        if(i==27)snap("leanR");
    }
    assert(mode==Choose&&chosen==oldChoice&&lookUp);
    press(PrevWeapon);
    for(int i=0;i<10;i++){tick(0,.05f);sceneFrame(68+i);}
    press(Brake);assert(mode==Bag);snap("items");press(Gas);press(Map);snap("pool");press(Map);
    press(Pause);assert(mode==Paused);press(Start);assert(mode==Choose);
    press(Start);assert(mode==Swallow);for(int i=0;i<49;i++)tick(0,.1f);
    assert(turn==1);snap("rival");
    mode=Title;press(TimeKey);assert(mode==Bench&&total==13);
    auto version=stats.version;
    for(int i=0;i<130&&mode==Bench;i++)tick(0,i==39?.2f:.08f);
    assert(mode==Measurements&&bench.slow==.2f&&bench.peak>4000&&stats.version==version);
    press(Start);assert(mode==Title);
    itemTests();
    int won=0,played=0,actions=0;
    for(int wins=0;wins<5;wins++)for(int j=0;j<100;j++){
        stats.wins=wins;start();
        int steps=0;
        while(mode!=Over){
            assert(++steps<3000&&total>=0&&total<=24);
            for(auto& p:patient)assert(p.res>=0&&p.res<=p.resMax&&p.hp>=0&&p.hp<=p.hpMax&&p.count<=5&&p.progress<3);
            switch(mode){
            case Toss:input(Start);input(Start);break;
            case Offer:input(Start);break;
            case Retract:input(Start);break;
            case Dispense:dispense();break;
            case Choose:case Thinking:assert(total>0);botMove();actions++;break;
            case Effect:apply();break;
            case Swallow:takePill();break;
            case Result:advance();break;
            default:assert(false);
            }
        }
        assert(!patient[0].hp||!patient[1].hp);
        won+=patient[0].hp>0;played++;
    }
    assert(won&&won<played);
    printf("PASS %d duels / %d actions / player wins %d\n",played,actions,won);
    stats.wins=4;benchmark();mode=Choose;assert(total==13);
    int peak=0,fragments=0,bytes=0;
    for(int i=0;i<140;i++){
        tick(0,.05f);
        peak=max(peak,numTris);fragments=max(fragments,shaded);bytes+=streamBytes;
        if(i==32)snap("full");
        if(i%2==0&&i<32){char label[32];snprintf(label,sizeof label,"demo%02d",i/2);snap(label);}
    }
    printf("Full table: peak %d triangles, %d pixel writes, %d geometry bytes per 7 simulated seconds\n",peak,fragments,bytes);
    press(Brake);press(Right);press(Start);assert(mode==Target);press(Start);
    tick(0,.12f);snap("hammer");
    for(int i=0;i<19;i++){char label[32];snprintf(label,sizeof label,"demo%02d",i+16);tick(0,.1f);snap(label);}
    assert(mode==Choose&&total==12);
    for(int j=0;j<9;j++)sideEffects(0,j%6);
    press(Pause);snap("mutations");press(Start);
    for(int who=0;who<2;who++)for(int id=0;id<15;id++){
        used=id;mode=Effect;recipient=who;
        for(int i=0;i<16;i++){age=i/15.f;paint();assert(!ioError);}
    }
    mode=Settings;paint();snap("mods");
    mode=Info;paint();snap("help");
    cameraLift=1;mode=Swallow;used=-1;recipient=1;age=.65f;paint();snap("swallow");
    for(int j=0;j<20;j++){
        age=j*.075f;paint();char label[32];snprintf(label,sizeof label,"demo%02d",j+35);snap(label);
    }
    mode=Over;patient[1].hp=0;age=.56f;paint();assert(currentSet==Theatre);snap("end");
    age=4;paint();snap("winStats");
    patient[0].hp=0;age=.6f;paint();assert(currentSet==Corridor);snap("loss");
    age=4;paint();snap("lossStats");
    age=14.5f;paint();snap("hall");
    room(tableCam);assert(currentSet==TrialRoom&&!ioError);
    puts("PASS 3D sets, camera, world depth and room reload");
    for(int row=0;row<3;row++){
        fill(0,0,W,H,ink);memset(depth,0,sizeof depth);
        for(int i=0;i<5;i++){
            tool(row*5+i,24+i*48,65,41,.5f);
            num(19+i*48,105,row*5+i);
        }
        snap(row==0?"tools1":row==1?"tools2":"tools3");
    }
    u8 raw[1024]={};stats={};stats.wins=2;persist();memcpy(raw+512,&stats,sizeof stats);
    stats.wins=4;persist();memcpy(raw,&stats,sizeof stats);raw[8]^=1;stats={};restoreStats(raw);
    assert(stats.wins==2);
    puts("PASS UI, animated meshes, save recovery");
}
