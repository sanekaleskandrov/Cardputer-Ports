#include "locale.inc"
int qty[]={0,1},archive,entry,part,lakeX,lakeY;
float sceneAge;
constexpr int amounts[]={0,1,5,10,20};
void mainMenu(){
    side=-1;speak(-1);music(12);enter(Grid);
    if(challenge<0)for(int j=0;j<16;j++)if(!memcmp(s.levels,preset+50*j,50)){challenge=j;break;}
}
void ready(){save();enter(Ready);play(10);}
void controls(Page back){helpBack=back;enter(Help);}
void cutPart(int k){
    part=k;sceneAge=0;
    if(film==13){music(262);speak(-1);return;}
    if(film%2==0){
        int j=film/2;
        int seq[]={225,226,227+j,233+j,239};
        music(241);speak(j==6?240:seq[k]);
    }else{
        int j=film/2;
        int seq[]={247+j,252+j,257+j};
        music(k?244:243);speak(j==5?264:seq[k],j==5?335:320+j*3+k);
    }
}
void cut(int id,Page ret){
    film=id;after=ret;
    if(id==14){lakeX=125;lakeY=20;music(301);enter(Lake);return;}
    enter(Movie);cutPart(0);
}
void endCut(){
    speak(-1);music(12);
    if(after==Unlocks)enter(Unlocks,film);else mainMenu();
}
void results(){
    if(prize>=0){enter(Gift);play(267);}
    else if(film>=0)cut(film,Grid);else mainMenu();
}
void gameOver(){
    enter(Lost);int id=talkID[g.kill];
    if(id>=0){
        if(id==89){int all[]={89,90,91,100,102};id=all[roll(5)];}
        else if(id==288){int all[]={288,289,290,291,297};id=all[roll(5)];}
        else if(id==177){int all[]={177,178,179,180,182};id=all[roll(5)];}
        else if(id==263){int all[]={263,265,268};id=all[roll(3)];}
        else if(id==103||id==151||id==155)id+=roll(4);
        else if(id==269)id+=roll(2);
        else if(id>=107&&id!=164&&id!=165&&id!=166&&id!=292)id+=roll(5);
        speak(id);
    }
}
int archiveLen(){return archive==0?2184:archive==1?41:308;}
void gallerySound(){speak(archive==2?musicIDs[entry]:-1);music(-1);}
void handle(unsigned t,unsigned keys,float dt){
    unsigned held=keys&(Gas|Brake|Left|Right|PrevWeapon|NextWeapon);
    if(!held||t&held)repeat=.36f;
    else if((repeat-=dt)<=0){repeat=.085f;t|=held;}
    int x=!!(t&Right)-!!(t&Left),y=!!(t&Brake)-!!(t&Gas),q=!!(t&NextWeapon)-!!(t&PrevWeapon);
    bool ok=t&(Action|Start|Hand),back=t&Pause;
    if((x||y||q)&&page<Ready&&page!=Gallery)play(14);
    switch(page){
    case Intro:
        if(ok||back)mainMenu();
        else if(age>2.75f&&!menu){menu=1;if(s.flashes)play(101);}
        else if(age>4)mainMenu();break;
    case Grid:
        if(back){if(side>=0)side=-1;else enter(Quit);break;}
        if(t&Map){side=side<0?6:-1;break;}
        if(t&DoorKey){controls(Grid);break;}
        if(t&SaveGame){save();say("OK");break;}
        if(t&Reset){side=7;enter(Options);break;}
        if(side<0){
            int col=cell%10+x;
            if(col==10){side=cell/10;break;}
            cell=wrap(cell/10+y,5)*10+wrap(col,10);
            if(q||number>=0||(t&(Use|Hand))){
                s.levels[cell]=number>=0?number:(t&Use)?20:(t&Hand)?0:clamp(int(s.levels[cell])+q,0,20);
                challenge=-1;play(10);
            }
            if(t&Action)enter(Profile);
            if(t&Start)ready();
        }else{
            side=wrap(side+y,8);
            if(side<2&&(q||x>0))qty[side]=wrap(qty[side]+q+(x>0),5);
            if(x<0){side=-1;break;}
            if(ok)switch(side){
            case 0:case 1:
                for(auto& n:s.levels)n=min(20,(side?n:0)+amounts[qty[side]]);
                challenge=-1;play(10);break;
            case 2:enter(Offices,s.office);break;
            case 3:enter(Power);break;
            case 4:case 5:enter(Challenges,8*(side-4));break;
            case 6:ready();break;
            case 7:enter(Options);break;
            }
        }break;
    case Profile:
        cell=wrap(cell+x+10*y,50);
        if(back||ok)enter(Grid);break;
    case Challenges:
        menu=wrap(menu+y+8*x+8*q,16);
        if(back)enter(Grid);
        if(ok){memcpy(s.levels,preset+50*menu,50);challenge=menu;side=6;enter(Grid);play(10);}break;
    case Power:case Offices:
        menu=wrap(menu+x+y+q,4);
        if(back){save();enter(Grid);break;}
        if(ok){
            if(page==Power){
                if(s.items[menu])armed^=1<<menu;else play(22);
            }else if(int(s.high)>=gates[menu]){s.office=menu;save();enter(Grid);}
            else play(22);
        }break;
    case Options:{
        if(back){save();enter(Grid);break;}
        menu=wrap(menu+y,10);
        u8* values[]={&s.en,&s.subs,&s.vol,&s.music,&s.pan,&s.flashes,&s.hints};
        if(menu<7&&(x||q||ok)){
            auto& v=*values[menu];v=wrap(v+(ok?1:x+q),menu==2||menu==3?6:2);play(14);
        }else if(ok){
            save();
            if(menu==7)controls(Options);
            else if(menu==8)enter(Unlocks);
            else{archive=entry=0;enter(Gallery);gallerySound();}
        }
        break;}
    case Help:
        menu=wrap(menu+x+y+q,3);
        if(ok||back)enter(helpBack,helpBack==Options?7:0);break;
    case Unlocks:
        menu=wrap(menu+x+y*5+q,15);
        if(back)enter(Options,8);
        else if(ok){if(s.films>>menu&1)cut(menu,Unlocks);else play(22);}break;
    case Gallery:
        if(back){speak(-1);music(12);enter(Options,9);break;}
        if(y||t&Map){archive=wrap(archive+(y?y:1),3);entry=0;}
        entry=wrap(entry+x+10*q+(!!(t&LookRight)-!!(t&LookLeft))*100,archiveLen());
        if(y||x||q||ok||(t&(Map|LookLeft|LookRight)))gallerySound();break;
    case Ready:
        if(back)enter(Grid);else if(age>1.3f||ok)begin();break;
    case Paused:
        menu=wrap(menu+y,4);
        if(back||(ok&&!menu))enter(Night);
        else if(ok&&menu==1)controls(Paused);
        else if(ok&&menu==2)begin();
        else if(ok&&menu==3){save();mainMenu();}break;
    case Scare:if(age>1.18f)gameOver();break;
    case Lost:case Won:
        if(age>.65f&&(ok||back))results();break;
    case Gift:
        if(ok||back||age>3){prize=-1;results();}break;
    case Movie:{
        if(back||t&Start){endCut();break;}
        sceneAge+=dt;
        bool done=film==13?age>=48:!channels[1].size&&sceneAge>.6f;
        int count=film>=11?1:film%2?3:5;
        if(done||ok){if(part+1>=count)endCut();else cutPart(part+1);}
        break;}
    case Lake:
        lakeX=clamp(lakeX+3*x,4,223);lakeY=clamp(lakeY+3*y,4,116);
        if(lakeX>60&&lakeX<180&&lakeY>47&&lakeY<95){music(-1);enter(Intro);}
        else if(back)endCut();else if(ok)menu=1-menu;break;
    case Quit:
        if(back)mainMenu();
        else if(ok){save();
#ifdef __XTENSA__
            software_reset();
#endif
        }break;
    default:break;
    }
}
void button(int x,int y,int w,int h,const char* label,bool on=false,bool go=false){
    for(int j=0;j<h;j++)fill(x,y+j,w,1,(go?0x2a20:0x0085)+(go?0x820:0x43)*(min(j,h-j)/2));
    border(x,y,w,h,on?gold:white);if(on)border(x+1,y+1,w-2,h-2,gold);
    center(y+(h-7)/2,label,on?gold:white,x+w/2);
}
void roster(){
    backdrop(3051);
    for(int i=0;i<50;i++){
        int x=1+(i%10)*20,y=2+(i/10)*26;
        bool sel=side<0&&cell==i;
        int level=s.levels[i];
        if(!level&&!sel)shade(x+1,y+1,18,24);
        border(x,y,20,26,sel?gold:level?white:0x52ca);
        if(sel)border(x+1,y+1,18,24,gold);
        int start=x+(level>=10?6:12);
        fill(start,y+17,x+19-start,8,0);num(start+1,y+17,level,level?lime:dim);
    }
    const char* labels[]={"SET","ADD",tr("ОФИС","OFFICE"),tr("БОНУС","POWER"),tr("ИГРЫ 1","CHAL 1"),tr("ИГРЫ 2","CHAL 2"),tr("СТАРТ","GO!"),tr("ОПЦИИ","OPTIONS")};
    for(int i=0;i<8;i++){
        int y=i<6?2+12*i:110+12*(i-6);
        if(i<2){
            button(202,y,37,12,"",side==i);text(204,y+2,i?"+":tr("ВСЕ","SET"),white);
            num(226,y+2,amounts[qty[i]],gold);
        }else button(202,y,37,12,i==7&&s.en?"OPTS":labels[i],i==side,i==6);
    }
    fill(202,75,37,34,0);text(203,75,tr("ОЧКИ","SCORE"),sky);num(203,83,score(s.levels),white);
    text(203,92,tr("РЕКОРД","BEST"),sky);num(203,100,s.high,gold);
    if(side<0&&age<1.6f&&s.hints)stripe(125,"E INFO   Q/G -/+   TAB   ENTER",white);
    if(side>=0&&side<2)stripe(125,side==0?tr("ВСЕМ: Q/G   ENTER","SET ALL: Q/G   ENTER"):tr("ДОБАВИТЬ: Q/G   ENTER","ADD ALL: Q/G   ENTER"),gold);
}
void wrapped(const char* line,int y){
    while(*line&&y<=115){
        int n=min(37,int(strlen(line)));
        if(line[n])while(n&&line[n]!=' ')n--;
        if(!n)n=37;
        char b[38];memcpy(b,line,n);b[n]=0;text(9,y,b,white);
        line+=n;if(*line==' ')line++;y+=10;
    }
}
void viewMovie(){
    if(film==13){
        int n=int(age*13)%41;mid(golden[n],128,121);
        for(int i=0;i<int(age/10);i++)shade(0,0,W,H);
    }else if(film%2==0){
        int j=film/2;
        if(j==6){backdrop(127);if(sceneAge>8)mid(876,95,24,170,33);}
        else if(!part){
            if(sceneAge<5){image(95,0,-int(sceneAge*21),240,258);mid(1683,166,57);}
            else if(sceneAge<14){backdrop(985);image(1720,88,21,159,114);image(bag[j],26,84,53,51);}
            else backdrop(sceneAge<20?93:sceneAge<28?244:248);
        }else if(part==1)backdrop(94);
        else if(part==2){backdrop(985);image(date[j],27,9,119,126);}
        else if(part==3)backdrop(sceneAge<8?91:89);
        else{backdrop(93);mid(1778,139,22,121,86);}
    }else{
        int j=film/2,tree[]={1876,1801,1878,1879,1880};
        if(j==5)backdrop(sceneAge>18?87:257);
        else if(part==0){
            backdrop(sceneAge<5?243:sceneAge<12?253:sceneAge<32?tree[j]:250);
            if(sceneAge<5)mid(1795,179,58);
        }else if(part==1)backdrop(sceneAge<7?252:sceneAge<15?1842:259);
        else{backdrop(sceneAge<15?1870:988);if(sceneAge>21)mid(1873,140,38);}
    }
}
void draw(){
    fill(0,0,W,H,0);
    if(page>=Profile&&page<=Gallery)backdrop(3000);
    switch(page){
    case Intro:
        if(menu&&s.flashes){int box[]={1430,1431,1432,2158,2159};backdrop(box[clamp(int((age-2.75f)*4),0,4)]);break;}
        image(709,0,28,92,98);center(20,"ULTIMATE",white,170,2);center(39,"CUSTOM NIGHT",gold,165,2);
        center(78,tr("ГРОМКИЕ ЗВУКИ","LOUD NOISES"),paper,165);
        center(90,tr("И ВСПЫШКИ","AND FLASHES"),paper,165);button(131,109,66,17,"ENTER",true);break;
    case Grid:roster();break;
    case Profile:
        image(portraits[cell],7,5,32,42);text(46,12,names[cell],white);text(46,28,"AI",sky);num(66,28,s.levels[cell],lime);
        if(s.en)image(3150+cell,9,48);else wrapped(tips[cell],53);
        stripe(125,"A/D   < >     ENTER",gold);break;
    case Challenges:{
        const char* labels[][2]={
            {"АТАКА МИШЕК 1","BEARS ATTACK 1"},{"АТАКА МИШЕК 2","BEARS ATTACK 2"},{"АТАКА МИШЕК 3","BEARS ATTACK 3"},
            {"ВНИМАНИЕ 1","PAY ATTENTION 1"},{"ВНИМАНИЕ 2","PAY ATTENTION 2"},
            {"ЖЕНСКАЯ НОЧЬ 1","LADIES NIGHT 1"},{"ЖЕНСКАЯ НОЧЬ 2","LADIES NIGHT 2"},{"ЖЕНСКАЯ НОЧЬ 3","LADIES NIGHT 3"},
            {"ПОЛЗУНЫ 1","CREEPY CRAWLIES 1"},{"ПОЛЗУНЫ 2","CREEPY CRAWLIES 2"},{"АТАКА КОШМАРОВ","NIGHTMARES ATTACK"},
            {"В ЛОВУШКЕ","SPRINGTRAPPED"},{"СТАРЫЕ ДРУЗЬЯ","OLD FRIENDS"},{"ХАОС 1","CHAOS 1"},{"ХАОС 2","CHAOS 2"},{"ХАОС 3","CHAOS 3"}};
        center(4,tr("ИСПЫТАНИЯ","CHALLENGES"),white);
        for(int i=0;i<16;i++){
            int x=2+(i/8)*119,y=16+(i%8)*13;
            button(x,y,106,13,labels[i][s.en],i==menu);
            if(s.stars>>i&1)image(1630,x+107,y+1,10,11);
        }
        text(12,125,"ENTER",lime);text(74,125,tr("ОЧКИ","SCORE"),white);num(113,125,score(preset+50*menu),gold);break;}
    case Offices:case Power:{
        bool power=page==Power;
        center(6,power?tr("УСИЛЕНИЯ","POWER-UPS"):tr("ОФИС","OFFICE"),white);
        for(int j=0;j<4;j++){
            int x=3+j*59;
            image(3070+4*power+j,x,21);
            bool on=power?(armed>>j&1):s.office==j;
            if(!power&&gates[j]>int(s.high))shade(x,21,56,56);
            border(x,21,56,56,j==menu?gold:on?lime:white);
            if(power)num(x+23,82,s.items[j],white);else if(!on)num(x+16,82,gates[j]);
            if(on)image(133,x+2,80,11,11);
        }
        center(99,power?powerNames[menu][s.en]:gates[menu]>int(s.high)?tr("НУЖЕН РЕКОРД","HIGH SCORE REQUIRED"):tr("ДОСТУПНО","UNLOCKED"),gold);
        button(82,114,76,16,"ENTER");break;}
    case Options:{
        center(4,tr("НАСТРОЙКИ","OPTIONS"),white);
        int v[]={s.en,s.subs,s.vol,s.music,s.pan,s.flashes,s.hints};
        for(int j=0;j<10;j++){
            int y=15+12*j;
            if(menu==j)fill(18,y-1,204,11,0x0290);
            text(25,y+1,opts[j][s.en],menu==j?gold:white);
            if(j==0)text(167,y+1,s.en?"EN":"RU",sky);
            else if(j==2||j==3)num(167,y+1,v[j],lime);
            else if(j<7)text(167,y+1,v[j]?tr("ВКЛ","ON"):tr("ВЫКЛ","OFF"),sky);
            else text(167,y+1,">",white);
        }break;}
    case Help:
        center(8,tr("УПРАВЛЕНИЕ","CONTROLS"),gold);num(182,8,menu+1);text(189,8,"/3");
        for(int j=0;j<6;j++)center(27+j*15,guide[6*menu+j][s.en],white);
        center(122,"A/D    ENTER",sky);break;
    case Unlocks:
        center(5,tr("ЭПИЗОДЫ","EPISODES"),white);
        if(s.high>=8000)image(s.high>=10600?2207:s.high>=9000?2206:2205,193,2,9,17);
        for(int j=0;j<15;j++){
            int x=6+j%5*46,y=20+j/5*29;
            image(j==14?1549:j==13?296:j%2?253:244,x,y,43,26);
            if(!(s.films>>j&1)){shade(x,y,43,26);text(x+17,y+9,"?",white);}
            border(x,y,43,26,j==menu?gold:dim);
        }
        center(110,menu==14?"OLD MAN CONSEQUENCES":menu==13?"GOLDEN FREDDY":menu%2?"BEAR OF VENGEANCE":"TOY CHICA",gold);
        text(14,124,tr("ПОБЕДЫ","WINS"));num(62,124,s.won);text(92,124,"50/20");timer(145,124,s.best);break;
    case Gallery:
        if(!archive)fit(showArt[entry],234,107);
        if(archive==1)fit(scareFrames[entry*20+int(age*18)%20],232,109);
        if(archive==2){
            int id=musicIDs[entry];mid(1416,56,72);text(18,55,"ID");num(38,55,id);
            fill(12,105,215,3,dim);fill(12,105,215-(channels[1].size*215u)/max(u32(1),clips[id].size),3,lime);
        }
        text(7,3,archive==0?tr("ГРАФИКА","ART"):archive==1?tr("СКРИМЕРЫ","SCARES"):tr("ЗВУК","AUDIO"),sky);
        num(140,3,entry+1);text(168,3,"/");num(176,3,archiveLen());center(125,"W/S  A/D  Q/G  J/L",gold);break;
    case Ready:
        image(1437,98,33,44,47);center(89,"12 AM",white);center(105,tr("ПЕРЕЖИВИ НОЧЬ ДО 6 УТРА","SURVIVE UNTIL 6 AM"),sky);break;
    case Night:renderNight();break;
    case Paused:{
        renderNight();shade(0,0,W,H);
        const char* labels[]={tr("ПРОДОЛЖИТЬ","RESUME"),tr("УПРАВЛЕНИЕ","CONTROLS"),tr("ЗАНОВО","RETRY"),tr("МЕНЮ","MENU")};
        for(int i=0;i<4;i++)button(64,27+21*i,112,19,labels[i],menu==i);break;}
    case Scare:{
        int i=scareID[g.kill]*20+min(19,int(age*18));
        if(g.kill==13)mid(1359,115,135);
        else{int id=scareFrames[i];mid(id,pics[id].w,pics[id].h);}
        break;}
    case Lost:
        if(g.kill==34)backdrop(age<25?303:age<90?367:745);
        else if(g.kill==13||g.kill==56)image(949,61,1,114,134);
        mid(199,109,17,120,54);timer(102,74,int(g.time*10));
        stripe(91,g.kill<50?names[g.kill]:g.kill==56?"FREDBEAR":"???",sky);
        if(age>1)stripe(116,"ENTER",dim);break;
    case Won:
        for(int k=0;k<70;k++){
            int f=(int(age*40)+k*17)%64;
            int x=(k%3)*84+38+((k*13)%31-15)*f/13;
            int y=30+(k%4)*19+((k*17)%29-18)*f/14+f*f/40;
            fill(x,y,2,2,k&1?gold:sky);
        }
        if(age<2)center(52,"6 AM",white,120,4);
        else{
            fit(praise[min(5,g.points/2000)*21+int(age*20)%21],190,22,120,31);
            mid(124,92,12,120,58);num(106,77,min(g.points,int((age-2)*4000)),gold);
            if(newBest)mid(1459,92,11,120,97);
            stripe(119,"ENTER",white);
        }break;
    case Gift:mid(1911,111,34,120,23);mid(reward[prize*11+min(10,int(age*15))],66,66,120,80);center(121,powerNames[prize][s.en],sky);break;
    case Movie:viewMovie();break;
    case Lake:
        fill(57,44,126,56,0x5800);image(1549,36,68,31,20);image(bear[int(age*6)%4],lakeX,lakeY,14,14);
        if(menu)stripe(115,tr("ОСТАВЬ ДЕМОНА ЕГО ДЕМОНАМ.","LEAVE THE DEMON TO HIS DEMONS."));break;
    case Quit:button(49,56,142,24,tr("ВЫХОД В DECKDUO?","EXIT TO DECKDUO?"),true);center(94,"ENTER / BACK");break;
    }
    if(page==Night||page==Lost||page==Movie||page==Gallery)subtitles();
    if(toast>0)stripe(26,note,gold);
    if(badSave&&page==Grid)stripe(2,"SAVE?",scarlet);
}
