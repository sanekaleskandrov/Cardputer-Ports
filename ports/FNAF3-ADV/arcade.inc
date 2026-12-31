#include "platforms.inc"
constexpr const char* games[]={"BB'S AIR ADVENTURE","MANGLE'S QUEST","CHICA'S PARTY","STAGE 01","RWQFSFASXC","HAPPIEST DAY"};
constexpr int songs[]={38,43,46,50,52,14};
struct Retro{
    int id,room,bits,food,step,face,goal;
    float x,y,vy,end,kid;
    bool practice,ground,moving;
}m;
void arcade(int id,bool practice){
    m={};m.id=id;m.practice=practice;m.ground=true;m.x=260;m.y=668;m.kid=2700;
    if(id==2){m.x=1120;m.room=1;}
    if(id==3)m.room=6;
    enter(Arcade);audioOff();music(songs[id]);
}
void finishArcade(int bit){
    if(bit&&!m.practice){s.secrets|=bit;save();}
    m.goal=bit;m.end=2.2f;play(bit?49:29);
}
void exitArcade(){
    audioOff();
    if(m.practice){enter(ArcadeList,m.id);music(60);}
    else {g.view=Office;g.code=0;g.cakes=0;enter(Night);music(66,67);}
}
void afterShift(){
    audioOff();
    if(night==6){enter(Fire);music(20);return;}
    m={};m.x=108;m.y=46;m.id=night-1;m.face=3;
    enter(Follow);music(17);
}
void nextShift(){
    if(night==5){enter(Ending);music(s.secrets&32?61:14);}
    else ready(night+1);
}
constexpr int pathDir[]={3,3,0,1,1};
void follow(unsigned t,unsigned keys,float dt){
    if(t&Pause){nextShift();return;}
    if(m.end>0){
        if((m.end-=dt)<=0||confirm(t))nextShift();
        return;
    }
    int dx=!!(keys&Right)-!!(keys&Left),dy=!!(keys&Brake)-!!(keys&Gas);
    m.moving=dx||dy;
    if(m.moving)m.face=dx>0?0:dx<0?2:dy<0?1:3;
    m.x=clamp(m.x+dx*dt*87,12.f,228.f);m.y=clamp(m.y+dy*dt*74,14.f,122.f);
    if(m.step==5){
        if(night!=5||m.x>155){m.end=night==5?5:2;play(night==5?28:26);}
        return;
    }
    int d=pathDir[m.step];
    if((d==0&&m.x>223&&m.y>41&&m.y<99)||(d==1&&m.y<18&&m.x>88&&m.x<152)||
       (d==3&&m.y>119&&m.x>88&&m.x<152)){
        m.step++;m.x=d==0?25:120;m.y=d==1?105:d==3?27:69;play(4);
    }
}
constexpr int pickups[][4]={
    {0,646,482,1246},{0,742,484,1246},{0,388,416,1246},{0,188,332,1246},
    {0,474,254,1246},{0,548,252,1246},{0,786,230,1246},
    {1,673,504,1260},{1,1393,471,1264},{1,2191,419,1262},{1,1801,334,888},
    {2,1283,513,883},{2,1972,240,883},{2,2334,505,883},{2,2659,505,883},
    {2,2679,610,887},{2,2375,610,887},{2,1678,610,887},{2,1224,610,887}
};
int triangle(int n,int width){return width-abs(n%(2*width)-width);}
bool near(float x,float y){return abs(int(m.x-x))<67&&abs(int(m.y-53-y))<84;}
bool hasCake(){return (s.secrets&2)||m.practice;}
void platform(unsigned t,unsigned keys,float dt){
    if(m.end>0){if((m.end-=dt)<=0||confirm(t))exitArcade();return;}
    int j=m.id,dx=!!(keys&Right)-!!(keys&Left);
    m.moving=dx!=0;if(dx)m.face=dx<0;
    if(j==4&&t&(Action|Use)){
        m.room=(m.room+1)%5;play(4);m.x=1024*(m.room%3)+min(940.f,m.x-1024*int(m.x/1024));m.y=665;
    }
    if(j==3){
        if(t&Brake&&m.room<6){m.room+=3;m.y=320;play(4);}
        // Slip through the ceiling from the stage at the left of a room.
        if(m.y<390&&m.x-int(m.x/1024)*1024<490&&m.room>=3){
            m.room-=3;m.y=580;m.vy=0;play(4);
        }
    }
    if((t&(Hand|Gas|Jump))&&(m.ground||j==4)){
        m.vy=-850;m.ground=false;play(j==0?39:j==1?44:j==2?47:51);
    }
    int left=j==2?1050:j==4?1024*(m.room%3)+36:35;
    int right=j==0?994:j==4?left+950:3010;
    float rest=dt;
    while(rest>0){
        float delta=min(rest,.016f);rest-=delta;
        m.x=clamp(m.x+dx*440*delta,float(left),float(right));
        float old=m.y;m.vy+=delta*1540;m.y+=m.vy*delta;
        m.ground=false;
        if(m.vy>=0){
            if(j==3&&m.x-int(m.x/1024)*1024<490&&old<=580&&m.y>=580)m.y=580,m.ground=true;
            for(auto& q:ledges){
                if(q[0]!=j||q[2]>668||m.x<q[1]-26||m.x>q[1]+q[3]+26)continue;
                if(old<=q[2]&&m.y>=q[2])m.y=q[2],m.ground=true;
            }
            if(m.y>=668)m.ground=true,m.y=668;
            if(m.ground)m.vy=0;
        }
        if(m.y<100)m.y=100,m.vy=0;
    }
    if(j!=4)m.room=int(m.x/1024)+(j==3?(m.room/3)*3:0);
    int i=0;
    for(auto& q:pickups)if(q[0]==j){
        int mask=1<<i++;
        if(m.bits&mask||!near(q[1],q[2]))continue;
        if(j==2&&i>4&&!m.food)continue;
        m.bits|=mask;m.food+=i>4?-1:1;play(i>4&&j==2?49:42);
    }
    if(j==1){
        m.kid=980+triangle(int(age*215+1650),1700);
        if(near(m.kid,600)&&m.y>548){m.x=260;m.bits=0;play(29);}
    }
    if(j==0&&m.bits==127){
        if(m.x<85&&m.y<450)finishArcade(hasCake()?1:64);
        else if(m.x>920)finishArcade(0);
    }
    if(j==1&&m.bits==15&&m.x>2880)finishArcade((s.secrets&64)||m.practice?2:0);
    if(j==2&&m.bits==255&&m.x<1115)finishArcade(hasCake()?4:0);
    if(j==3&&m.room==2&&m.x>2780)finishArcade(hasCake()?8:0);
    if(j==4&&m.room==4&&m.x<1160)finishArcade(hasCake()?16:0);
    if(j==5&&m.x>2600)finishArcade((s.secrets&31)==31||m.practice?32:0);
}
void retro(unsigned t,unsigned keys,float dt){
    if(page==Follow){follow(t,keys,dt);return;}
    if(t&Pause){exitArcade();return;}
    if(t&Reset){arcade(m.id,m.practice);return;}
    platform(t,keys,dt);
}
void drawFollow(){
    backdrop(335);shade(0,0,W,H);
    for(int x:{0,151})for(int y:{0,122})fill(x,y,89,13,0x214c);
    for(int x:{0,229})for(int y:{0,94})fill(x,y,11,41,0x214c);
    if(!m.step){image(333,32,14,146,34);image(331,51,12,25,34);image(330,151,14,25,33);}
    else if(m.step<5){
        for(int x:{30,151})for(int y:{24,81})image(1154+((m.step+y)%4),x,y,56,28);
        if(m.step==3)mid(457,32,42,120,63);
    }
    if(m.step<5){
        int d=pathDir[m.step],x=d==0?209:120,y=d==3?106:d==1?24:67;
        mid(d==3?1201:d==0?1199:1203,25,34,x,y);
        image(1005,82,61,75,9);
    }else{
        for(int i=0;i<min(m.id,4);i++)mid(i==0?401:i==1?410:i==2?420:452,44,17,43+49*i,92);
        if(m.id==4){
            for(int i=0;i<4;i++)mid(421,11,17,52+i*26,53);
            mid(suit[m.end>0?clamp(int((5-m.end)*3),0,10):0],30,42,193,54);
        }
        if(m.end<=0||m.id!=4)mid(1205+(int(age*8)&1),22,39,m.end>0?int(m.x)+15:181,65);
        if(m.id!=4)mid(371,44,18,120,22);
    }
    constexpr int actors[][8]={{1141,1142,1143,1149,1150,1151,1152,1153},{1209,1210,1213,1214,1211,1212,1215,1216},
        {1217,1218,1219,1220,1221,1222,1223,1224},{1225,1226,1227,1228,1229,1230,1231,1232},{421,422,423,424,429,440,442,443}};
    if(m.end>0&&m.id<4)mid(m.id==0?401:m.id==1?410:m.id==2?420:452,50,20,m.x,m.y);
    else mid(actors[m.id][2*m.face+(m.moving?int(age*9)&1:0)],m.id==4?12:25,m.id==4?18:32,m.x,m.y);
    for(int k=0;k<21;k++)fill((k*101)%240,(k*53+int(age*96))%135,1,3,0x326c);
    if(s.hints)stripe(125,tr("WASD ИДТИ   ESC ПРОПУСТИТЬ","WASD WALK   ESC SKIP"));
}
void drawArcade(){
    int j=m.id,x0=(m.room%3)*1024,anim=int(age*8)&1;
    backdrop(2000+j*9+m.room);
    auto sx=[&](int x){return (x-x0)*240/1024;};
    auto sy=[](int y){return y*135/768;};
    u16 col=j==0?0x325f:j==1?0x996f:j==2?0x2586:dim;
    fill(0,117,240,4,col);
    int total=0,got=0;
    for(auto& q:pickups)if(q[0]==j){
        bool taken=m.bits&(1<<total++);
        if(taken)got++;
        if(!taken||(j==2&&total>4))mid(taken?898:q[3],16,17,sx(q[1]),sy(q[2]));
    }
    if(j==1)mid(1266+(int(age*7)%4),25,27,sx(m.kid),104);
    if(j==0&&got==7){mid(1254,18,23,222,106);mid(hasCake()?1255:1250+int(age*6)%3,16,19,14,57);}
    if(j==1&&got==4)mid(1257,26,29,sx(2940),101);
    if(j==2&&got==8)mid(1255,16,19,sx(1090),108);
    if(j==3){
        if(m.room==2)mid(1255,16,19,sx(2854),108);
        else fill(0,102,115,15,0x7290);
    }
    if(j==4&&m.room==4)mid(1291,16,19,sx(1110),108);
    if(j==5){
        for(int i=0;i<4;i++)if(m.practice||(s.secrets&(1<<(i?i+1:0))))mid(i==0?24:i==1?65:i==2?70:73,17,25,sx(2151+i*102),104);
        mid(m.goal?23:1255,15,20,sx(2854),107);
        if(m.goal)mid(81,28,30,sx(2686),86);
        for(int k=0;k<7;k++)mid(1246+k%3+2*(k%3!=0),14,20,sx(2120+105*k),47+k%3*8-(m.goal?int(40*(2.2f-m.end)):0));
    }
    constexpr int hero[]={1244,1258,875,915,1281,21};
    int id=j==4?1287+int(age*8)%4:hero[j]+m.face;
    int height=j==1?15:j==3?30:j==4?32:22;
    image(id,sx(m.x)-10,sy(m.y)-height-(m.moving?anim:0),21,height);
    fill(0,0,W,13,0);text(4,3,games[j],j==2?gold:ice);
    if(total){num(204,3,got);text(211,3,"/");num(218,3,total);}
    if(j==3||j==4){text(183,3,j==3?"S":"E");num(205,3,m.room+1);}
    if(m.end>0)stripe(58,m.goal?tr("ПОДАРОК","GIFT"):"EXIT",green);
    if(s.hints)stripe(125,j==4?tr("E СМЕНА МИРА   ПРОБЕЛ ПРЫЖОК","E SWITCH WORLD   SPACE JUMP"):
        j==3?tr("W ПРЫЖОК СО СЦЕНЫ   S ВНИЗ","W JUMP FROM STAGE   S DOWN"):tr("A/D ИДТИ  W ПРЫЖОК  R ЗАНОВО","A/D MOVE  W JUMP  R RESTART"));
}
