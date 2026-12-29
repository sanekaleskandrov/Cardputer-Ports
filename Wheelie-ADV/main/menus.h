static void ui(int n,int x,int y,int w=0,int h=0,bool flip=false){
    image(cache.menu,garageUIPics[n],x,y,w,h,flip);
}
static void metal(){
    auto b=cache.menu;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)frame[y][x]=sample(b,b[512+((y+7)*128/156)*128+((x+36)%156)*128/156]);
}
static void button(int x,int y,int w,const char *label,bool focus=false){
    ui(focus?2:1,x,y,w,17);
    if(focus)border(x-w/2-1,y-9,w+2,19,gold);
    text(x,y-6,label,focus?gold:white);
}
static void trackMenu(){
    auto b=cache.menu;int start=(profile.track/8)*8;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)frame[y][x]=sample(b,b[512+y*W+x]);
    for(int i=start;i<start+8&&i<14;i++){
        int x=32+(i%4)*44,y=9+(i%8/4)*44;
        if(cursor==i){border(x-1,y-1,45,45,black);border(x,y,43,43,gold);border(x+1,y+1,41,41,gold);}
        if(profile.bestTime[i]){
            char t[20];clockText(t,profile.bestTime[i]);t[6]=0;
            text(x+21,y+30,t);
        }
    }
    char msg[40];
    if(cursor<14){
        char course[12];
        if(profile.track)snprintf(course,sizeof course,"Track %d",profile.track);
        else snprintf(course,sizeof course,"Test");
        snprintf(msg,sizeof msg,"%s   %dm   Wheelie: %dm",course,rnd(finish()),int(profile.record[profile.track]/100));
        text(120,98,msg);
    }else text(120,98,"Tab: More tracks   Enter: Select");
    const int widths[]={35,47,45,54,45};
    int x=3;
    for(int i=0;i<5;i++){
        int w=widths[i];bool sel=cursor==14+i;
        for(int j=0;j<17;j++)rect(x,116+j,w,1,shade(sel?0xfa22:0x3431,30-abs(j-8)));
        border(x,116,w,17,sel?gold:black);
        text(x+w/2,119,tracksMenu[i],sel?gold:white);x+=w+2;
    }
}
static void garage(){
    metal();
    char b[28];
    snprintf(b,sizeof b,"%d/82",profile.model+1);
    tiny(190,31,b);
    ui(profile.passenger?5:4,52,35);
    if(row==5)border(33,25,39,20,gold);
    ui(3,43,63,0,0,true);ui(3,197,63);
    for(int j=0;j<6;j++)rect(84-j,84+j,72+j*2,1,j<1||j==5?0x18a3:0x8430);
    if(tune().glow)rect(102,87,36,2,colors[tune().glow-1]);
    float z=12.75f;
    vehicle(120-z*length()/2,86-radius(0)*z,(radius(1)-radius(0)+axle(1)-axle(4))/length(),z,0,0,0);
    button(24,103,45,"Engine",row==3);button(218,103,40,"Track",row==4);
    button(18,124,32,"Back",row==6);text(77,118,"Paint:");
    button(114,124,31,"Bike",row==1);tiny(139,120,"or");
    button(168,124,44,"Riders",row==2);button(220,124,36,"Next",row==0);
}
static const char* number(int n){
    static char b[24];snprintf(b,sizeof b,"%d",n);return b;
}
static const char* on(int i){return i?"On":"Off";}
static const char* value(int n){
    auto& t=tune();auto& a=outfit();
    if(page==Bike)switch(tab){
        case 1:
            if(n==1)return wheel?"Front":"Rear";
            if(n==2)return number(t.rim[wheel]+1);
            if(n==3)return t.tire[wheel]?"Off road":"Street";
            return number(wheelSize(wheel)+7);
        case 2:return rig.pedals?"Bicycle":t.pipe?number(t.pipe):"Off";
        case 3:{
            static char v[14];
            if(n<=2){
                int hz=rnd(springHz(n-1)*2);
                snprintf(v,sizeof v,"%d.%d Hz",hz/2,hz%2*5);
            }else snprintf(v,sizeof v,"%d mm",rnd(springLift(n-3)*1000));
            return v;
        }
        case 4:return n==1&&!spec().hasTail?"--":on(!(t.hide&(1<<(3-n))));
        case 5:return number(n==1?t.accel+1:rnd(topSpeed()*(profile.mph?2.237f:3.6f)));
        case 6:return n==1?(t.glow?number(t.glow):"Off"):on(flipView);
    }
    if(page==Rider)return n==1?(rider?"Passenger":"Driver"):n==2?(a.sex?"Female":"Male"):number(a.weight+1);
    if(page==Settings)switch(n){
        case 0:return profile.mph?"mph":"km/h";
        case 1:return profile.song?number(profile.song):"Off";
        case 2:return on(profile.sfx);
        case 3:return number(profile.volume);
        case 4:return on(profile.assist);
        case 5:return "OK";
    }
    if(page==TrackSetup)switch(n){
        case 0:return profile.night?"Night":"Day";
        case 1:return on(!profile.clear);
        case 2:return on(profile.assist);
        case 3:return "OK";
    }
    return "";
}
static void tuning(){
    metal();
    float size=14.f;
    vehicle(52-length()*size*.5f,93-radius(0)*size,(radius(1)-radius(0)+axle(1)-axle(4))/length(),size,0,0,0);
    if(flipView)for(int y=21;y<108;y++)for(int x=0;x<51;x++){
        auto p=frame[y][x];frame[y][x]=frame[y][102-x];frame[y][102-x]=p;
    }
    int start=tab<5?0:2;
    for(int i=0;i<5;i++){
        int x=48+i*37;bool active=start+i==tab;
        ui(active?9:2,x,10,36,13);
        tiny(x,6,(page==Bike?bikeLabels:riderLabels)[start+i],active&&!row?gold:white);
        if(!row&&active)border(x-18,3,36,15,gold);
    }
    int last=1+options()+(rgbPage()?3:0);
    if(choices()){
        int count=selCount();
        int h=count<=12?18:13;
        tiny(97,22,"Part:",white,1);
        for(int n=0;n<count;n++){
            int x=109+(n%6)*19,y=19+h/2+(n/6)*h;
            bool active=n==selected();
            ui(active?8:7,x,y,17,h-2);
            if(h==18)text(x,y-6,number(n+1));
            else tiny(x,y-4,number(n+1));
            if(row==1&&active)border(x-9,y-h/2,19,h,0x1950);
        }
    }else{
        const char* names[][4]={{"Rider","Body","Weight",""},{"Wheel","Rim","Tire","Size"},
            {"Pipes","","",""},{"Rear spring","Fork spring","Rear height","Fork height"},{"Tail","Carrier","Mirror",""},
            {"Acceleration","Top speed","",""},{"Lights","Flip","",""}};
        for(int i=1;i<=options();i++){
            int x=101+((i-1)%2)*64,y=22+((i-1)/2)*29;
            tiny(x+30,y,names[tab][i-1]);ui(7,x+30,y+17,60,14);
            tiny(x+30,y+13,value(i),white);
            if(row==i)border(x-1,y+9,62,16,gold);
        }
    }
    if(rgbPage()){
        int y0=choices()?(selCount()>12?76:61):tab==1?83:59;
        int step=(115-y0)/3;
        for(int i=0;i<3;i++){
            auto color=paint();
            int v=i==0?color>>11:i==1?(color>>6)&31:color&31;
            int y=y0+i*step;
            Pixel c=i==0?0xfa28:i==1?0x4fe9:0x451f;
            tiny(101,y-4,i==0?"Red:":i==1?"Green:":"Blue:",c,-1);
            rect(135,y-2,76,5,0x0020);rect(136,y-1,74,3,0x8410);
            ui(10,139+v*67/31,y,9,step<12?9:12);
            if(row==options()+i+1)border(133,y-5,80,11,gold);
        }
    }
    int focus=row==last?foot:-1;
    char b[14];snprintf(b,sizeof b,"Ex %d",example%10+1);
    button(19,125,33,"Back",focus==0);button(66,125,55,"Original",focus==1);
    button(113,125,33,b,focus==2);button(229,108,16,"i",focus==3);
    button(220,125,34,"Next",focus==4);
}
static void optionPanel(){
    metal();
    int x=48,w=144;
    auto names=page==Settings?settingLabels:trackLabels;
    int total=optionsCount(page),top=limit(row-3,0,total>6?total-6:0);
    text(x+w/2,1,page==Settings?"Options":"Track Options",gold);
    for(int j=0;j<6&&j+top<total;j++){
        int n=j+top,y=15+j*17;
        ui(n==row?2:1,x+w/2,y+7,w,16);
        if(n==row)border(x-1,y-1,w+2,17,gold);
        text(x+3,y+1,names[n],n==row?gold:white,-1);
        text(x+w-4,y+1,value(n),white,1);
    }
    if(total>6){
        rect(x+w+1,15,2,101,black);rect(x+w+1,15+row*94/(total-1),2,8,gold);
    }
    text(120,121,"W/S: Select   A/D: Change   Tab: OK");
}
static void render(){
    if(bad){
        rect(0,0,W,H,0x18a5);
        text(120,36,"Wheelie Challenge",gold);text(120,53,"Check /Firmware/WC169.PAK");
        text(120,74,"Enter: Retry   Back: Exit");return;
    }
    switch(page){
        case Tracks:trackMenu();break;
        case Garage:garage();break;
        case Run:case Failed:case Finished:case Paused:raceView();break;
        case Bike:case Rider:tuning();break;
        case Settings:case TrackSetup:optionPanel();break;
        case Sound:
            metal();text(120,12,"Engine sound",gold);
            ui(6,123,66);gauge(123,66,33,preview);
            text(40,57,engines[engineIndex()]);text(40,72,rig.pedals?"Pedals":"W / S");
            text(199,55,"Space");text(199,68,"Throttle");button(211,124,48,"OK",true);
            text(70,119,"Back: Garage");break;
        case Credits:
            metal();text(120,23,"Wheelie Challenge 1.69",gold);text(120,43,"Tomico");
            text(120,60,"Audio: Fonic / Tazman Audio");
            text(120,79,"Cardputer-Adv   /   BinDeck");button(120,116,43,"Back",true);break;
        case Keys:
            metal();text(120,3,"Controls",gold);
            text(120,17,"W: Gas    Space: Wheelie    S: Brake");
            text(120,30,"A / D: Lean   Enter / J: Jump");
            text(120,43,"1 / 2 / 3: Tricks   F: Mode at start");
            text(120,56,"C: Rev   E: Engine   L: Light   V: Visor");
            text(120,69,"P: Pause   R: Retry   Back: Exit");
            text(120,82,"M: Music   G: Sfx   - / +: Volume");
            text(120,95,"Garage: B Bike   Y Riders   2 Pax");
            text(120,108,"E: Engine    T: Track    Q/N: 10 bikes");
            text(120,121,"Race: Keep front wheel up!",gold);break;
    }
    if(saveError)text(120,0,"Save error!",red);
}
