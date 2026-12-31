constexpr const char* days[]={"","MONDAY","TUESDAY","WEDNESDAY","THURSDAY","FRIDAY","SATURDAY"};
constexpr const char* suppliers[]={"DUMPSTER DIVER WEEKLY","STAN'S BUDGET TECH","SMILES AND SERVOS","RARE FINDS AUCTION"};
constexpr int sponsors[]={250,500,1000,2500,5000};
constexpr int adverts[]={1265,1343,1344,1346,1347};
constexpr int unlock[]={0,100,1000,3000};
constexpr int badges[]={2503,2504,2486,1787};
int capacity(){return 6+3*r.space;}
int inSlot(int i){for(int j=0;j<capacity();j++)if(r.slots[j]==i+1)return j;return -1;}
bool robot(int i){return (i>=9&&i<=13)||(i>=25&&i<=28)||(i>=41&&i<=44)||i==52||(i>=55&&i<=58);}
int stageSize(int i){
    return i==4?1:i==5?2:i==22?1:i==23?2:i==30?4:i==31?5:0;
}
bool gameItem(int i){
    return i==0||i==1||i==8||i==18||i==19||i==29||(i>=32&&i<=37)||i==45||i==47||i==51||i==53||i==54;
}
int category(int i){
    if(stageSize(i))return i==4||i==22?1:2;
    if(i==2||i==3||i==15||i==50)return 3;
    if(i==16||i==17)return 4;
    return gameItem(i)||robot(i)||i==20||i==38||i==49?0:5;
}
bool active(int i){return r.items[i]&&(category(i)?r.items[i]==2:inSlot(i)>=0);}
bool fits(int i,int slot){
    if(!robot(i))return true;
    int seats=0,used=0,heavy=0,stars=0;
    for(int j=0;j<60;j++)if(stageSize(j)&&active(j)){
        seats+=stageSize(j);
        if(j>=22)heavy+=stageSize(j);
    }
    for(int j=0;j<capacity();j++)if(j!=slot&&robot(r.slots[j]-1)){
        used++;stars+=r.slots[j]-1>=25;
    }
    return used<seats&&(i<25||stars<heavy);
}
struct Stats{int atmo,safe,fun,bonus,risk,happy;};
Stats stats(){
    Stats v{0,0,0,0,3,0};
    for(int i=0;i<60;i++)if(active(i)){
        auto& g=goods[i];int m=r.mods[i];
        v.atmo+=g.atmo+bool(m&2);v.safe+=g.safe;v.fun+=g.fun;
        v.bonus+=g.bonus+bool(m&4);v.risk+=g.risk+(m>>3)-bool(m&1);v.happy+=g.happy;
    }
    v.risk=max(0,v.risk-v.safe);return v;
}
void achievements(){
    const int sets[][5]={{9,10,11,12,13},{25,26,27,28,52},{41,42,43,44,55},{56,57,58,-1,-1}};
    const int bonus[]={1000,10000,20000,0};
    for(int a=0;a<4;a++)if(!(r.ach>>a&1)){
        bool all=true;
        for(int i:sets[a])if(i>=0&&!active(i))all=false;
        if(all){r.ach|=1<<a;s.badges|=1<<a;r.cash+=bonus[a];say("ACHIEVEMENT UNLOCKED");play(256);}
    }
}
int discount(int i){
    for(int k=4;k>=0;k--)if(r.sale[k]==i+1)return min(4,k+1);
    return 0;
}
int price(int i){return goods[i].price/(1+discount(i));}
int balance(){return s.rich?999999:r.cash;}
void debit(int amount){if(!s.rich)r.cash-=amount;}
void buy(){
    if(r.spent<unlock[item/15])return error("CATALOG LOCKED");
    if(r.items[item])return error("SOLD OUT");
    if(item==59&&r.ach!=15)return error("COMPLETE ALL FOUR SETS");
    int cost=price(item);
    if(balance()<cost)return error("NOT ENOUGH CASH");
    debit(cost);r.spent+=cost;
    if(cost<goods[item].price){
        r.mods[item]|=discount(item)<<3;
        if(roll(4)==0)r.robots|=1<<roll(4);
    }
    int cat=category(item);
    if(cat&&cat<5)for(int j=0;j<60;j++)if(category(j)==cat&&r.items[j])r.items[j]=1;
    r.items[item]=cat?2:1;
    if(item==55)r.robots|=8;
    play(23);say(cat?"INSTALLED":"PLACE IN BLUEPRINT MODE");save();
}
void goDay(){
    s.seen=1;
    r.day++;r.phase=0;r.tokens=10;item=cell=0;
    for(auto& q:r.sale)q=r.day==1?0:1+roll(60);
    enter(Day);music(4);speak(-1);save();
}
float cameraY=25;
bool modPanel;
void plan(){enter(Plan);music(5);speak(-1);}
void shop(){enter(Shop);music(4);speak(-1);}
void nextPick(int d){
    for(int n=0;n<61;n++){
        pick=wrap(pick+d,61);
        if(pick==60||(r.items[pick]&&!category(pick)&&(inSlot(pick)<0||inSlot(pick)==cell)))break;
    }
}
void manage(unsigned t){
    int x=dx(t),y=dy(t);
    if(page==Day){if(t&ok){shop();if(r.day==1)speak(159);}return;}
    if(page==Ready){
        if(t&Pause)plan();
        else if(t&ok){
            auto v=stats();
            if(roll(100)<min(80,v.risk*3))r.robots|=1<<roll(4);
            r.phase=1;save();beginNight();
        }
        return;
    }
    if(page==Offer){
        if(dx(t)||dy(t))menu^=1;
        if(t&Pause||((t&ok)&&menu))plan();
        else if(t&ok){r.ads|=1<<(r.day-1);r.cash+=sponsors[r.day-1];play(23);save();plan();}
        return;
    }
    if(t&CameraKey)speak(-1);
    if(page==Shop){
        if(x||y||t&(PrevWeapon|Action)){
            int cat=wrap(item/15+axis(t,PrevWeapon,Action),4);
            item=cat*15+wrap(item%15+x+y*5,15);play(14);
        }
        if(t&ok)buy();
        if(t&Map)plan();
        return;
    }
    if(page==Parts){
        if(t&Pause){plan();return;}
        if(x||y)nextPick(x?x:y);
        if(t&ok){
            if(pick<60&&!fits(pick,cell))return error("NEED A BIGGER OR STURDY STAGE");
            r.slots[cell]=pick==60?0:pick+1;plan();play(254);achievements();save();
        }
        return;
    }
    if(t&CameraKey)modPanel=!modPanel;
    cell=wrap(cell+x+y*2,capacity());
    int i=r.slots[cell]-1;
    if(t&Map){shop();return;}
    if(t&Use){enter(Ready);return;}
    if(t&TimeKey){
        if(r.day>=6||(r.ads>>(r.day-1)&1))return error("NO OFFER TODAY");
        enter(Offer);return;
    }
    if(t&Reset){
        int cost=r.space?1000:250;
        if(r.space==2||balance()<cost)return error(r.space==2?"MAX SIZE":"NOT ENOUGH CASH");
        debit(cost);r.space++;play(23);save();return;
    }
    if(t&Start){pick=i<0?60:i;if(i<0)nextPick(1);enter(Parts);return;}
    if(i<0)return;
    if(t&Hand){
        if(!gameItem(i))return error("NO PLAY TEST");
        if(!(s.settings&16)){
            if(!r.tokens)return error("NO TOKENS LEFT");
            r.tokens--;
        }
        save();beginArcade(i);return;
    }
    if(number>=1&&number<=3){
        int mask=1<<(number-1),cost=number==3?100:50;
        if(r.mods[i]&mask)return error("ALREADY INSTALLED");
        if(balance()<cost)return error("NOT ENOUGH CASH");
        debit(cost);r.mods[i]|=mask;save();say("UPGRADED");play(23);
    }
}
void drawShop(){
    int cat=item/15,d=discount(item);
    backdrop(2820+item);
    sprite(2920+r.day,120,9);
    for(int j=0;j<4;j++)if(r.spent<unlock[j])shade(8+(cat==j?10:0),18+j*100/8,70,12);
    image(422,9,23+cat*100/8,6,4);
    smallNum(147,114,balance());smallNum(197,27,price(item),white,true);
    helpy(218,129);
    bool locked=r.spent<unlock[cat]||(item==59&&r.ach!=15);
    if(locked){
        mid(201,56,16,153,65);
        if(r.spent<unlock[cat]){tiny(14,113,"SPEND");smallNum(83,113,unlock[cat]-r.spent,gold,true);}
    }else if(r.items[item])mid(200,56,56,153,65);
    else{
        image(2931,150,111);
        if(balance()<price(item))shade(150,111,49,14);
        if(d){
            mid(137,56,22,153,65);tiny(110,97,"CONDITION");
            tiny(110,104,d==1?"VERY GOOD":d==2?"GOOD":d==3?"POOR":"VERY POOR",gold);
            tiny(12,113,"WARNING!",scarlet);smallNum(60,106,goods[item].risk+d,scarlet);
        }
        for(int j=0;j<4;j++){
            int p=(int(age*20)+j*13)%53;
            if(p<12)mid(986,1+min(p,12-p),1+min(p,12-p),116+(j%2)*71,37+j*16);
        }
    }
    if(voice==159&&channels[1].size)image(159,8,124,27,5);
}
struct Spot{int x,y;};
Spot spot(int j){
    // Original "make att" positions, with extra storage on the stage side.
    constexpr Spot pos[][12]={
        {{1193,1168},{2507,1192},{1190,1481},{2501,1483},{1280,804},{2440,804}},
        {{1015,1082},{2697,1094},{1015,1404},{2697,1416},{1015,1726},{2697,1738},{1280,753},{1880,789},{2400,789}},
        {{756,1030},{3047,1060},{756,1342},{3047,1372},{756,1654},{3047,1684},{1027,1968},{2657,1964},{1190,729},{1690,750},{2190,750},{2690,750}}};
    auto p=pos[r.space][j];
    return {120+(p.x-1874)*240/(r.space==0?1920:r.space==1?2400:3072),p.y/8};
}
void follow(float dt){
    int y=robot(r.slots[cell]-1)?80:spot(cell).y;
    float target=clamp(y-105,0,135);
    cameraY+=clamp(target-cameraY,-dt*200,dt*200);
}
int inventoryIcon(int id){
    if(robot(id)){
        for(int j=0;j<18;j++)if(actors[j]==id)return 367+j;
    }
    constexpr int things[]={0,1,8,18,19,29,32,33,34,35,36,37,45,47,51,53,54,49};
    constexpr int icons[]={264,265,266,291,195,292,293,294,295,296,262,298,299,300,301,302,529,263};
    for(int j=0;j<18;j++)if(id==things[j])return icons[j];
    return goods[id].icon;
}
void drawPlan(){
    int y=int(cameraY),base=2880+2*(r.space==2&&active(46)?3:r.space);
    image(base,0,-y,240,135,true);image(base+1,0,135-y);
    int floorTop=r.space==0?91:r.space==1?66:59;
    int lineY=floorTop-y;
    if(active(14))mid(270,30,26,101,lineY-24);
    if(active(48))mid(267,24,20,90,lineY-32);
    if(active(6))mid(257,28,30,49,lineY-8);
    if(active(39))mid(286,30,31,202,lineY-11);
    if(active(7))mid(527,15,15,29,lineY-6);
    if(active(24))mid(258,15,28,116,lineY-10);
    if(active(40))for(int x:{73,166})mid(259,33,46,x,241-y);
    for(int i:{4,5,22,23,30,31})if(active(i)){
        int id=i==4?390:i==5?388:i==22?389:i==23?231:i==30?237:289;
        int x=category(i)==1?67:149;
        int w=category(i)==1?50:88;
        fit(id,w,65,x,lineY+(i>=30?0:4));
    }
    if(active(16)||active(17)){
        mid(active(17)?280:275,17,34,110,lineY-9);mid(active(17)?283:281,17,34,203,lineY-9);
    }
    if(r.ads&1)mid(1596,17,23,22,lineY+15);
    if(r.ads&2)mid(552,138,27,120,lineY-27);
    if(r.ads&4)mid(553,20,32,28,lineY-15);
    if(r.ads&8)mid(945,160,20,120,lineY-30);
    if(r.ads&16)mid(165,61,15,115,lineY-19);
    for(int j=0;j<3;j++)for(int k=0;k<(r.space?3:2);k++){
        if(!r.space&&j==2&&k)continue;
        int x=r.space?62+54*k:78+k*77,py=(r.space?141+29*j:133+37*j)-y;
        if(active(2)||active(3)||active(15)||active(50))for(int q=-1;q<=1;q++)
            mid(active(50)?542:active(15)?522:active(3)?198:196,13,9,x+q*14,py);
    }
    int anim=0;
    for(int j=0;j<capacity();j++){
        auto p=spot(j);int x=p.x,py=p.y-y;
        int i=r.slots[j]-1;
        if(robot(i)){
            int actor=0;while(actor<17&&actors[actor]!=i)actor++;
            bool single=active(4)||active(22);
            int ax=single&&!anim?67:126+13*((anim-single)%5);
            anim++;int id=dance[10*actor+(int(age*6)+j)%10];
            fit(id,24,32,ax,lineY-3);
            if(j==cell)mid(392,26,34,ax,lineY-3);
        }else if(i>=0)fit(goods[i].icon,32,35,x,py-5);
        else sprite(2979+(int(age*18)+j*4)%21,x,py);
        if(j==cell&&!robot(i))sprite(3000,x,py);
    }
    border(0,0,240,135,0x196f);image(2935,4,4);
    if(y>0)mid(537,8,6,120,5);
    if(y<135)for(int j=0;j<5;j++)fill(116+j,127+j,9-2*j,1,white);
    auto v=stats();int vals[]={v.atmo,v.safe,v.fun,v.bonus,v.happy,v.risk};
    image(525,193,3,43,10);smallNum(234,5,balance());
    image(166,197,13,39,44);
    const char* keys[]={"ATMO","H+S","ENTE","REVE","HAPP","RISK"};
    for(int j=0;j<6;j++){
        u16 c=j==5?scarlet:white;tiny(200,15+7*j,keys[j],c);smallNum(234,15+7*j,vals[j],c);
    }
    if(r.day<6&&!(r.ads>>(r.day-1)&1))image(3033,192,57);
    fill(193,67,43,8,navy);tiny(195,68,"TOKENS");smallNum(235,68,s.settings&16?99:r.tokens,gold);
    bool nearRight=spot(cell).x>175;
    int bx=nearRight?53:193;
    if(r.space<2){
        fill(bx,102,43,8,navy);smallNum(bx+33,103,r.space?1000:250,white,true);image(3035,bx+4,110);
    }
    image(3034,bx,121);
    if(r.slots[cell]&&modPanel&&page==Plan){
        int x=nearRight?5:175;
        for(int j=0;j<4;j++){image(3029+j,x,53+11*j);if(j<3&&(r.mods[r.slots[cell]-1]>>j&1))shade(x,53+11*j,58,10);}
    }
    if(page==Parts){
        int panel=spot(cell).x<120?135:4;
        fill(panel,83,100,49,navy);border(panel,83,100,49,sky);
        int n=0,offset=0;
        for(int j=0;j<pick;j++)if(r.items[j]&&!category(j)&&(inSlot(j)<0||inSlot(j)==cell))offset++;
        offset=offset/18*18;
        for(int j=0;j<=60;j++)if(j==60||(r.items[j]&&!category(j)&&(inSlot(j)<0||inSlot(j)==cell))){
            if(n++<offset)continue;
            int x=panel+3+((n-1)%6)*16,yy=86+((n-1-offset)/6)*15;
            if(yy>120)continue;
            if(j==60)mid(1130,12,12,x+6,yy+6);else fit(inventoryIcon(j),13,13,x+6,yy+6);
            if(j==pick)border(x-1,yy-1,15,15,gold);
        }
        if(pick<60)fit(goods[pick].icon,36,36,spot(cell).x,clamp(spot(cell).y-y-4,26,112));
        stripe(5,pick==60?"EMPTY":goods[pick].name);
    }else if(page==Offer){
        shade(0,0,W,H);image(2899+r.day,70,4);smallNum(116,115,sponsors[r.day-1],white,true);
        image(2943,122,105);image(2944,135,117);cursor(menu?130:117,menu?120:110);
    }else if(page==Ready){
        shade(0,0,W,H);sprite(3038,120,74);smallNum(154,76,r.rating);
        image(3034,193,121);cursor(187,125);
    }
}
