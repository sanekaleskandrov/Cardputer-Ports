// All timers run in seconds; one in-game hour lasts 45 seconds.
constexpr int offices[]={174,165,138,122},gates[]={0,2000,5000,8000};
constexpr int talkID[]={-1,-1,-1,141,146,-1,177,217,-1,-1,212,136,278,164,269,-1,-1,-1,201,-1,191,186,273,263,-1,206,-1,151,167,283,41,-1,-1,89,103,172,113,118,80,107,131,81,288,-1,-1,166,155,165,159,-1,292,-1,-1,-1,196,-1,196};
constexpr int vents[]={7,10,14,30,45};
constexpr int shop[]={19,23,27};
constexpr int camKill[]={1,3,12,29,4,48,13};
constexpr int camRoom[]={5,5,4,6,8,3,0};
struct Actor{float next,limit;int lane,step;};
struct Shift{
    u8 ai[56];
    Actor a[56];
    float time,energy,temp,air,box,black,jam,blind,lock,noiseBurst,silence,glitch,distort,spin,maskTime,flipTime,travel[4],pan,spawn,fish,cursor,dark;
    int points,doors,device,usage,noise,coins,view,cam,sign,snare,lure,duct,node,sub,hugs,closed,guitar,show,foxy,figurine,bonus,dd,kill,office,track,phase;
    int threats[3],lol;
    bool fan,light,mask,death,off,secret,coin[9],maxMode;
}g;
bool newBest;
bool active(int i){return g.a[i].limit>0;}
bool watching(int i){return g.view==1&&g.cam==i&&!g.jam;}
bool vent(int i){return i==7||i==10||i==14||i==30||i==45;}
bool duct(int i){return i>=33&&i<=37;}
bool plushie(int i){return i==19||i==23||i==27;}
constexpr int price(int){return 10;}
int requested(){for(int i:shop)if(active(i))return i;return -1;}
void resetEnemy(int i){
    auto& a=g.a[i];a={};a.lane=roll(duct(i)?2:3);
    float scale=(27-g.ai[i])*.075f;
    a.next=4+scale*(10+roll(17));
    if(duct(i)||vent(i))a.next*=.47f;
    if(i==18||i==3||i==0)a.next*=.58f;
    if(i==29)a.next=999;
    if(i==47)a.next=45+roll(198);
    if(i==28||i==40||i==24)a.lane=roll(2);
}
void begin(){
    g={};memcpy(g.ai,s.levels,50);g.points=score(s.levels);g.fan=true;g.office=s.office;
    g.temp=(armed&1)?50:60;g.coins=(armed&2)?3:0;g.energy=(armed&4)?102:100;
    g.maxMode=g.points==10000;
    g.spawn=g.maxMode?12:(armed&8)?999:roll(5)==0?35+roll(160):999;
    for(int i=0;i<4;i++)if((armed>>i&1)&&s.items[i])s.items[i]--;
    armed=0;g.air=g.box=100;g.cam=1;g.hugs=roll(3);g.closed=-1;
    g.show=45;g.snare=g.lure=-1;g.duct=1;g.pan=36;
    g.figurine=g.ai[1]&&!g.ai[3];g.kill=-1;
    for(int i=0;i<56;i++)resetEnemy(i);
    g.a[4].next=6;g.a[29].next=999;
    int first=roll(3);
    for(int k=0;k<3;k++){
        int i=shop[(first+k)%3];g.threats[k]=i;g.a[i].next=999;
    }
    for(int i=1;i<=8;i++)g.coin[i]=roll(2);
    save();speak(-1);music(298,6);enter(Night);
}
void conclude(bool win,int who=-1){
    if(page!=Night)return;
    g.kill=who;
    if(g.maxMode)s.best=max(s.best,u32(g.time*10));
    music(-1);speak(-1);film=-1;prize=-1;
    if(win){
        newBest=g.points>int(s.high);s.won++;s.high=max(s.high,u32(g.points));
        if(challenge>=0)s.stars|=1u<<challenge;
        // Fusion Director alternates Samurai and Chica, then both finales.
        constexpr int sequence[]={1,0,3,2,5,4,7,6,9,8,11,10,12,13};
        for(int j=0;j<14&&g.points>=700*(j+1);j++)if(!(s.films>>sequence[j]&1)){
            film=sequence[j];s.films|=1u<<film;break;
        }
        enter(Won);play(87);
    }else{
        s.lost++;enter(Scare);
        play(who==56?308:who==14||who==47?24:who>=18&&who<=25?25:who>=33?39:who>=27?40:who<4?38:16);
    }
    if(!win||g.points>=700){
        prize=roll(4);if(s.items[prize]<99)s.items[prize]++;
    }
    save();
}
void monitorUp(){
    if(g.off||g.lock>0)return;
    g.mask=false;g.view=g.view?0:1;g.flipTime=.22f;play(11);
    if(g.view&&active(13))resetEnemy(13);
    if(!g.view&&g.ai[13]&&g.a[13].next<=0)g.a[13].limit=2.2f;
}
void changeCam(int i){
    g.cam=wrap(i-1,8)+1;g.glitch=.14f;play(11);
    if(g.cam==5&&g.figurine&&g.ai[1]){g.jam=4;play(16);}
    if(g.cam==5&&!g.figurine)g.a[3].next=max(g.a[3].next,7.f);
}
void spendDeath(){
    if(!g.death)return;
    for(int j=0;j<7;j++){
        int i=camKill[j];
        if(!g.ai[i]||(camRoom[j]&&!watching(camRoom[j]))||(i==13&&!active(i)))continue;
        g.death=false;g.ai[i]=0;resetEnemy(i);play(101);say(names[i]);
        if(i==1||i==3){g.ai[1]=g.ai[3]=0;g.foxy=0;g.figurine=0;}
        if(i==13&&g.points==10&&s.levels[13]==1)conclude(false,56);
        return;
    }
    play(22);
}
void interact(){
    if(active(43)){resetEnemy(43);return;}
    if(active(50)){resetEnemy(50);play(293);return;}
    if(g.view==2){g.snare=g.node;play(20);return;}
    if(g.view==3){g.lure=g.node;play(303);return;}
    if(g.view==1){
        if(g.jam>0)return;
        if(active(39)&&g.cam==g.guitar){resetEnemy(39);play(14);return;}
        if(g.coin[g.cam]){g.coin[g.cam]=false;g.coins++;play(74);return;}
        if(g.cam==8){g.closed=g.sub;play(8);return;}
        if(g.cam==7){
            int i=requested(),cost=i<0?10:price(i);
            if(g.coins>=cost&&(i>=0||!g.death)){
                g.coins-=cost;if(i<0)g.death=true;else resetEnemy(i);play(304);
            }else play(22);
        }
        return;
    }
    if(active(32)){resetEnemy(32);play(23);g.coins++;}
    else if(active(38)&&g.coins>=5){g.coins-=5;resetEnemy(38);speak(85);}
    else if(active(41)){
        if(roll(50)<g.ai[41])conclude(false,41);
        else{g.bonus=1;resetEnemy(41);speak(73);}
    }else play(293);
}
void control(unsigned t,unsigned keys,float dt){
    if(t&Pause){enter(Paused);return;}
    if(g.off)return;
    if((t&Map)||((t&Hand)&&!watching(4)))monitorUp();
    if(t&Collect){g.mask=!g.mask;g.view=0;g.maskTime=.2f;play(g.mask?47:48);}
    if(g.blind<=0&&keys&Jump&&!g.mask&&!g.view){
        if(!g.light)play(13);
        g.light=true;
    }else g.light=false;
    if(t&Use){g.fan=!g.fan;play(14);}
    if(t&Reset){g.air=100;play(20);}
    if(t&Job&&active(49)){resetEnemy(49);speak(-1);play(14);}
    if(t&Duck){g.sign^=1;play(14);}
    if(t&CameraKey){g.energy-=1;play(82);if(active(46)&&g.a[46].step)resetEnemy(46);}
    if(t&AimKey&&active(26)&&int(g.fish*6)%9>=3&&int(g.fish*6)%9<=5){
        play(33);resetEnemy(26);
        if(g.ai[26]==1&&g.points==10){g.secret=true;s.films|=1<<14;save();cut(14,Grid);return;}
    }
    if(g.bonus&&number>=1&&number<=4){
        if(number==1)g.energy=min(102.f,g.energy+1);
        if(number==2)g.temp=60;
        if(number==3)g.silence=15;
        if(number==4)g.coins+=10;
        g.bonus=0;play(74);
    }else if(number>=1&&number<=6){g.device=g.device==number?0:number%6;play(14);}
    if(g.lock>0)g.view=0;
    if(!g.view){
        unsigned toggle[]={Left,Right,Gas,Brake};
        for(int i=0;i<4;i++)if(g.dark<=0&&(t&toggle[i])){
            g.doors^=1<<i;play(8);
        }
        if(t&SaveGame)spendDeath();
        int pan=!!(keys&LookRight)-!!(keys&LookLeft);
        g.pan=clamp(g.pan+pan*dt*100,0.f,72.f);
        if(!pan&&s.pan)g.pan+=clamp(36.f-g.pan,-dt*48,dt*48);
    }else{
        int d=!!(t&Right)-!!(t&Left),tab=!!(t&NextWeapon)-!!(t&PrevWeapon);
        if(tab){g.view=1+wrap(g.view-1+tab,3);g.node=0;play(14);}
        if(g.view==1){
            if(d)changeCam(g.cam+d);
            if(t&SaveGame)spendDeath();
            if(watching(8)&&(t&(Gas|Brake))){g.sub=wrap(g.sub+((t&Gas)?1:-1),3);play(11);}
            if(watching(4)){
                if(keys&(Hand|Gas)){g.box=min(100.f,g.box+dt*26);if(t&(Hand|Gas))play(30);}
                if(t&TimeKey){g.track=(g.track+1)%3;if(active(2))resetEnemy(2);else if(g.ai[2])g.a[2].next=1;play(35);}
            }
        }else{
            if(d)g.node=wrap(g.node+d,3);
            if(g.view==3&&(t&(Gas|Brake))){g.duct^=1;play(8);}
        }
    }
    if(t&(Action|Start))interact();
}
void trigger(int i){
    auto& a=g.a[i];
    a.limit=3.9f-g.ai[i]*.095f;
    if(vent(i)||duct(i)||i==0){a.step=1;a.limit=5+(20-g.ai[i])*.45f;return;}
    switch(i){
    case 2:a.limit=8;break;
    case 3:if(++g.foxy>=5)conclude(false,3);else{play(43);resetEnemy(i);}break;
    case 4:a.limit=15+(20-g.ai[i]);g.hugs=roll(3);break;
    case 5:case 6:case 11:case 25:play(28);break;
    case 8:case 9:play(21);break;
    case 13:a.limit=0;break; // waits for a monitor flip
    case 15:case 17:a.lane=g.cam;break;
    case 16:a.limit=5;break;
    case 18:a.step=1;a.limit=10;play(57);break;
    case 19:case 23:case 27:a.limit=40-g.ai[i];play(50);break;
    case 20:case 21:play(26+roll(2));break;
    case 22:a.limit=8;break;
    case 24:g.cursor=0;a.limit=5;break;
    case 26:g.fish=0;a.limit=5;play(29);break;
    case 28:play(68);break;
    case 31:play(37);a.limit=1;break;
    case 32:play(125);break;
    case 38:speak(83);a.limit=8;break;
    case 39:g.guitar=1+roll(8);a.limit=14;play(45);break;
    case 40:a.limit=6;break;
    case 41:a.limit=5;play(69);break;
    case 42:a.limit=6;play(37);break;
    case 43:a.limit=5;play(242);break;
    case 44:a.limit=2;speak(62+roll(6));break;
    case 46:a.limit=9;break;
    case 47:play(79);break;
    case 48:a.limit=7;play(95);break;
    case 49:speak(51+roll(5));a.limit=4;break;
    case 50:a.limit=4;play(295);break;
    case 51:a.limit=9;break;
    case 52:a.limit=5;g.distort=5;break;
    case 53:a.limit=7;break;
    case 54:a.limit=10;g.lol=0;play(92);break;
    case 55:a.limit=7;break;
    }
}
void repel(int i){
    if(i==47||i>=50)g.ai[i]=0;
    resetEnemy(i);
}
void updateActor(int i,float dt){
    auto& a=g.a[i];
    if(i==1||i==12||i==29)return;
    if(!active(i)){
        if(plushie(i))return;
        if((i==15||i==17)&&!g.view)return;
        if(i==3&&(g.figurine||watching(5)))return;
        if(i==22&&g.temp<90)return;
        if(i==42&&g.noise<3)return;
        if(i==48&&(g.device==5||(g.noise<3&&g.temp<85)))return;
        if(i==2&&g.device==5)return;
        if(i==13&&a.next<=0)return;
        if(i==25&&g.light&&!a.step){conclude(false,i);return;}
        if(i==25&&!g.light)a.step=0;
        if(i==16&&g.light){a.next=max(a.next,4.f);return;}
        a.next-=dt*((i==0||i==16)&&g.temp>80?1.8f:1.f);
        if(a.next<=0)trigger(i);
        return;
    }
    if(plushie(i)&&g.cam==2)return;
    if(vent(i)||duct(i)||i==0){
        if(duct(i)){
            if(g.device==2&&i!=33){repel(i);return;}
            if(g.lure==a.lane&&i!=37)return;
            if(g.lure==a.lane&&i==37)dt*=.65f;
        }
        if(vent(i)&&i!=45&&i!=30&&g.snare==a.lane&&a.step<4){repel(i);play(20);return;}
        if(a.step<4){
            a.limit-=dt;
            if(a.limit<=0){
                a.step++;a.limit=a.step==4?3.5f-g.ai[i]*.08f:2.f;
                if(a.step==4)play(i==30?41:i==45?166:43);
            }
            return;
        }
        if((i==0&&(g.doors&1))||(duct(i)&&g.duct==a.lane)||(vent(i)&&(g.doors&4)&&i!=7)){
            repel(i);play(79);g.coins++;return;
        }
        if(i==7&&(g.doors&4))return;
        if(i==10&&a.step==4&&a.limit<1&&roll(4)==0){a.step++;a.limit=6;}
    }
    bool safe=false;
    switch(i){
    case 2:safe=g.device==5;break;
    case 4:safe=g.closed==g.hugs;break;
    case 5:case 6:case 11:case 13:safe=g.mask;break;
    case 8:case 9:case 47:safe=g.doors&8;break;
    case 15:case 17:safe=g.view!=1||a.lane!=g.cam;break;
    case 16:case 18:case 25:safe=g.light;break;
    case 20:safe=g.doors&1;break;
    case 21:safe=g.doors&2;break;
    case 22:safe=g.temp<100&&(g.doors&3)==3;break;
    case 24:
        if(!g.view&&((g.pan>=36)==bool(a.lane)))g.cursor+=dt;else g.cursor=0;
        if(g.cursor>=1.8f){conclude(false,i);return;}break;
    case 28:safe=g.doors&(1<<a.lane);break;
    case 38:safe=g.device==2;break;
    case 40:safe=g.sign==a.lane;break;
    case 42:safe=g.noise<3;break;
    case 46:if(a.limit<3&&!a.step){a.step=1;play(44);}break;
    case 48:safe=g.device==5;break;
    case 51:safe=watching(6);break;
    case 54:safe=g.lol>=3;break;
    case 55:safe=g.device==3;break;
    }
    if(safe){repel(i);if(i==25)a.step=1;if(i==8||i==9||i==47||i==20||i==21||i==28){play(79);g.coins++;}return;}
    a.limit-=dt;
    if(a.limit>0)return;
    switch(i){
    case 8:g.blind=7;play(21);break;
    case 9:g.dark=7;play(21);break;
    case 15:g.noiseBurst=8;play(45);break;
    case 16:case 17:g.distort=1;g.view=0;play(24);for(int j:vents)g.a[j].next-=5;break;
    case 24:case 31:case 41:case 43:case 44:case 52:case 53:break;
    case 54:g.noiseBurst=10;play(93);break;
    case 26:g.lock=8;play(22);break;
    case 32:g.noiseBurst=5;play(19);break;
    case 49:g.noiseBurst=20;break;
    default:conclude(false,i);return;
    }
    repel(i);
}
void simulate(unsigned t,unsigned keys,float dt){
    control(t,keys,dt);if(page!=Night)return;
    float last=g.time;g.time+=dt;
    for(int k=0;k<3;k++){
        int when=45+90*k,i=g.threats[k];
        if(last<when&&g.time>=when&&g.ai[i])trigger(i);
    }
    if(int(g.time/10)!=int(last/10)){
        g.coin[1+roll(8)]=true;
        if(g.ai[1]&&g.ai[3])g.figurine^=1;
    }
    if(g.ai[29]&&g.time>=g.show){
        if(!watching(6)){conclude(false,29);return;}
        g.show+=45;play(14);
    }
    if(g.time>=270){conclude(true);return;}
    if(g.off){g.black+=dt;if(g.black>7)conclude(false,0);return;}
    for(float* p:{&g.blind,&g.jam,&g.lock,&g.noiseBurst,&g.silence,&g.glitch,&g.distort,&g.maskTime,&g.flipTime,&g.dark})*p=max(0.f,*p-dt);
    g.fish+=dt;g.spin+=g.fan?dt*18:0;
    int shut=0;
    for(int j=0;j<4;j++){
        bool closed=g.doors>>j&1;shut+=closed;
        g.travel[j]=clamp(g.travel[j]+(closed?dt:-dt)*5,0.f,1.f);
    }
    g.usage=1+shut+g.fan+(g.view!=0)+g.light+(g.device>=2)+(g.device==2||g.device==3);
    g.noise=g.silence>0?0:g.fan+(g.device==1||g.device==2||g.device==3)*2+(g.noiseBurst>0)*4+shut/2;
    g.energy-=dt*max(.025f,.117f*g.usage-(g.device==1?.107f:0));
    g.temp=clamp(g.temp+dt*(g.device==2?4:g.device==3?-4:g.fan?-.48f:.7f),50.f,120.f);
    g.air-=dt*(g.device==4?.37f:2.1f);
    if(g.air< -12){g.view=0;g.distort=1;g.air=50;g.energy-=3;}
    if(g.energy<=0){g.energy=0;g.off=true;g.view=g.doors=0;music(-1);speak(88);return;}
    g.box=clamp(g.box+dt*(g.device==5?5:-1.8f-g.ai[12]*.12f),0.f,100.f);
    if(g.ai[12]&&!g.box){conclude(false,12);return;}
    if(g.time>=g.spawn){
        g.spawn=999;g.dd=1;speak(g.maxMode?5:roll(2)?112:222);
        g.phase=int(g.time)+7;
    }
    if(g.dd&&g.time>=g.phase){
        int id=roll(56);
        if(g.maxMode)id=49+g.dd;
        else for(int j=0;j<56&&g.ai[id];j++)id=(id+1)%56;
        g.ai[id]=max(int(g.ai[id]),5+roll(16));resetEnemy(id);
        g.points+=id>=50?100:10;
        if(id>=50)g.a[id].next=1;
        play(223);say("A NEW CHALLENGER!",2);
        if(g.maxMode&&g.dd<6){g.dd++;g.phase+=9;}else g.dd=0;
    }
    for(int i=0;i<56&&page==Night;i++)if(g.ai[i])updateActor(i,dt);
    if(page==Night)music(g.device==5?34:watching(4)?(g.track==0?34:g.track==1?56:211):298,
        watching(4)&&g.ai[2]&&!active(2)?61:g.device==3?17:g.fan?6:-1);
}
