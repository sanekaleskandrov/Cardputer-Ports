// While the simulation is stopped its scenery cache holds the localized
// button atlas. The depth buffer holds a clean background for instant focus changes.
static_assert(menuAtlas<=sizeof building.bytes);
void navButton(int id,int y,bool focus){
    auto p=(const u16*)building.bytes+460*(id+11*s.lang);
    for(int j=0;j<10;j++)memcpy(&screen[y+j][5],p+46*j,92);
    if(focus){
        border(5,y,46,10,0xff38);
        for(int i=0;i<3;i++)fill(1+i,y+2+i,1,6-i*2,0xff38);
    }
}
void navigation(int active,bool paused=false){
    if(building.key!=-1){
        if(!readAt(menus,0,building.bytes,menuAtlas)){failed=true;return;}
        building.key=-1;
    }
    if(!paused){
        int frameNo=int(menuTime*6)%600;
        if(frameNo!=menuFrame){
            if(!readAt(menus,28160+frameNo*sizeof depth,depth,sizeof depth)){failed=true;return;}
            menuFrame=frameNo;
        }
    }
    memcpy(screen,depth,sizeof depth);
    if(paused){
        shade(0,0,W,H);
        int ids[]={7,8,3,4,9,10};
        for(int j=0;j<6;j++)navButton(ids[j],j==5?111:29+j*12,active==j);
    }else{
        if(validSave)navButton(0,20,active==0);
        int y[]={0,33,44,55,66,76,111};
        for(int i=1;i<=6;i++)navButton(i,y[i],active==i);
        if(page==Title){
            auto gear=(const u16*)(building.bytes+20240);
            for(int j=0;j<10;j++)memcpy(&screen[33+j][52],gear+10*j,20);
            if(active==1)text(63,35,">",cream);
        }
    }
    if(paused)return;
    int t=int(s.clock*60+menuTime/60)%1440;
    fill(1,1,33,10,0x2147);
    if(t<600)text(3,2,"0",orange);
    num(t<600?9:3,2,t/60,orange);text(15,2,":",orange);
    if(t%60<10)text(21,2,"0",orange);
    num(t%60<10?27:21,2,t%60,orange);
}
void caption(int x,int y,int id,u16 color,bool centered=false){
    auto a=art+id;
    a+=1+(s.lang?a[0]:0);
    int w=*a++;
    if(centered)x-=w/2;
    for(int j=0,k=0;j<10;j++)for(int i=0;i<w;i++,k++){
        int alpha=(a[k/4]>>(2*(k&3)))&3;
        if(!alpha)continue;
        auto& dst=screen[y+j][x+i];
        int t=alpha*11;
        dst=flip(alpha==3?color:tint(color,t)+tint(flip(dst),32-t));
    }
}
void window(int label,int active,bool paused=false){
    navigation(active,paused);
    if(page==Credits)fill(54,15,181,105,0x18e4);
    else panel(54,15,181,105);
    caption(59,16,label,0xffff);text(225,18,"X",cream);
}
void tab(int x,int w,int label,bool on){
    fill(x,28,w,11,on?0x328f:0x2125);
    caption(x+w/2,28,label,on?0xffff:dim,true);
}
void choice(int x,int y,int w,int label,bool selected,bool on=false){
    auto p=(const u16*)(art+buttonPic);
    for(int j=0;j<12;j++)for(int i=0;i<w;i++){
        u16 c=flip(p[(j*16/12)*91+i*91/w]);
        screen[y+j][x+i]=flip((c&0xffe0) | ((c&31)*4/5));
    }
    if(selected)border(x,y,w,12,orange);
    caption(x+w/2,y+1,label,on?0x2b62:0x2944,true);
}
void setup(){
    window(capNew,1);
    tab(59,40,capMap,page==Setup);tab(99,39,capGame,page==Rules);
    text(163,30,tr("TAB ВКЛАДКА","TAB SWITCH"),dim);
    if(page==Rules){
        const int labels[]={capPeace,capFood,capDrink};
        for(int i=0;i<3;i++){
            bool on=bool(selectedRules&(1<<i))^(i!=0);
            caption(61,44+16*i,labels[i],0xffff);
            choice(184,43+16*i,43,on?capOn:capOff,cursor==i,on);
        }
        choice(59,103,54,capPlay,cursor==3);
        return;
    }
    const int names[]={capVehicle,capSeed,capRoute};
    fill(119,40,112,62,0x4227);border(119,40,112,62,cream);
    camera(0,0,0,0,54,98,true);
    car(0,0,1.3f+anim*.33f,vehicle,true);
    Row row={};
    if(vehicle)row=vehicleCache.row;else strcpy(row.name,"CAR01");
    char* end=strstr(row.name,"_FULL");if(end)*end=0;
    for(int i=0;i<3;i++){
        int y=42+i*20;
        caption(87,y-2,names[i],cream,true);
        if(cursor==i){text(58,y+9,"<",orange);text(111,y+9,">",orange);}
        if(!i){row.name[7]=0;center(y+9,row.name,mint,87);}
        else num(78,y+9,i==1?seed:goals[goal],mint);
    }
    choice(59,103,54,capPlay,cursor==3);
    text(124,106,"W/S   A/D   ENTER",cream);
}
void saves(){
    bool start=back==Setup;
    window(start?capNew:capLoad,start?1:back==Paused?2:3,back==Paused);
    caption(61,28,start?capSlot:capSaves,cream);
    for(int i=0;i<3;i++){
        int y=46+i*19;
        border(59,y-5,170,17,i==cursor?orange:0xa48d);num(63,y,i+1,mint);
        if(stamp[i]){
            caption(77,y-2,capSeed,cream);num(112,y,slotSeed[i],mint);
            num(155,y,max(0,slotMetres[i]),cream);text(206,y,"M",cream);
        }else text(78,y,tr("ПУСТО","EMPTY"),dim);
    }
    choice(60,103,68,start?capPlay:capLoad,false);
    text(137,106,"W/S ENTER ESC",cream);
}
void settings(){
    window(capSettings,back==Paused?3:4,back==Paused);
    tab(59,47,capGame,cursor!=1);
    tab(106,45,capAudio,cursor==1);
    tab(151,78,capControls,false);
    caption(61,44,capLang,cream);
    choice(161,43,66,s.lang?capEN:capRU,cursor==0,true);
    caption(61,61,capVolume,cream);
    meter(150,64,76,s.volume/6.f,0x3458);
    fill(150+s.volume*12,61,4,9,cursor==1?orange:cream);
    caption(61,77,capShift,cream);
    choice(161,76,66,s.manual?capManual:capAuto,cursor==2,true);
    choice(60,103,52,capBack,cursor==3);
    text(123,106,tr("TAB УПРАВЛЕНИЕ","TAB CONTROLS"),cream);
}
