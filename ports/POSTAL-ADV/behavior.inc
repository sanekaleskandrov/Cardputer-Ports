enum Behavior {Guard,Advance,Engage,Retreat,Popout,RunShoot,HelpCall,Hide,March,Panic,Walk,Hold};
bool triggered(const Pylon& p){
    int x=int(hero.x)-p.rx,y=int(hero.y)-p.ry;
    if(unsigned(x)>=150 || unsigned(y)>=150)return false;
    int bit=(y/6)*25+x/6;
    return p.bits[bit>>3]&(1<<(bit&7));
}
Pylon* nearby(Entity& e){
    Pylon* found=nullptr;float closest=45*45;
    for(int j=0;j<plan.zones;j++){
        auto& p=pylons[j];float d=sq(e.x-p.x)+sq(e.y-p.y);
        if(d<closest){found=&p;closest=d;}
    }
    return found;
}
void decide(Entity& e,float d,Pylon* post){
    int type=post?post->kind:0;
    int input[]={e.action,post && triggered(*post),d>160000?4:d>40000?3:d>8100?2:d>1600?1:0,
                 e.hp/34,hero.hp>400?3:hero.hp>200?2:1,e.user,type==11,type==12,type==13,
                 e.wound>0,helpTime>0 && d<180*180,globalAttack,0,e.panic>0};
    int cursor=rules[e.logic*2]+256*rules[e.logic*2+1];
    while(cursor<int(sizeof rules)-1 && rules[cursor]!=255){
        int n=rules[cursor++],out=rules[cursor++];
        if(cursor+2*n>int(sizeof rules)){fault="BAD RULE";return;}
        bool match=true;
        for(int j=0;j<n && match;j++){
            int var=rules[cursor+j*2],test=rules[cursor+j*2+1];
            if(var>=14){fault="BAD AI VARIABLE";return;}
            int value=input[var],arg=test&15;
            match=test<16?value==arg:test<32?value!=arg:test<48?value<arg:value>arg;
        }
        cursor+=2*n;
        if(match){
            if((out&15)!=15)e.action=out&15;
            if(out&48)e.user=((out>>4)&3)-1;
            if(out&192)globalAttack=(out>>6)==2;
            return;
        }
    }
}
int gunType(const Entity& e){
    switch(e.gun){
    case 28:case 53:case 54:case 55:case 29:return 0;
    case 30:return 1;
    case 41:return 2;
    case 7:case 56:return 3;
    case 6:return 4;
    case 39:return 5;
    case 16:return 6;
    case 13:return 7;
    case 50:return 8;
    default:return e.type==3?4:e.type==4 || e.type==26 || e.type==38?3:0;
    }
}
int gunModel(const Entity& e){
    if(!hostile(e))return -1;
    if(e.gun==28 || e.gun==55)return 16;
    if(e.gun==53)return 32;
    if(e.gun==54)return 33;
    if(e.gun==56)return 35;
    return weapons[gunType(e)];
}
void attack(Entity& e,int i,float distance){
    int gun=gunType(e);
    float error=e.type==turret?0:(rnd(201)-100)*(.0021f-difficulty*.0006f);
    float a=e.angle+error;
    if(gun<3)bullets(e,a,gun,i);
    else {
        bool toss=gun==3 || gun==6;
        float speed=toss?clamp(distance*1.35f,24.f,100.f):125.f;
        spawn(e,a,speed,gun==3?1.5f:gun==6?.96f:gun==8?.4f:1.75f,gun,i,gun==8?16:100);
    }
    e.delay=(gun>=3 && gun!=8?2.f:gun==8?.13f:e.gun==29 || e.gun==53?.62f:1.12f)
             *(1.28f-.22f*difficulty)+rnd(35)*.01f;
    if(e.action==RunShoot)e.delay=2;
    pose(e,2,0);e.frame=0;
    constexpr int sounds[]={3,2,82,5,6,6,10,9,8};
    play(e.gun==29?1:sounds[gun],3);
}
void burn(Entity& e,float dt){
    if(e.fire<=0 || e.hp<=0)return;
    int tick=int(e.fire*6);
    e.fire-=dt;
    if(tick!=int(e.fire*6))hurt(e,7);
}
void track(Entity& e,int i,float d,float rx,float ry,float dt){
    auto& t=towers[e.origin];
    float delta=atan2f(ry,rx)-e.angle;
    if(delta>3.141593f)delta-=6.283185f;
    if(delta<-3.141593f)delta+=6.283185f;
    float step=t.rate*dt*.017453293f;
    e.angle+=clamp(delta,-step,step);
    if(e.angle>3.141593f)e.angle-=6.283185f;
    if(e.angle<-3.141593f)e.angle+=6.283185f;
    e.delay-=dt;
    if(fabsf(delta)<=step && d*4<t.rangeSq && e.delay<=0 && t.rounds && clearLine(e,hero)){
        attack(e,i,sqrtf(d));t.rounds--;e.delay=t.delay*.001f;
    }
    pose(e,e.act==2 && e.frame<.4f?2:0,dt);
}
void actors(float dt){
    for(int i=0;i<population;i++){
        auto& e=npc[i];e.hit-=dt;e.alert-=dt;e.wound-=dt;e.panic-=dt;e.think-=dt;e.turn-=dt;
        e.muzzle-=dt;burn(e,dt);
        if(e.hp<=0){e.frame+=dt;continue;}
        float rx=hero.x-e.x,ry=(hero.y-e.y)/tilt,d=rx*rx+ry*ry;
        if(e.type==turret){track(e,i,d,rx,ry,dt);continue;}
        bool enemy=hostile(e);
        if(d>400*400 && e.alert<=0){pose(e,0,dt);continue;}
        if(!enemy && noise>0 && d<190*190)e.panic=4;
        auto post=nearby(e);
        if(e.think<=0){
            decide(e,d,post);e.think=.18f+.01f*(i%6);
        }
        if(e.hit>0 && e.hp>0 && e.fire<=0){pose(e,5,dt);continue;}
        bool sees=enemy && d<sq(146.f+difficulty*14) && clearLine(e,hero);
        if(sees){
            if(e.alert<=0){
                if(voices[2].id<0)play(level>=20?75+cosmetic(2):cosmetic(4)?15+cosmetic(3):74,2);
                helpTime=.55f;
            }
            e.alert=5;e.delay-=dt;
        }
        int action=e.action;
        if(e.fire>0)action=Panic;
        bool cover=post && (action==Popout || action==RunShoot || action==Hide);
        bool hidden=cover && action==Popout && !triggered(*post) && e.wound<=0 && d>1600;
        int gun=gunType(e);
        float maxRange=gun==1 || gun==2?94:gun==8?46:gun==3 || gun==6?100:148;
        bool firing=sees && !hidden && action!=Panic && d<sq(maxRange);
        if(firing)e.angle=atan2f(ry,rx);
        if(firing && e.delay<=0 && grace<=0)attack(e,i,sqrtf(d));
        if(e.act==2 && e.frame<.27f){pose(e,2,dt);continue;}
        int anim=1;float dx=rx,dy=ry,speed=33+2*difficulty;
        if(action==Panic || action==Retreat){
            dx=-rx;dy=-ry;speed=40;
            if(e.fire>0)anim=10;
            else if(e.type==9)anim=13;
            else if(enemy && firing)anim=8;
        }else if(action==March || action==Walk){
            if(e.turn<=0){e.angle+=rnd(150)*.01f-.75f;e.turn=1.2f+rnd(26)*.1f;}
            dx=cosf(e.angle)*20;dy=sinf(e.angle)*20;speed=14;anim=action==March?12:6;
        }else if(cover){
            bool out=!hidden && action!=Hide;
            dx=(out?post->tx:post->x)-e.x;dy=((out?post->ty:post->y)-e.y)/tilt;
            if(sq(dx)+sq(dy)<6){pose(e,hidden?4:0,dt);continue;}
            if(firing)anim=7;
        }else if(action==Guard || action==Hold || (firing && d<sq(50.f+i%5*7))){
            pose(e,!sees && e.alert>0?9:0,dt);continue;
        }else if(!sees){
            int a=routeCell(e.x,e.y),dir=layers[a]>>4;
            int b=a+(dir==1?1:dir==2?-1:dir==3?gw:dir==4?-gw:0);
            if(a!=b && !clearLine(e,{float(b%gw*6+3),float(b/gw*6+3)}))b=a;
            dx=(b%gw)*6+3-e.x;dy=((b/gw)*6+3-e.y)/tilt;
        }else if(firing)anim=7;
        float length=sqrtf(dx*dx+dy*dy);
        if(length<.1f){pose(e,0,dt);continue;}
        if(!firing)e.angle=atan2f(dy,dx);
        float step=min(length,speed*dt)/length;
        Position old=e;move(e,dx*step,dy*tilt*step);
        if(dist(e,old)<.001f){
            e.angle+=1.57f;
            float side=(i&1)?1:-1;move(e,-dy*step*side,dx*step*tilt*side);
        }
        pose(e,anim,dt);
    }
}
