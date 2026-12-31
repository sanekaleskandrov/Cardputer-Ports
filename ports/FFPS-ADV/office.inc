constexpr const char* tasks[]={"ORDER CUPS","ORDER PLATES","ORDER NAPKINS","ORDER UTENSILS","ORDER PIZZA KITS",
    "PRINT FLYERS","PRINT POSTERS","PRINT MENUS","UNCLOG TOILETS","CLEAN OVENS","REPLACE BULBS",
    "HI-SPEED UPLINK","X2 PRINTER","HIRE HANDYMAN"};
constexpr const char* names[]={"MOLTEN FREDDY","SCRAPTRAP","SCRAP BABY","LEFTY"};
constexpr int attack[4][16]={
    {1607,1609,1610,1611,1612,1613,1614,1615,1617,1618,1619,1620,1621,1622,1623,1680},
    {1725,1726,1727,1740,1741,1742,1743,1744,1745,1747,1771,1773,1775,1777,1792,1794},
    {1632,1634,1636,1638,1648,1649,1654,1665,1666,1667,1668,1669,1671,1672,1673,1679},
    {1796,1798,1808,1813,1815,1817,1819,1834,1836,1838,1840,1859,1860,1861,1862,1863}};
struct Shift{
    int done,tab,room,task,mode,lure,loc[4],ad,face,tutorial;
    float temp,work,total,turn,move[4],warn[2],boot,adWait,adTime,still,scan,shine;
    bool fan,on,zoom;
    int folder;
}g;
void beginNight(){
    g={};g.task=g.ad=-1;g.on=g.fan=true;g.room=2;g.temp=60;g.adWait=20;g.zoom=s.settings&1;
    for(int j=0;j<4;j++){g.loc[j]=roll(5);g.move[j]=3+roll(6);}
    enter(Office);music(106,113);play(110);g.tutorial=r.day==1?160:0;speak(g.tutorial?160:-1);
}
void scare(int who){
    killer=who;music(-1);speak(-1);play(who<0?99:100);enter(Scare);
}
void totals(){
    auto v=stats();
    int visitors=20+v.atmo*2+roll(max(1,v.atmo))+roll(10);
    if(r.day>1)visitors+=2*v.fun+roll(max(1,v.fun));
    r.visitors=min(visitors,r.space==2?500:r.space?100:50);
    int injuries=roll(100)<min(90,v.risk*5)?1+roll(1+v.risk):0;
    r.profit=100+4*r.visitors+roll(r.visitors)/2+v.bonus*r.visitors/3+roll(max(1,v.bonus))*2;
    r.claim=injuries?100+injuries*100+roll(5)*50:0;
    r.cash+=r.profit;r.phase=2;save();music(4);speak(-1);play(158);enter(Report);
}
void afterCourt(){
    if(r.cash<0){cut(0);return;}
    if(r.day==6){
        if(stats().risk>50)cut(1);
        else if(r.robots==15)cut(2);
        else if(!r.spent&&!r.rating)cut(4);
        else cut(5);
    }else if(r.day<=4&&!(r.robots>>(r.day-1)&1)){
        r.phase=3;save();beginSalvage();
    }else goDay();
}
int side(int p){return p==11?-1:p==12?1:0;}
int noise(){return 10+16*g.on+26*g.fan+18*(g.task>=0)+25*(g.ad>=0);}
void moveEnemy(int j){
    int& p=g.loc[j];int dir=side(p);
    bool heard=roll(100)<noise();
    if(dir){
        if(g.face!=dir&&heard){scare(j);return;}
        p=dir<0?6:7;
    }else{
        auto& edges=routes[p];
        int next=edges[1+roll(edges[0])];
        if(g.mode==2&&roll(4)!=0){
            if(p==g.lure)return;
            for(int i=1;i<=edges[0];i++)if(edges[i]==g.lure)next=g.lure;
        }else if(heard&&roll(3)){
            constexpr int near[]={5,6,1,7,8,10,10,13,13,10,11,0,0,12,13};
            next=near[p];
        }
        p=next;
    }
    if(p>=9){g.warn[p>=12]=side(p)?3.1f:1.4f;play(122+roll(12));}
}
constexpr int startAt[]={0,0,5,8,11};
constexpr int lengths[]={5,5,3,3,3};
int taskGroup(int j){return j<5?1:j<8?2:3;}
void terminal(unsigned t){
    if(t&CameraKey)g.zoom=!g.zoom;
    if(number>=1&&number<=4)g.tab=number-1;
    if(t&Map)g.tab=(g.tab+1)%4;
    if(g.tab==0){
        int n=lengths[g.folder];
        menu=wrap(menu+dy(t)+axis(t,PrevWeapon,Action)*2,n+bool(g.folder));
        if(t&Reset&&g.folder){menu=g.folder-1;g.folder=0;return;}
        if(!(t&ok))return;
        if(g.folder&&menu==n){menu=g.folder-1;g.folder=0;return;}
        if(!g.folder&&menu!=4){g.folder=menu+1;menu=0;return;}
        int choice=startAt[g.folder]+menu;
        if(!g.folder){
            if(g.done==2047)totals();else error("COMPLETE ALL TASKS FIRST");
        }else if(choice>=11){
            int cost=choice==13?900:500;
            if(r.gear>>(choice-11)&1)return error("ALREADY INSTALLED");
            if(balance()<cost)return error("NOT ENOUGH CASH");
            debit(cost);r.gear|=1<<(choice-11);save();play(23);
        }else if(g.task<0&&!(g.done>>choice&1)){
            g.task=choice;int group=taskGroup(choice)-1;
            g.total=g.work=(r.gear>>group&1?quickTime:waitTime)[group]/60.f/(s.fast?4:1);
            play(116);
        }
    }else if(g.tab==2){
        g.room=wrap(g.room+dy(t)*5+axis(t,PrevWeapon,Action),15);
        if(t&ok){g.lure=g.room;g.mode=2;play(120);}
    }else if(t&ok){g.mode=g.mode==g.tab?0:g.tab;g.scan=0;play(118);}
}
void night(unsigned t,unsigned keys,float dt){
    if(t&Job){speak(-1);g.tutorial=0;}
    if(g.tutorial&&!channels[1].size){
        if(++g.tutorial<=162)speak(g.tutorial);else g.tutorial=0;
    }
    if(t&Use){g.fan=!g.fan;play(g.fan?109:112);}
    if(t&Duck){
        if(!g.on&&(keys&Reset)&&active(49)){cut(3);return;}
        g.on=!g.on;g.boot=g.on?2.5f:0;g.mode=0;g.task=-1;g.ad=-1;play(g.on?110:111);
    }
    int dir=dx(keys);
    g.still=dir!=g.face?0:g.still+dt;g.face=dir;
    g.turn+=clamp(dir-g.turn,-dt*3.5f,dt*3.5f);
    g.boot-=dt;g.scan+=dt;
    if(g.on&&g.boot<=0&&r.ads&&g.ad<0&&(g.adWait-=dt)<=0){
        g.ad=roll(5);while(!(r.ads>>g.ad&1))g.ad=(g.ad+1)%5;
        g.adTime=0;g.adWait=18+roll(20)/count(r.ads);play(203);
    }
    if(g.ad>=0){
        g.adTime+=dt;
        if((g.adTime>3&&(t&ok))||g.adTime>=15){g.ad=-1;play(117);}
    }else if(g.on&&g.boot<=0&&!dir){
        terminal(t);if(page!=Office)return;
    }
    if(g.task>=0&&g.ad<0&&(g.work-=dt)<=0){
        int j=g.task;g.done|=1<<j;g.task=-1;play(117);
        if(g.done==2047){menu=4;g.folder=0;}
        else if(g.folder==taskGroup(j)){
            do{j=(j+1)%11;}while(g.done>>j&1);
            if(g.folder!=taskGroup(j)){g.folder=0;menu=taskGroup(j)-1;}
            else menu=j-startAt[g.folder];
        }
    }
    int sound=g.ad>=0?-1:g.task>=0?(g.task<5?259:g.task<8?119:108):g.fan?113:g.on?114:-1;
    music(106,sound);
    if(g.mode==1&&g.scan>=2){if(g.ad<0)play(121);g.scan=0;}
    if(!s.assist&&roll(100)<50)g.temp+=dt*(g.fan?(g.on?-2.f:-2.5f):(g.on?2.f:1.f));
    if(g.mode==3&&g.temp>70)g.temp-=dt*.5f;
    g.temp=max(60.f,g.temp);if(g.temp>120){scare(-1);return;}
    for(auto& w:g.warn)w-=dt;
    for(int j=0;j<4;j++)if(r.robots>>j&1){
        if(side(g.loc[j])==dir&&dir&&g.still>.6f){
            g.loc[j]=dir<0?5:8;g.move[j]=3;play(124);
        }
        if((g.move[j]-=dt)<=0){
            g.move[j]=interval[g.still>45?7:g.still>30?6:r.day-1]*.001f;
            if(roll(3))moveEnemy(j);
            if(page!=Office)return;
        }
    }
}
int mx(int j){
    constexpr int x[]={109,126,143,161,178,109,126,161,178,109,126,136,151,161,178};
    return x[j];
}
int my(int j){return j<5?70:j<9?87:104;}
void displayTasks(){
    constexpr const char* labels[][2]={
        {"ORDER","SUPPLIES"},{"ADVERT-","ISING"},{"MAINTEN-","ANCE"},{"EQUIP-","MENT"},{"LOGOFF",""},
        {"ORDER","CUPS"},{"ORDER","PLATES"},{"ORDER","NAPKINS"},{"ORDER","UTENSILS"},{"ORDER","PIZZA KIT"},
        {"PRINT","FLYERS"},{"PRINT","POSTERS"},{"PRINT","MENUS"},{"UNCLOG","TOILETS"},{"CLEAN","OVENS"},{"REPLACE","BULBS"},
        {"UPLINK","$500"},{"X2 PRINT","$500"},{"HANDYMAN","$900"}};
    int n=lengths[g.folder];
    for(int j=0;j<n;j++){
        int id=g.folder?5+startAt[g.folder]+j:j;
        int x=j<2?106:144,y=65+14*(j<2?j:j-2);
        bool done=id<3?(g.done&(id==0?31:id==1?224:1792))==(id==0?31:id==1?224:1792):
            id<5?false:id<16?bool(g.done>>(id-5)&1):bool(r.gear>>(id-16)&1);
        u16 c=done?0x9d37:j==menu?white:0xd6df;
        fill(x,y,37,13,j==menu?0x1199:0x2930);
        border(x,y,37,13,j==menu?white:0x84b9);
        for(int p=0;p<2;p++){
            auto t=labels[id][p];
            tiny(x+19-2*strlen(t),y+1+6*p+(!*labels[id][1]?3:0),t,c);
        }
        if(!done&&id<3)tiny(x+32,y+1,"!",scarlet);
    }
    if(g.folder){
        border(106,110,37,8,menu==n?white:0x84b9);tiny(116,112,"BACK");
        if(g.folder==4)smallNum(181,112,balance(),white,true);
    }
    if(g.task>=0){
        image(1728+int(age*10)%10,107,96,7,7);
        tiny(116,97,"WAIT...");
        bar(106,105,74,2,int(1000*(1-g.work/g.total)),1000,sky);
    }
}
void displayMap(){
    for(int j=0;j<15;j++){
        auto e=routes[j];
        for(int i=1;i<=e[0];i++){
            int a=mx(j),b=my(j),x=mx(e[i]),y=my(e[i]);
            fill(min(a,x),b,max(a,x)-min(a,x)+1,1,dim);fill(x,min(b,y),1,max(b,y)-min(b,y)+1,dim);
        }
    }
    border(131,76,25,23,0x84b9);tiny(138,85,"YOU",sky);fill(142,102,3,3,white);
    for(int j=0;j<15;j++){
        int x=mx(j),y=my(j);
        fill(x-3,y-3,7,7,g.mode==2&&j==g.lure?0x2ca9:0x1089);
        border(x-3,y-3,7,7,0x94bc);
        if(g.tab==2&&j==g.room)border(x-4,y-4,9,9,white);
        if(g.mode==1&&g.scan<1.6f)for(int a=0;a<4;a++)if((r.robots>>a&1)&&g.loc[a]==j)tiny(x-1,y-2,"!",scarlet);
    }
    tiny(106,112,g.tab==2?(g.mode==2?"PLAYING...":"SELECT ROOM"):g.mode==1?"SCANNING...":"ACTIVATE SCAN?");
}
void zoomPC(){
    // Keep a copy in overlay memory while scaling back into the LCD buffer.
    u16* temp=layer;layerID=-1;
    for(int j=0;j<66;j++)memcpy(temp+j*81,screen[52+j]+103,162);
    shade(0,0,W,H);
    for(int j=0;j<132;j++)for(int x=0;x<162;x++)screen[1+j][39+x]=temp[j/2*81+x/2];
}
void drawOffice(){
    int k=int(g.turn*20);
    backdrop(k<0?turnL[-k-1]:k>0?turnR[k-1]:2748);
    if(!k&&g.on){
        fill(103,51,81,69,0x29f0);
        if(g.boot>0)tiny(116,83,"PLEASE WAIT...");
        else if(g.ad>=0){
            image(adverts[g.ad],103,51,81,69);
            if(g.adTime>3)image(2145,156,108,16,7);
            else{image(2146,147,106,21,7);smallNum(176,107,3-int(g.adTime));}
        }else{
            const char* tabs[]={"TASK","MOT.","AUD.","VENT"};
            for(int j=0;j<4;j++){
                int x=104+20*j;
                fill(x,53,19,10,j==g.tab?0x2b5b:0x2110);
                border(x,53,19,10,j==g.tab?white:0x8498);
                tiny(x+2,55,tabs[j]);if(j&&j==g.mode)fill(x,63,19,1,mint);
            }
            if(!g.tab)displayTasks();
            else if(g.tab<3)displayMap();
            else{
                tiny(106,69,"SILENT VENT");tiny(106,77,"SECONDARY");
                tiny(106,85,"COOLING WITH");tiny(106,93,"MINIMAL NOISE.");
                image(1704,163,70,17,17);mid(1590,12,12,171,78);
                tiny(106,111,g.mode==3?"ACTIVE":"ACTIVATE?");
            }
            if(g.tab&&g.tab!=2&&g.mode!=g.tab){border(168,109,14,9,white);tiny(170,111,"YES");}
        }
        if(g.zoom)zoomPC();
    }
    if(!k&&!g.zoom)image(g.on?1008:785,100,121,4,2);
    if(g.tutorial)image(2945,107,2);
    int size=10+(s.controls==1?-2:s.controls==2?2:s.controls==3?4:0);
    for(int j=0;j<2;j++){
        int x=6+j*(size+2);
        image((j?g.fan:g.on)?1662:1661,x,130-size,size,size);
        image(j?1590:1227,x,130-size,size,size);
        int edge=j?230:2;fill(edge,19,8,96,0x0841);
        for(int q=0;q<5;q++)fill(edge+(j?1+q:5-q),40+q*5,1,54-q*10,white);
        if(g.warn[j]>0){fill(edge,59,8,16,scarlet);text(edge+2,63,"!",white);}
    }
    num(207,121,int(g.temp),g.temp>100?scarlet:white);border(226,120,3,3,white);text(231,121,"F",white);
}
