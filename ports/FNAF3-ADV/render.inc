const char* subsystem(int i){
    const char* ru[]={"АУДИО","ВИДЕО","ВЕНТИЛЯЦИЯ","ПЕРЕЗАПУСК ВСЕГО","ВЫХОД"};
    const char* en[]={"AUDIO DEVICES","CAMERA SYSTEM","VENTILATION","REBOOT ALL","EXIT"};
    return s.en?en[i]:ru[i];
}
void office(){
    int x=int(g.pan),stage=g.pos==16?1:g.pos==17?2:g.pos==18||g.pos==19?3:g.garble>0?4:0;
    bool alarm=g.errors&4&&(!s.flash||int(g.time*3)%2);
    image(1400+stage+5*alarm,-x,0,396,135,true);
    if(g.phantom==Freddy&&g.walk<8){
        int k=min(24,int(g.walk*3.1f));
        int h=k<16?70:70-(k-16)*6;
        image(walker[k],309-x-int(g.walk*23),79-h,48,h);
    }
    if(g.run>0)mid(runner[clamp(int(16-g.run*20),0,15)],43,107,int(127+g.run*209)-x,61);
    image(18+int(g.time*17)%3,233-x,49,42,30);
    if(g.phantom==Foxy)image(184,52-x,9,59,126);
    if(night==5)image(997,298-x,50,12,28);
    if(g.puppet>0)mid(168,153,131,110+triangle(int(g.time*25),20),68);
}
void clockHUD(){
    int h=int(g.time/hourLength());
    fill(187,3,50,21,0);text(191,5,tr("НОЧЬ","NIGHT"),white);num(228,5,night,white);
    num(h?205:199,15,h?h:12,white);text(215,15,"AM",white);
}
void mapHUD(){
    bool duct=g.view==Vents;
    constexpr int xy[][2]={{0,0},{149,103},{204,99},{225,90},{225,76},{182,79},{149,80},{149,65},{175,60},{191,49},{219,57},
        {149,46},{166,73},{186,85},{208,68},{217,100}};
    shade(139,38,100,78);
    image(duct?567:566,144,48,90,67, false,0);
    for(int i=duct?11:1;i<=(duct?15:10);i++){
        int x=xy[i][0]-8,y=xy[i][1]-5;
        bool active=cam()==i;
        u16 c=active?green:dim;
        if(i==g.seal)c=mint;
        if((s.cheats&2)&&g.pos==i)c=scarlet;
        fill(x,y,17,11,active?c:0);border(x,y,17,11,c);
        digits(x+3,y+2,i,active?0:c);
        if(i==g.seal)fill(x,y+11,17,2,mint);
    }
    if(duct&&g.seal){fill(5,90,67,11,0);text(7,92,tr("ЗАКРЫТО","SEALED"),mint);digits(56,92,g.seal,mint);}
    if(g.sealing){
        fill(6,104,121,10,0);fill(7,106,int(118*(3-g.sealTime)/3),6,green);
    }else if(!duct){
        fill(6,104,96,10,0);text(9,105,tr("Е АУДИО","E PLAY AUDIO"),g.errors&1?scarlet:g.charge>0?dim:green);
        fill(6,115,int(96*(1-g.charge/10.5f)),2,g.errors&1?scarlet:green);
    }
}
void cameras(){
    int n=cam(),j=int(g.time*5)%4;
    int id=(g.pos==n||((g.errors&4)&&g.decoy==n)?(g.alt&&n<=10?otherCam:fullCam):emptyCam)[(n-1)*4+j];
    if(g.stare>0){
        if(g.phantom==Mangle)id=38;
        if(g.phantom==Puppet)id=j==0?297:j==2?300:298;
        if(g.phantom==Chica)id=j==0?387:j==2?389:388;
    }
    bool error=g.errors&2;
    if(error)fill(0,0,W,H,0);
    else{
        backdrop(id);
        if(g.phantom==BB&&g.stare>0)image(1116,43,0,175,135);
        if(night==3&&(n==2||n==3||n==4||n==6)&&!(g.cakes&(1<<n)))image(999,76,80,11,16);
    }
    snow(!s.flash?220:g.noise>0?6700:error?2600:640);
    if(s.flash)shade(0,int(g.time*67)%134,240,2);
    border(2,2,236,131,dim);
    fill(5,5,66,13,0);fill(8,9,5,5,int(g.time*2)&1?scarlet:0x6800);
    text(18,8,g.view==Cams?tr("КАМ","CAM"):tr("ШАХТА","VENT"),white);digits(55,8,n);
    if(!g.hideMap)mapHUD();
}
void repairScreen(){
    fill(11,7,218,122,0);border(11,7,218,122,0x4467);border(13,9,214,118,0x2224);
    text(24,16,tr("ПЕРЕЗАПУСК СИСТЕМ","SYSTEM RESTART"),mint);
    text(24,25,tr("МЕНЮ >>>","MENU >>>"),mint);
    for(int i=0;i<5;i++){
        int y=40+14*i;
        if(menu==i)text(23,y,">>>",green);
        text(47,y,subsystem(i),i==menu?white:mint);
        if(i<3&&g.errors&(1<<i))text(176,y,tr("СБОЙ","ERROR"),scarlet);
    }
    if(g.repair){
        int n=clamp(int((1-g.remaining/g.total)*20),0,20);
        for(int i=0;i<20;i++)fill(29+i*9,111,6,6,i<n?green:0x2163);
    }else if(s.hints)center(111,tr("W/S ВЫБОР    Е ЗАПУСК","W/S SELECT    E REBOOT"),dim);
}
void live(){
    if(onCam()&&g.flip<=0)cameras();
    else{
        office();
        if(g.flip>0&&g.view!=Office){
            int f=clamp(int((.24f-g.flip)*45),0,10);
            if(g.view==Repair)image(terminal[f],15,125-(f+1)*10,210,10*(f+1));
            else image(monitor[f],240-(f+1)*21,6,(f+1)*21,123);
        }else if(g.view==Repair)repairScreen();
    }
    if(g.view!=Repair){
        clockHUD();
        int y=onCam()?23:6;
        for(int i=0;i<3;i++)if(g.errors&(1<<i)){
            fill(5,y-2,103,10,0);text(7,y,subsystem(i),scarlet);text(97,y,"!",scarlet);y+=10;
        }
        if(channels[1].size&&g.time<30){fill(5,y,89,10,0);text(7,y+1,tr("T БЕЗ ЗВОНКА","T MUTE CALL"),green);}
        if(s.hints){
            if(g.view==Office)stripe(125,tr("R СИСТЕМЫ    A/D ОБЗОР    TAB КАМ","R SYSTEMS    A/D LOOK    TAB CAM"));
            if(g.view==Cams)stripe(124,tr("1-0 КАМ    F ШАХТЫ    V КАРТА","1-0 CAM    F VENTS    V MAP"));
            if(g.view==Vents)stripe(124,tr("1-5 ШАХТА    E ЗАКРЫТЬ    F НАЗАД","1-5 VENT    E SEAL    F BACK"));
        }
    }
    if(g.blackout>0&&g.view!=Repair){shade(0,0,W,H);if(g.blackout>.35f)fill(0,0,W,H,0);}
    if(g.flash>0&&s.flash)fill(0,0,W,H,white);
    subtitles();
}
constexpr int counts[]={41,41,16,21,13,16,14};
float scareLength(){return variant<2?1.52f:1.04f;}
void drawScare(){
    if(showcase)fill(0,0,W,H,0);else office();
    int k=min(counts[variant]-1,int(age*counts[variant]/scareLength()));
    image(1500+variant*50+k,0,0);
}
void notice(int id){
    backdrop(id==90?0:123);
    if(!s.subs)return;
    Clip list{};
    if(!readAt(lines,8*(512*s.en+id),&list,8)||!list.size)return;
    Caption row{};
    if(!readAt(lines,list.offset+164*min(int(list.size)-1,int(age/2)),&row,164))return;
    for(int i=0;i<4;i++){row.words[i][38]=0;if(*row.words[i])stripe(97+i*9,row.words[i]);}
}
