#include "font.inc"
constexpr int white=0xffff,gray=0xbdf7;
void box(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(y+h,135);j++)for(int i=max(x,0);i<min(x+w,240);i++)screen[j][i]=c;
}
void border(int x,int y,int w,int h,u16 c=white){
    box(x,y,w,1,c);box(x,y+h-1,w,1,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);
}
void text(int x,int y,const char* s,u16 c=white){
    for(;*s;s++,x+=6){
        const char* p=strchr(alphabet,*s);if(!p)continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
            if((letters[p-alphabet][i]>>j)&1)box(x+i,y+j,1,1,c);
    }
}
void center(int y,const char* s,u16 c=white){text(120-int(strlen(s))*3,y,s,c);}
void digit(int x,int y,int n){
    char s[4];int i=3;s[i]=0;do{s[--i]='0'+n%10;n/=10;}while(n&&i);
    text(x-6*(3-i),y,s+i);
}
void dim(int amount=1){
    for(auto& row:screen)for(auto& c:row)for(int j=0;j<amount;j++)c=(c&0xf7de)>>1;
}
// One permanent 300x135 panorama, a ring for overlays and small UI textures.
alignas(4) u16 panorama[40500],cache[43008];
struct Slot {int id=-1,offset,len;};
Slot slots[88];int cursor,slot,background=-1;
bool readImage(int id,u16* dest){
    auto a=art[id];int count=a.w*a.h;
    if(!count||fseek(graphics,a.block*512,SEEK_SET)||fread(dest,2,count,graphics)!=unsigned(count)){
        error="VIEWS.BIN";return false;
    }
    return true;
}
const u16* pixels(int id){
    for(auto& s:slots)if(s.id==id)return cache+s.offset;
    int len=art[id].w*art[id].h;
    if(len>int(size(cache))){error="IMAGE SIZE";return cache;}
    if(cursor+len>int(size(cache)))cursor=0;
    for(auto& s:slots)if(s.offset<cursor+len&&s.offset+s.len>cursor)s.id=-1;
    slots[slot]={id,cursor,len};slot=(slot+1)%size(slots);
    u16* dst=cache+cursor;cursor+=len;
    readImage(id,dst);return dst;
}
void view(int id,int pan=0){
    auto a=art[id];
    if(background!=id){readImage(id,panorama);background=id;}
    pan=clamp(pan,0,max(0,int(a.w)-240));
    for(int y=0;y<min(135,int(a.h));y++)memcpy(screen[y],panorama+a.w*y+pan,min(240,int(a.w))*2);
}
void sprite(int id,int x,int y,int w=0,int h=0){
    auto a=art[id];if(!w)w=a.w;if(!h)h=a.h;
    if(x>=240||y>=135||x+w<=0||y+h<=0)return;
    auto src=pixels(id);
    for(int j=max(-y,0);j<min(h,135-y);j++){
        auto row=src+(j*a.h/h)*a.w;
        for(int i=max(-x,0);i<min(w,240-x);i++){
            u16 p=row[w==a.w?i:i*a.w/w];
            if(p!=1)screen[y+j][x+i]=p;
        }
    }
}
void stamp(int id,int x=0,int y=0){sprite(id,x-art[id].x,y-art[id].y);}
void middle(int id,int x,int y){sprite(id,x-art[id].w/2,y-art[id].h/2);}
void pointer(int x,int y){middle(453,x,y);}
u8 grain[8][68][120];
void noise(int strength){
    static int loaded;
    int frame=age/50%8;
    if(!(loaded&(1<<frame))){
        auto p=pixels(snow[frame]);
        for(auto& row:grain[frame])for(auto& c:row)c=((*p++)>>5)&63;
        loaded|=1<<frame;
    }
    auto& src=grain[frame];
    for(int y=0;y<135;y++)for(int x=0;x<240;x++){
        int n=src[y/2][x/2]*strength/16;
        auto& p=screen[y][x];
        if(strength>=16)p=(min(n,63)*32)+(min(n,63)/2)*2049;
        else{
            int r=min(31,(p>>11)+n/2),g=min(63,((p>>5)&63)+n),b0=min(31,(p&31)+n/2);
            p=(r<<11)|(g<<5)|b0;
        }
    }
}
void warp(){
    if(!user.perspective)return;
    // Sample one column at a time to avoid a second full display buffer.
    u16 col[135];
    for(int x=0;x<240;x++){
        int factor=1024-abs(120-x)*2;
        for(int y=0;y<135;y++)col[y]=screen[67+((y-67)*factor+512)/1024][x];
        for(int y=0;y<135;y++)screen[y][x]=col[y];
    }
}
void caption(int kind,int ms,int top){
    static u16 index[256];static u8 alpha[2688];static int last=-1,block=-1;
    int track=tracks[user.language][kind];
    if(track!=last){
        if(fseek(subtitles,track*512,SEEK_SET)||fread(index,1,512,subtitles)!=512){error="CAPTIONS.BIN";return;}
        last=track;
    }
    int t=ms/10;
    for(int i=0;i<252&&index[i+2];i+=3){
        if(t<index[i]||t>=index[i+1])continue;
        if(block!=index[i+2]){
            if(fseek(subtitles,index[i+2]*512,SEEK_SET)||fread(alpha,1,sizeof alpha,subtitles)!=sizeof alpha){error="CAPTIONS.BIN";return;}
            block=index[i+2];
        }
        box(6,top-1,228,26,0);
        for(int j=0;j<224*24;j++){
            int a=(alpha[j/2]>>((j&1)*4))&15;
            screen[top+j/224][8+j%224]=(a*31/15)*2049+(a*63/15)*32;
        }
        return;
    }
}
void titleBackground(){
    int q=(age/90*347+age/80*163)%997;
    stamp(q<962?59:q<978?60:q<990?233:387);
    noise(3);
    int scan=age/12%220;
    if(scan<135)box(0,scan,240,1,0x528a);
}
void title(){
    titleBackground();stamp(172,32,1);
    for(int i=0;i<user.stars;i++)middle(432,38+i*14,56);
    if(page==Confirm||page==Quit){
        text(32,74,page==Confirm?"START A NEW GAME?":"QUIT TO BINDECK?");
        stamp(337,37,91);stamp(156,37,106);pointer(23,91+15*sel);return;
    }
    constexpr int btn[]={341,444,446,445,385,401};
    for(int i=0;i<6;i++)if(available(i)){
        int x=menuPos[i][0],y=menuPos[i][1];
        stamp(btn[i],x,y);
        if(i==menu)pointer(x-art[btn[i]].x-9,y);
    }
    if(menu==1){sprite(475,76,88);digit(101,87,user.night);}
    text(5,128,"V 2.0.6",gray);text(96,128,"2014-2024 SCOTT CAWTHON",gray);
}
void settings(){
    titleBackground();dim(2);
    const char* names[]={"DISPLAY MODE","PERSPECTIVE","VIBRATIONS","SUBTITLE LANGUAGE","SUBTITLES","FORCED SUBTITLES"};
    constexpr int languages[]={340,450,484,492,488,474,485,486,472,491,490};
    int ids[]={user.full?468:465,user.perspective?469:466,user.shake?469:466,languages[user.language],user.subs?469:466,user.forced?469:466};
    for(int i=0;i<6;i++){
        int x=i<3?64:174,y=16+i%3*31;
        text(x-int(strlen(names[i]))*3,y,names[i],i==sel?white:gray);
        middle(ids[i],x,y+16);
        if(i==sel)pointer(x-art[ids[i]].w/2-9,y+16);
    }
    if(sel==3)text(6,119,"Q/E: LANGUAGE",gray);
    middle(409,219,121);if(sel==6)pointer(199,121);
}
void unlocks(){
    titleBackground();dim(2);
    const char* label[]={"SURVIVAL KIT","FREDDY PLUSHIE","BONNIE PLUSHIE","CHICA PLUSHIE","FOXY PLUSHIE"};
    int icon[]={489,431,459,460,463},toy[]={477,495,524,496};
    bool enabled[]={user.unlimited,user.fast,user.radar};
    for(int i=0;i<5;i++){
        int x=30+i*45;middle(icon[i],x,19);
        if(sel==i)border(x-20,9,40,21);
        if(i?user.toys[i-1]:enabled[0]&&enabled[1]&&enabled[2])middle(408,x+13,14);
    }
    if(sel<5){
        text(61,40,label[sel]);
        if(sel)middle(toy[sel-1],30,51);else middle(489,30,51);
        text(61,55,sel?"SHOW IN THE OFFICE":"POWER / NIGHTS / RADAR",gray);
        text(61,68,"ENTER: TOGGLE",gray);
    }
    text(161,78,user.halloween?"T: HALLOWEEN":"T: CLASSIC",gray);
    const char* names[]={"UNLIMITED","POWER","FAST","NIGHTS","RADAR","MAP"};
    for(int i=0;i<3;i++){
        int x=32+55*i;
        for(int k=0;k<2;k++){auto s=names[2*i+k];text(x-int(strlen(s))*3,91+9*k,s,gray);}
        middle(enabled[i]?469:466,x,121);if(sel==5+i)pointer(x-16,121);
    }
    middle(409,219,121);if(sel==8)pointer(199,121);
}
void custom(){
    middle(594,120,9);
    int names[]={531,535,533,534},portraits[]={527,528,529,536};
    for(int i=0;i<4;i++){
        int x=37+55*i;
        middle(names[i],x,25);middle(portraits[i],x,54);
        if(sel==i)border(x-21,33,43,43);
        middle(473,x,80);middle(342,x-18,93);middle(593,x+18,93);
        int n=user.ai[i];if(n>=10)middle(556+n/10,x-4,93);
        middle(556+n%10,x+(n>=10?4:0),93);
    }
    middle(470,120,108);middle(480,120,123);middle(409,219,123);
    if(sel>=4)pointer(sel==4?98:199,123);
}
int feedImage(){
    int f=b.room[0],l=b.room[1],r=b.room[2],q=b.roll;
    bool twitch=b.night>=4&&b.elapsed/50%13==0;
    switch(b.camera){
    case Stage:return l==Stage?(r==Stage?307:508):r==Stage?499:f!=Stage?517:q<10?509:515;
    case Dining:return r==Dining?(q%2?507:516):l==Dining?(q%2?500:501):f==Dining?518:305;
    case Cove:return b.fox==0?498:b.fox==1?511:b.fox==2?512:q<10?539:513;
    case West:return b.fox==4?rush[clamp((1690-b.foxDelay)/52,0,32)]:b.elapsed%1400<210?37:l==West?41:19;
    case WestCorner:return l==WestCorner?(twitch?(b.elapsed/50%2?478:479):38):b.gold==-2?540:q<2?541:399;
    case Closet:return l==Closet?502:441;
    case East:return r==East?(q%2?506:510):f==East?520:q==98?523:q==99?526:497;
    case EastCorner:return r==EastCorner?(twitch?(b.elapsed/50%2?476:451):129):f==EastCorner?521:q>=96?(q==96?530:q==97?532:q==98?537:538):435;
    case Backstage:return l==Backstage?(q<10?522:503):q<5?514:434;
    case Restrooms:return r==Restrooms?(q%2?504:505):f==Restrooms?519:406;
    default:return -1;
    }
}
void mapUI(){
    constexpr const char* labels[]={"1A","1B","1C","2A","2B","3","4A","4B","5","6","7"};
    sprite(90,157,63,74,63);
    for(int i=0;i<11;i++){
        int x=camX[i],y=camY[i];
        if(i==4||i==7)y+=3;
        bool active=i==b.camera;
        middle(active?camOn[i]:camOff[i],x,y);
        border(x-7,y-5,15,10,active?white:gray);
        box(x-6,y-4,13,8,active?(age%900<550?0xaf00:0x9d40):0x2104);
        text(x-(labels[i][1]?5:2),y-4,labels[i],active?0:white);
        if(user.radar){
            int ids[]={339,57,343,300};
            for(int j=0;j<4;j++)if((j<3?b.room[j]:b.fox<3?Cove:West)==i)
                sprite(ids[j],x-9+j*5,y-8);
        }
    }
    box(192,121,3,3,white);
    int id=roomLabels[b.camera];
    box(149,49,art[id].w+4,11,0);sprite(id,151,51);
}
void cameras(){
    int id=feedImage(),p=b.elapsed/60%160;
    if(id>=0)view(id,clamp(min(p,160-p)-10,0,60));
    if(id>=0)warp();
    noise(b.glitchTime>200?16:4);
    if(b.glitchTime>0&&b.glitchTime<=200){
        int j=glitch[min(9,(200-b.glitchTime)/20)];
        sprite(j,0,-art[j].y,240,art[j].h);
    }
    if(id<0)middle(42,77,68);
    border(4,4,232,127);if(age%1500<850)middle(8,17,16);
    mapUI();
    if(user.forced&&(!b.phone||!user.subs)){
        int key=id==526?8:id==539?9:id==498||id==511?10:id==435?11:id==530?12:id==532?13:id==537?14:id==538?15:-1;
        if(key>=0)caption(key,b.viewAge,23);
    }
}
void office(){
    int pan=b.pan;
    if(user.shake&&b.shake)pan=clamp(pan+(age/20%3)-1,0,60);
    if(b.black==3)return;
    if(b.black)view(b.black==2&&age%220<160?396:395,pan);
    else{
        view(591,pan);
        if(b.light&&b.elapsed%750>65){
            bool near=b.room[b.light]==LeftDoor+b.light-1;
            stamp((near?29:27)+b.light-1,-pan);
        }
        stamp(fan[age/55%3],-pan);
        if(user.halloween){
            constexpr int pumpkin[]={47,122,124,125,130,131,133};
            stamp(109,-pan);stamp(106,300-pan);stamp(pumpkin[age/115%7],138-pan,91);
        }
        int toys[]={477,495,524,496};
        for(int i=0;i<4;i++)if(user.toys[i])stamp(toys[i],114+i*18-pan,96);
        if(b.gold>0)stamp(573,128-pan,86);
    }
    stamp(westDoor[b.gate[0]],13-pan,0);stamp(eastDoor[b.gate[1]],238-pan,0);
    if(!b.black){
        int l[]={45,46,53,55},r[]={56,68,70,132};
        stamp(l[b.closed[0]+2*(b.light==1)],10-pan,73);
        stamp(r[b.closed[1]+2*(b.light==2)],290-pan,75);
    }
    warp();
    if(b.flip>0)stamp(monitor[b.flip-1]);
}
void hud(){
    if(b.black)return;
    digit(216,6,b.hour?b.hour:12);sprite(251,218,7,12,6);
    sprite(205,205,16);digit(231,15,b.night);
    sprite(201,6,115);digit(61,114,max(0,b.power/10));text(61,114,"%");
    sprite(200,6,125);int bars[]={212,213,214,456,455};sprite(bars[usage()-1],29,124);
    middle(65,107,125);
    if(b.phone&&b.elapsed<40000)middle(481,b.raised?49:26,11);
    if(user.subs&&b.phone&&b.night<=4)caption(b.night-1,int(voices[Phone].position/16),b.flip?23:87);
    if(b.hallucination||b.gold>0&&age%1200<80){
        int id[]={525,5,7,5};middle(id[age/60%4],120,67);
    }
}
void scare(){
    constexpr int bonnie[]={31,32,33,34,69,162,174,175,176,177,181};
    constexpr int chica[]={222,223,224,226,228,229,230,231,543,544,545,546,547,549,550,551};
    constexpr int foxy[]={301,403,404,405,407,414,415,416,418,422,423,424,425,426,427,428};
    constexpr int freddy[]={344,345,346,347,349,353,354,355,359,360,361,362,363,364,365,366,367,368,369,370,371,372,373,374,375,376,377,378,379,380,381};
    switch(attacker){
    case 0:view(freddy[min(30,age/36)],30);break;
    case 1:view(bonnie[age/50%11],30);break;
    case 2:view(chica[age/46%16],30);break;
    case 3:view(298);stamp(foxy[min(15,age/58)]);break;
    case 4:stamp(outage[min(20,age/80)]);break;
    case 5:view(548);break;
    }
}
void draw(){
    memset(screen,0,sizeof screen);
    switch(page){
    case Warning:middle(24,120,61);break;
    case Title:case Confirm:case Quit:title();break;
    case Options:settings();break;
    case Unlocks:unlocks();break;
    case Custom:custom();break;
    case Ad:view(574);if(user.forced)caption(4,age,108);break;
    case Intro:
        middle(306,120,54);middle(nightLabel[b.night-1],120,67);
        if(age<150)box(0,50+age/6,240,2,white);
        else if(age>2800)dim(1+(age-2800)/150);
        break;
    case Office:
        if(b.flip==11)cameras();else office();
        hud();
        break;
    case Scare:scare();break;
    case Static:noise(16);break;
    case GameOver:view(358);sprite(471,196,123);break;
    case Dawn:{
        int dy=clamp((age-1000)/15,0,21);
        sprite(350,103,56-dy);sprite(351,103,77-dy);
        box(100,30,18,26,0);box(100,70,18,32,0);sprite(352,120,56);
        break;}
    case End:view(b.night==5?58:b.night==6?39:126);if(user.forced)caption(b.night,age,108);break;
    case Creepy:middle(211,120,67);if(age>=9500){stamp(192,96,36);stamp(192,151,37);}break;
    case Waiting:middle(482,230,125);break;
    case Paused:{
        office();dim(2);center(21,"PAUSED");
        const char* choices[]={"RESUME","CONTROLS",user.mute?"SOUND: OFF":"SOUND: ON","MAIN MENU"};
        for(int i=0;i<4;i++)text(90,47+i*16,choices[i],sel==i?white:gray);
        pointer(77,50+sel*16);break;}
    case Guide:{
        center(6,"CONTROLS");
        const char* help[]={"A / D     LOOK LEFT / RIGHT","W / S     LOOK AHEAD","Q / E     LEFT / RIGHT DOOR","Z / C     LEFT / RIGHT LIGHT","SPACE     FLIP MONITOR","1-0 / -   SELECT CAMERA","WASD      CYCLE CAMERAS","M / V     MUTE CALL / SOUND","ENTER     HONK / CONFIRM","ESC       PAUSE / BACK"};
        for(int i=0;i<10;i++)text(32,22+i*11,help[i]);break;}
    }
    if(saveError)text(4,2,"SAVE ERROR",0xf800);
}
