void shade(int x,int y,int w,int h,int power=1){
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++){
        u16 c=swap(screen[j][i]);
        screen[j][i]=swap(power==1?(c&0xf7de)>>1:(c&0xe79c)>>2);
    }
}
constexpr int menuCount=CS?3:4;
constexpr u16 vgui=0x4aa8,light=0x94d0,dark=0x2123,focus=0xc5aa,ink=0xdedb;
void panel(int x,int y,int w,int h,bool inset=false){
    u16 a=inset?dark:light,b=inset?light:dark;
    rect(x,y,w,h,inset?0x39e6:vgui);
    rect(x,y,w,1,a);rect(x,y,1,h,a);rect(x+w-1,y,1,h,b);rect(x,y+h-1,w,1,b);
}
bool uiRead(int offset,void* out,int size){
    auto f=fopen(BASE "title.bin","rb");if(!f)return false;
    bool ok=readAt(f,offset,out,size);fclose(f);return ok;
}
void background(int index){
    if(!uiRead(index*sizeof screen,screen,sizeof screen)){fail("TITLE DATA");return;}
    for(auto& row:screen)for(auto& c:row)c=swap(c);
}
void picture(int id,int x,int y){
    int w=id<30?96:48,h=id<30?40:56;
    int offset=7*sizeof screen+min(id,30)*7680+max(0,id-30)*5376;
    // The viewmodel buffer is idle while the buy page is open.
    if(view!=-2-id){
        if(!uiRead(offset,&weapon,w*h*2)){fail("VGUI DATA");return;}
        view=-2-id;
    }
    auto data=reinterpret_cast<u16*>(&weapon);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(data[j*w+i])screen[y+j][x+i]=swap(data[j*w+i]);
}
void title(){
    background(menuPage?0:1+menuCount*russian+selection);
    if(!menuPage)return;
    shade(0,0,240,135);
    panel(18,10,204,115);
    text(25,16,menuPage==2?"OPTIONS":CS?(training?"TRAINING":"CREATE SERVER"):"CHAPTERS");
    panel(204,14,12,12);text(207,16,"X");
    panel(25,30,190,67);
    if(menuPage==2){
        text(32,40,"LANGUAGE",selection?ink:focus);text(156,40,russian?"RU":"EN");
        text(32,58,"SOUND",selection?focus:ink);text(156,58,quiet?"OFF":"ON");
        text(32,80,"W/S   A/D",light);
    }else if(CS){
        int skin=selectedSkin(),enemies=enemyCount();
        picture(30+skin,165,35);
        text(31,35,"MAP",!selection?focus:ink);
        panel(79,32,86,13,true);text(83,35,maps[level]);text(156,35,"V",ink);
        text(31,47,"TEAM",selection==1?focus:ink);text(83,47,side?"COUNTER":"TERRORISTS");
        text(31,59,"MODEL",selection==2?focus:ink);text(83,59,skins[skin],skin==8?light:white);
        text(31,71,"BOTS",selection==3?focus:ink);number(89,71,quota,white);
        number(116,71,1+quota-enemies,ink);text(121,71,"VS",ink);number(144,71,enemies,ink);
        text(31,83,"SKILL",selection==4?focus:ink);
        text(83,83,solo()?"OFF":training||!difficulty?"EASY":difficulty==1?"NORMAL":"HARD",training||solo()?light:white);
    }else{
        text(32,38,"MAP",!selection?focus:ink);
        panel(79,35,86,14,true);text(84,39,maps[level]);text(156,39,"V",ink);
        text(32,61,tram()?"BLACK MESA INBOUND":story()?"SECTOR C":ending()?"EPILOGUE":"COMBAT SECTOR",ink);
        if(completed()&levelBit())text(32,77,"SECTOR CLEARED",focus);
    }
    text(28,106,"A/D",ink);panel(90,102,67,16);text(97,106,menuPage==2?"OK":"START",focus);
    panel(161,102,54,16);text(166,106,"CANCEL",ink);
}
void menuInput(unsigned tap){
    int v=bool(tap&Brake)-bool(tap&Gas);
    int d=bool(tap&(Right|LookRight))-bool(tap&(Left|LookLeft));
    if(tap&SaveGame)russian=!russian;
    if(tap&Pause){menuPage=selection=0;title();return;}
    if(!menuPage){
        selection=(selection+menuCount+v)%menuCount;
        if(tap&Start){
            if(selection==menuCount-1)menuPage=2;
            else if(CS){training=selection==1;menuPage=1;}
            else if(selection==2)menuPage=1;
            else {level=selection&&saved.version?saved.level:26;selection=0;start();return;}
            selection=0;
        }else if(d||(tap&TimeKey)){menuPage=1;selection=0;training=false;}
        else {title();return;}
        tap&=~Start;
    }
    int count=menuPage==2?2:CS?(training||solo()?4:5):1;
    selection=(selection+v+count)%count;
    if(menuPage==2){
        if(d){if(selection){quiet=!quiet;sound.n=0;}else russian=!russian;}
        if(tap&Start)menuPage=selection=0;
    }else{
        if(!selection&&d)level=CS?(level+mapCount+d)%mapCount:nextSector(d);
        if((selection==1&&d)||(tap&TimeKey)){if(CS)side^=1;else level=26;}
        if(selection==2&&selectedSkin()!=8)skinChoice[side]=(skinChoice[side]+4+d)%4;
        if(selection==3)quota=(quota+10+d)%10;
        if(selection==4)difficulty=(difficulty+d+3)%3;
        if(tap&Start){selection=menuPage=0;start();return;}
    }
    title();
}
void centerText(int y,const char* s,u16 c=white){
    s=localized(s);
    int x=120-int(strlen(s))*3;
    text(x+1,y+1,s,0);text(x,y,s,c);
}
void compass(int id,const char* label,u16 color){
    float x=nx(id)-p.x,y=ny(id)-p.y;
    float angle=atan2f(x*dy-y*dx,x*dx+y*dy);
    int u=120+int(angle*24);
    rect(u-4,17,9,10,0x1062);text(u-2,18,label,color);
    rect(u-2,27,5,1,color);rect(u-1,28,3,1,color);rect(u,29,1,1,color);
}
// GoldSrc sprite masks, downsampled from the game's SPR sheets.
void mask(int x,int y,const u8* data,int w,u16 tint){
    for(int j=0;j<w;j++)for(int i=0;i<w;i++){
        if(data[j*w+i]>105&&unsigned(x+i+1)<240&&unsigned(y+j+1)<135){
            auto& dst=screen[y+j+1][x+i+1];dst=swap((swap(dst)&0xe79c)>>2);
        }
    }
    for(int j=0;j<w;j++)for(int i=0;i<w;i++){
        int alpha=data[j*w+i];
        if(!alpha)continue;
        if(unsigned(x+i)>=240||unsigned(y+j)>=135)continue;
        auto& dst=screen[y+j][x+i];u16 c=swap(dst);
        int r=((c>>11)*(255-alpha)+(tint>>11)*alpha+128)/255;
        int g=(((c>>5)&63)*(255-alpha)+((tint>>5)&63)*alpha+128)/255;
        int b=((c&31)*(255-alpha)+(tint&31)*alpha+128)/255;
        dst=swap((r<<11)|(g<<5)|b);
    }
}
void glyph(int x,int y,int index,u16 tint=amber){mask(x,y,*hudGlyph[index],10,tint);}
void digits(int right,int value,u16 tint=amber,int y=121,int count=1){
    value=max(0,value);
    do{right-=9;glyph(right,y,value%10,tint);value/=10;count--;}while(value||count>0);
}
void buyMenu(){
    shade(9,7,222,121,2);rect(14,24,210,1,0xabe0);
    text(18,13,"BUY EQUIPMENT",amber);number(220,13,money,amber);
    int item=shop;
    for(int i=0;i<3;i++)item=shopStep(item,-1);
    for(int row=0;row<7;row++){
        int y=31+row*13;
        if(row==3)rect(17,y-2,99,11,amber);
        text(21,y,item==slots+1?"DEFUSE KIT":item==slots?"KEVLAR":guns[item].label,row==3?0:amber);
        item=shopStep(item,1);
    }
    int cost=shop==slots+1?kitPrice:shop==slots?650:guns[shop].price;
    rect(118,29,1,91,0xabe0);picture(shop,125,34);
    text(126,81,"PRICE",amber);number(216,81,cost,cost>money?red:amber);
    if(shop<slots){text(126,95,"CLIP",amber);number(216,95,guns[shop].clip);}
    if(training)text(126,110,"ENTER / BUY",ink);
}
void radarMark(int id,const char* s,u16 color){
    text(clamp(120+int(nx(id)-p.x)/26,27,208),clamp(65-int(ny(id)-p.y)/26,18,104),s,color);
}
void radarPath(int k){
    for(unsigned s=0;s<nodes&&nav[k].path<5;s++){
        k=neighbor(k,nav[k].path);if(k<0)break;
        int x=120+int(nx(k)-p.x)/26,y=65-int(ny(k)-p.y)/26;
        if(x>26&&x<213&&y>17&&y<111)rect(x,y,1,1,green);
    }
}
constexpr const char* names[]={"WOLF","MAX","IVAN","GABE","TOM","NICK","ALEX","JOE","BEN","PLAYER"};
u16 teamColor(int team){return team?0x75bf:0xfaeb;}
void scoreboard(){
    shade(14,3,212,129,2);
    text(22,7,maps[level],ink);text(146,7,"K");text(173,7,"D");text(194,7,"PING");
    for(int t=0;t<2;t++){
        int y=18+t*56;
        u16 c=teamColor(t);
        text(22,y,t?"COUNTER-TERRORISTS":"TERRORISTS",c);number(216,y,score[t],c);
        rect(21,y+8,198,1,c);
        int count=t==side?botCount-opponents+1:opponents;
        for(int k=0;k<count;k++){
            int j=t!=side?k:k==count-1?playerId:opponents+k;
            int row=y+10+9*k;
            if(j==playerId)rect(21,row-1,198,9,0x39e7);
            text(23,row,names[j],c);
            text(65,row,skins[j==playerId?playerSkin:bots[j].kind],ink);
            if((j==playerId?p.hp:bots[j].hp)<=0)text(115,row,"DEAD",ink);
            else if(t==side&&carrier==j)text(119,row,"C4",c);
            number(151,row,kills[j],c);number(179,row,deaths[j],c);
            text(196,row,j==playerId?"0":"BOT",c);
        }
    }
}
void minimap(){
    for(int j=0;j<40;j++)for(int i=0;i<40;i++){
        int a=radar[j][i];if(a>180)continue;
        auto& dst=screen[j+2][i+2];
        dst=swap(((swap(dst)&0xe79c)>>2)+(a>58?0x0182:0x00e1));
    }
    auto dotAt=[](float x,float y,u16 color){
        float u=x*dy-y*dx,v=x*dx+y*dy,scale=17/max(600.f,distance(u,v));
        rect(21+int(u*scale),21-int(v*scale),2,2,color);
    };
    for(int i=opponents;i<botCount;i++)if(bots[i].hp>0)
        dotAt(bots[i].x-p.x,bots[i].y-p.y,carrier==i?red:white);
    int target=bomb>=0?bomb:!side?dropped:-1;
    if(target>=0)dotAt(nx(target)-p.x,ny(target)-p.y,red);
    rect(21,21,2,2,green);
}
void csOverlay(){
    minimap();
    if(feedTime>0&&feedFrom>=0){
        shade(133,3,104,12);
        text(136,5,names[feedFrom],teamColor(teamOf(feedFrom)));
        glyph(179,4,feedFrom==feedTo?23:teamOf(feedFrom)?22:21);
        text(195,5,names[feedTo],teamColor(teamOf(feedTo)));
    }
    if(!p.hp){if(watch>=0)centerText(102,names[watch],teamColor(side));return;}
    if((training||(clockSec<25&&range(ent[side].id)<410))&&!(vip()&&side))glyph(5,92,17,green);
    if(carrier==playerId)glyph(5,105,14,nearby()>=0?green:amber);
    if(kit)glyph(5,105,15,green);
    if(bomb>=0)glyph(5,79,20,red);
    if(rescue()&&side&&range(rescuePoint(p.id))<145)glyph(5,105,18,green);
    if(vip()&&side&&range(site)<88)glyph(5,105,19,green);
    digits(234,money,amber,104);
    glyph(234-10-9*(money>=10000?5:money>=1000?4:money>=100?3:money>=10?2:1),104,13);
    if(!training)return;
    static const char* const tips[]={"WASD / MOVE","IJKL / LOOK","B / BUY A WEAPON","SPACE / FIRE","R / RELOAD"};
    if(lesson<5){shade(39,44,162,14,2);centerText(47,tips[lesson],amber);return;}
    if(demolition()){
        if(bomb>=0)compass(bomb,"!",red);
        else {compass(ent[2].id,"A",amber);compass(ent[3].id,"B",amber);}
    }else if(vip()){if(side||!solo())compass(side?site:bots[0].id,side?"X":"V",green);}
    else{
        int who=firstWaiting();
        if(who>=0)compass(civilians[who].id,"H",amber);
        compass(rescuePoint(p.id),"R",green);
    }
}
void hud(unsigned keys){
    if(mode==Paused){
        if(CS)text(153,116,skins[playerSkin],teamColor(side));
        else shade(0,0,240,135,2);
        text(13,54,"RESUME GAME",selection?light:white);
        text(13,69,CS?"DISCONNECT":"MAIN MENU",selection?white:light);
        if(guided())text(13,CS?96:112,"ENTER RESUME / ESC MENU",ink);
        return;
    }
    if(ending()&&mode!=Paused){
        shade(0,0,240,18,2);shade(0,113,240,22,2);
        centerText(5,stage==1?"OFFER ACCEPTED":stage==2?"OFFER DECLINED":"THE OFFER",amber);
        centerText(120,stage?"ENTER / MENU":"E / ACCEPT    SPACE / DECLINE");return;
    }
    if(mode==Playing&&tram()){
        if(rideTime<5){
            shade(0,0,240,20,2);centerText(6,"BLACK MESA TRANSIT SYSTEM",amber);
        }
        shade(0,117,240,18,2);
        text(6,122,"INBOUND",amber);number(64,122,level-25);text(66,122,"/6");
        text(108,122,"SPACE / SKIP INTRO");
        rect(0,133,int(240*rideTime/rideSeconds[level-26]),2,amber);return;
    }
    if(CS&&(keys&Map)&&(!training||!(keys&Action))){scoreboard();return;}
    if(mode==Playing&&shop>=0){buyMenu();return;}
    if(hurt>0){
        rect(0,0,240,2,red);rect(0,133,240,2,red);rect(0,0,2,135,red);rect(238,0,2,135,red);
    }
    if(CS){
        csOverlay();
    }else if(story()){
        centerText(5,cutscene>0&&level==24?"RESONANCE CASCADE":objective(),amber);
        if(!cutscene)compass(guide(),"!",green);
        if(mode==Playing&&!(keys&Map)){
            if(cutscene>0)centerText(111,level==24?"SYSTEM FAILURE":level==25?"UNFORESEEN CONSEQUENCES":"SECTOR TRANSFER",amber);
            else if(range(taskNode())<=96)centerText(111,"E / USE",green);
            else if(hintTime>0)centerText(111,hint);
            else if(clockSec<4)centerText(111,"TAB / MAP   E / INTERACT",amber);
            return;
        }
    }else if(tram()){
        centerText(4,"BLACK MESA INBOUND",amber);
    }else{
        glyph(225,4,13);
        if(keys&Map){text(5,4,maps[level],amber);text(82,4,"HOSTILES");number(146,4,alive,amber);}
        for(int i=0;i<botCount;i++)if(bots[i].kind>=10&&bots[i].hp>0){
            auto& boss=bots[i];
            shade(48,17,144,14,2);
            centerText(19,boss.kind==12?"NIHILANTH":boss.kind==11?"GONARCH":"GARGANTUA",amber);
            rect(50,28,140*boss.hp/npcHP[boss.kind],2,red);
        }
    }
    if((keys&Map)&&mode==Playing){
        shade(25,17,190,96,2);
        for(unsigned i=0;i<nodes;i++){
            int x=120+int(nx(i)-p.x)/26,y=65-int(ny(i)-p.y)/26;
            if(x>26&&x<213&&y>17&&y<111)rect(x,y,2,2,0x5269);
        }
        if(combat()){
            // The enemies' flow field already points back to the player.
            int target=-1;float best=1.e10f;
            for(int i=0;i<botCount;i++)if(bots[i].hp>0){
                auto& a=bots[i];float cost=sq(a.x-p.x)+sq(a.y-p.y)+sq(a.z-p.z);
                if(cost<best){best=cost;target=a.id;}
            }
            if(target>=0)radarPath(target);
        }
        for(int i=0;i<botCount;i++)if(bots[i].hp>0){
            int x=120+int(bots[i].x-p.x)/26,y=65-int(bots[i].y-p.y)/26;
            if(x>26&&x<213&&y>17&&y<111)rect(x,y,3,3,ally(i)?green:red);
        }
        if(demolition())for(int i=2;i<=3;i++)radarMark(ent[i].id,i==2?"A":"B",amber);
        if(rescue()){
            for(int i=0;i<civilianCount;i++)if(civilians[i].hp)radarMark(civilians[i].id,"H",amber);
            radarMark(rescuePoint(p.id),"R",green);
        }
        if(vip())radarMark(site,"X",green);
        for(unsigned i=1;i<entities;i++){
            auto& e=ent[i];
            if(e.type==30)radarMark(e.id,"L",0x8fff);
            if((e.type==33||e.type==34)&&e.angle)radarMark(e.id,"+",e.type==33?green:amber);
        }
        if(combat())for(int i=0;i<civilianCount;i++)radarMark(civilians[i].id,civilians[i].kind==13?"S":"B",green);
        if(story()){
            radarPath(p.id);
            radarMark(taskNode(),"!",amber);
        }
        rect(119,64,3,3,green);rect(119+int(dx*5),64-int(dy*5),2,2,green);
    }else if(p.hp){
        int gap=3+int(p.kick*45);u16 aim=marker?red:CS?green:amber;
        if(!CS&&!scoped)mask(114,61,*reticle[p.gun],13,aim);
        if(CS&&!scoped){
            rect(120-gap-4,67,4,1,aim);rect(121+gap,67,4,1,aim);
            rect(120,67-gap-4,1,4,aim);rect(120,68+gap,1,4,aim);
        }
        if(plant>0){rect(74,83,92,5,0);rect(75,84,min(90,int(90*plant/interactionTime())),3,amber);}
        if(guided()&&(!CS||lesson>=5)){
        if(p.reload>0)centerText(93,"RELOADING",amber);
        else if(CS&&((side&&bomb>=0&&range(bomb)<90)||(!side&&bomb<0&&nearby()>=0)))centerText(94,side?"HOLD E / DEFUSE":"HOLD E / PLANT",green);
        else if(hintTime>0)centerText(95,hint);
        else if(combat()&&station()>=0)centerText(95,"HOLD E / CHARGE",green);
        else if(climbTo<0&&ladder()>=0)centerText(95,"X / LADDER",0x8fff);
        else if(rescue()&&side&&firstWaiting()>=0&&range(civilians[firstWaiting()].id)<112)centerText(95,"E / FOLLOW ME",green);
        else if(solo()&&((side&&demolition())||(!side&&!demolition())))centerText(95,"FREE PRACTICE",amber);
        else if(CS&&lesson==5)centerText(95,rescue()?(side?"E / ESCORT HOSTAGES":"GUARD THE HOSTAGES"):
            vip()?(side?"REACH THE HELIPAD":"INTERCEPT THE VIP"):bomb>=0?(side?"HOLD E / DEFUSE":"DEFEND C4"):side?"CT / DEFEND A + B":"T / PLANT WITH E",amber);
        else if(combat())for(int i=0;i<civilianCount;i++){
            if(range(civilians[i].id)<100&&fabsf(p.z-civilians[i].z)<68){centerText(95,"E / INTERACT",green);break;}
        }
        }
    }
    if(CS){
        int t=max(0,int(ceilf(timeLeft)));
        u16 c=t<11||bomb>=0?red:amber;
        glyph(100,121,16,c);digits(121,t/60,c);text(122,122,":",c);digits(146,t%60,c,121,2);
    }else if(p.gun==2){digits(222,launcher,amber,106);glyph(225,106,15);}
    if(p.hp){
        glyph(4,121,10,p.hp<25?red:amber);digits(43,p.hp,p.hp<25?red:amber);
        rect(47,120,1,12,amber);glyph(52,121,p.armor?11:12);digits(91,p.armor);
        if(!meleeWeapon()){
            digits(188,p.clip[p.gun],p.clip[p.gun]?amber:red);
            rect(191,120,1,12,amber);digits(222,p.ammo[p.gun]);
            mask(225,121,*ammoIcon[p.gun],10,amber);
        }
    }
    if(mode==Playing)return;
    if(CS){
        centerText(49,(mode==Won)!=bool(side)?"TERRORISTS WIN":"COUNTER-TERRORISTS WIN",amber);
        number(115,64,score[0],teamColor(0));text(117,64,":");number(137,64,score[1],teamColor(1));
        if(training)centerText(91,"ENTER NEXT ROUND / ESC",amber);
        return;
    }
    shade(28,27,184,81,2);rect(28,27,184,2,amber);
    centerText(42,CS?((mode==Won)!=bool(side)?"TERRORISTS WIN":"COUNTER-TERRORISTS WIN"):mode==Won?"SECTOR CLEAR":"VITAL SIGNS LOST",mode==Won?green:red);
    centerText(60,"KILLS");number(131,70,frags,amber);
    centerText(91,CS?"ENTER NEXT ROUND / ESC":mode==Won?"ENTER NEXT SECTOR / ESC":"ENTER RETRY / ESC",amber);
}
