constexpr int hz=50;
constexpr int budget[]={60,90,110,132,108,168,152,150};
float wrap(float a){while(a>=pi)a-=2*pi;while(a< -pi)a+=2*pi;return a;}
u32 packPose(Pose p){
    unsigned x=int((p.x+48)*16+.5f),z=int((p.z+60)*16+.5f);
    return x|(z<<13)|(unsigned(int(wrap(p.a)*128/pi))<<24);
}
Pose unpackPose(u32 v){return {(v&8191)/16.f-48,((v>>13)&2047)/16.f-60,(v>>24)*pi/128};}
Pose replay(int id,int t){
    int last=game.length[id]-1,k=min(t/5,last);
    auto a=unpackPose(ghosts.frame[id][k]),b=unpackPose(ghosts.frame[id][min(k+1,last)]);
    float u=.2f*(t%5);
    return {a.x+(b.x-a.x)*u,a.z+(b.z-a.z)*u,a.a+wrap(b.a-a.a)*u};
}
bool active(int id){return step<5*(game.length[id]-1);}
void resetCar(){
    auto& car=cars[driver];player={car.x,car.z,car.angle};heading=player.a;
    speed=turn=flash=0;step=damage=impact=earned=toast=0;shield=perk==1;
    clockTicks=game.remaining;collected=game.taken;
    ghosts.frame[driver][0]=packPose(player);game.length[driver]=1;
    enter(Brief);
}
void beginLevel(bool resume){
    if(!load(level))return;
    if(!resume){
        game.level=level;game.done=game.taken=0;game.remaining=hz*budget[level];
        memset(&ghosts,0,sizeof ghosts);memset(game.length,0,sizeof game.length);
    }
    driver=game.done;perk=0;
    if(driver==carCount){enter(Complete);return;}
    resetCar();
}
void leave(){
    if(practice||!game.done)restore();
    title();
}
void launch(){
    enter(Drive);auto& c=cars[driver];
    play(perk==3?8:c.ignition);motor={c.engine,0};
}
void finishDrive(){
    int len=(step+4)/5+1;
    ghosts.frame[driver][len-1]=packPose(player);game.length[driver]=len;
    game.remaining=clockTicks;game.taken=collected;game.done=++driver;
    if(driver==carCount){
        play(5);game.cleared|=1<<level;game.best[level]=max(game.best[level],game.remaining);
        enter(Complete);
    }else{play(1);perk=0;resetCar();}
    save();
}
void rewindDrive(){
    if(!practice){
        if(game.remaining<=hz){enter(TimeUp);return;}
        game.remaining-=hz;
    }
    rewindTo=step;play(3);enter(Rewind);
}
void crash(bool water){
    if(impact)return;
    flash=.23f;impact=32;
    if(shield){shield=false;play(1);toastMsg("Броня");return;}
    play(water?6:2);damage=1;speed*=.32f;
    toastMsg(water?"Вода!":"Авария!");
}
int tile(float x,float z){
    if(x< -43||x>=227||z< -55||z>=55)return 2;
    return road[int(z+60)][int(x+48)]&7;
}
bool blocked(int t,int flags){return flags&1?t!=3&&t!=4:t==2||(t==3&&!(flags&2));}
bool obstacle(float x,float z,int flags){
    constexpr float r=.66f;
    return blocked(tile(x-r,z),flags)||blocked(tile(x+r,z),flags)||
           blocked(tile(x,z-r),flags)||blocked(tile(x,z+r),flags);
}
bool available(int i){return !(collected&(1u<<i)) && bonus[i].first<=driver+1;}
void physics(unsigned keys){
    if(impact)impact--;
    if(toast)toast--;
    flash=max(0.f,flash-.02f);
    auto& c=cars[driver];float x=player.x,z=player.z;
    const int steer=!!(keys&Right)-!!(keys&Left);
    int surface=tile(x,z);
    float target=c.speed*(damage?.58f:1.f)*(perk==3?1.32f:1.f);
    if(surface==1&&perk!=2)target*=.75f;
    if(keys&Brake)target*=.38f;
    speed+=(target-speed)*.084f;
    turn+=(steer-turn)*(perk==2?.56f:.34f);
    player.a=wrap(player.a+turn*(1.55f+1.50f*c.turn)*.02f);
    heading+=wrap(player.a-heading)*(perk==2?.84f:.36f);
    float dx=sinf(heading)*speed*.02f,dz=-cosf(heading)*speed*.02f;
    if(obstacle(x+dx,z+dz,c.flags)){
        int next=tile(x+3*dx,z+3*dz);
        bool water=next==3&&!(c.flags&3);
        crash(water);
        if(water){rewindDrive();return;}
        // Slide along a facade; turning is possible even at zero velocity.
        if(!obstacle(x+dx,z,c.flags))player.x+=dx;
        else if(!obstacle(x,z+dz,c.flags))player.z+=dz;
        else if(!obstacle(x-dx,z-dz,c.flags)){player.x-=dx;player.z-=dz;}
    }else{player.x+=dx;player.z+=dz;}
    step++;
    if(step%5==0){
        ghosts.frame[driver][step/5]=packPose(player);game.length[driver]=step/5+1;
    }
    for(int i=0;i<driver;i++)if(active(i)&&step>36&&((cars[i].flags^c.flags)&1)==0){
        auto other=replay(i,step);
        float u=other.x-player.x,v=other.z-player.z;
        if(abs(u)>9||abs(v)>9)continue;
        float radius=.43f*(c.width+cars[i].width);
        float along=clamp(u*sinf(player.a)-v*cosf(player.a),-.29f*c.length,.29f*c.length);
        if(sq(u-along*sinf(player.a))+sq(v+along*cosf(player.a))<sq(radius))crash(false);
    }
    for(int i=0;i<bonusCount;i++)if(available(i)&&sq(player.x-bonus[i].x)+sq(player.z-bonus[i].z)<11){
        collected|=1u<<i;earned=bonus[i].value;clockTicks+=earned*hz;
        play(4);toastMsg(earned==4?"+4 сек":"+8 сек");
    }
    if(!practice && --clockTicks<=0){play(2);enter(TimeUp);return;}
    if(sq(player.x-c.gx)+sq(player.z-c.gz)<27){finishDrive();return;}
    if(step>=(limit-1)*5)rewindDrive();
}
void update(unsigned keys,unsigned edge,float dt){
    int x=!!(edge&Right)-!!(edge&Left),y=!!(edge&Brake)-!!(edge&Gas);
    bool ok=edge&Start,back=edge&Pause;
    if(edge&Map)mute=!mute;
    if(edge&CameraKey)wide=!wide;
    if(mode!=Drive&&(x||y||ok||back))play(0);
    switch(mode){
    case Radio:
        if(x){level=(level+x+8)%8;music={musicBase+level,0};}
        if(y)practice=!practice;
        if(edge&Horn){fromHelp=mode;enter(Help);}
        else if(back)enter(Quit);
        else if(ok||edge&Reset){
            bool resume=!practice&&game.done&&level==game.level&&!(edge&Reset);
            if(!resume&&!practice&&game.done&&game.done<levels[game.level].count)enter(Replace);
            else beginLevel(resume);
        }
        break;
    case Quit:case Replace:
        if(x||y)choice^=1;
        if(back||(ok&&!choice))enter(Radio);
        else if(ok){if(mode==Quit)exitRequested=true;else beginLevel(false);}
        break;
    case Help:if(back||ok||edge&Horn)enter(fromHelp);break;
    case Brief:
        if(back)leave();
        else if(ok)launch();
        else if((edge&Action)&&driver){step=0;finishedReplay=false;enter(Replay);}
        else if(edge&Horn){fromHelp=mode;enter(Help);}
        else if(x||edge&Use){perk=(perk+4+(x?x:1))%4;shield=perk==1;}
        break;
    case Paused:
        if(y)choice=(choice+y+4)%4;
        if(back||(ok&&choice==0))enter(Drive);
        else if(ok&&choice==1)rewindDrive();
        else if(ok&&choice==2){fromHelp=mode;enter(Help);}
        else if(ok)leave();
        break;
    case Drive:
        if(back){enter(Paused);break;}
        if(edge&Reset){rewindDrive();break;}
        if(edge&Horn)play(cars[driver].horn);
        carry+=dt;
        while(carry>=.019999f&&mode==Drive){carry-=.02f;physics(keys);}
        break;
    case Rewind:
        step=max(0,int(rewindTo*(1-age*1.65f)));
        player=replay(driver,step);
        if(age>=.62f||ok)resetCar();
        break;
    case TimeUp:
        if(back)leave();else if(ok)beginLevel(false);
        break;
    case Complete:
        if(back)leave();
        else if(edge&Action){step=0;finishedReplay=true;enter(Replay);}
        else if(ok){
            if(level==7)leave();else{level++;beginLevel(false);}
        }
        break;
    case Replay:{
        step=int(age*hz);
        bool moving=false;for(int i=0;i<driver;i++)moving|=active(i);
        if(ok||back||!moving){if(finishedReplay)enter(Complete);else resetCar();}
        break;
    }
    }
}
