constexpr const char* seasons[]={"ВЕСНА","ЛЕТО","ОСЕНЬ","ЗИМА"};
constexpr const char* week[]={"ПН","ВТ","СР","ЧТ","ПТ","СБ","ВС"};
constexpr const char* zones[]={"ФЕРМА","ДОМ","ОСТАНОВКА","ПЕЛИКАН","ЛАВКА ПЬЕРА","ПЛЯЖ","ЛЕС","ГОРЫ","ШАХТА","ШАХТА",
    "КЛУБ","КЛУБ","ПЛОТНИЦКАЯ","РАНЧО МАРНИ","РЫБНАЯ ЛАВКА","САЛУН","КУЗНИЦА","ТРОПА","ПЕЩЕРА","ТАЙНЫЙ ЛЕС",
    "БОЛЬНИЦА","ДОМ АЛЕКСА","ТРЕЙЛЕР","ДОМ СЭМА","ДОМ МЭРА","ДОМ ХЕЙЛИ","МУЗЕЙ","ДОМ ЭЛЛИОТА","БАШНЯ","ДОМ ЛЕИ",
    "ГИЛЬДИЯ","ПАЛАТКА","ДЖОДЖАМАРТ","ВОКЗАЛ","ПОДВАЛ","ТОННЕЛЬ","КУПАЛЬНЯ","ТЕПЛИЦА","КУРЯТНИК","ХЛЕВ",
    "ЭЛЛИНГ ВИЛЛИ","ИМБИРНЫЙ ОСТРОВ","ДЖУНГЛИ","ХИЖИНА ЛЕО","СВЯТИЛИЩЕ","СЕВЕР ОСТРОВА","ПОЛЕВОЙ ОФИС","РАСКОПКИ","ЗАПАД ОСТРОВА","ОСТРОВНОЙ ДОМ",
    "ПЕЩЕРА ГУРМАНА","КРИСТАЛЛЫ","КАЮТА КАПИТАНА","КОМНАТА КИ","ЛАГУНА","БУХТА ПИРАТОВ","КУЗНЯ ВУЛКАНА","ДОМ НА ДЕРЕВЕ","КАНАЛИЗАЦИЯ","ЛОГОВО ЖУКОВ",
    "БОЛОТО ВЕДЬМЫ","ХИЖИНА ВЕДЬМЫ","ВЕРШИНА","ПУСТЫНЯ КАЛИКО","ОАЗИС","ПЕЩЕРА ЧЕРЕПА","КАЗИНО","РАЗВАЛИНЫ ДЖОДЖА","КИНОТЕАТР","ОРАНЖЕРЕЯ","БАССЕЙН","КОМНАТА ХАРВИ",
    "ВУЛКАН 1","ВУЛКАН 2","ВУЛКАН 3","ВУЛКАН 4","ВУЛКАН 5","ВУЛКАН 6","ВУЛКАН 7","ВУЛКАН 8","ВУЛКАН 9","ВУЛКАН 10"};
constexpr const char* tools[]={"МОТЫГА","ЛЕЙКА","ТОПОР","КИРКА","КОСА","УДОЧКА","МЕЧ","СЕМЕНА"};
constexpr const char* holidays[]={"ЯИЧНЫЙ ФЕСТИВАЛЬ","ЛУАУ","ЯРМАРКА","ПИР ЗИМНЕЙ ЗВЕЗДЫ"};
constexpr const char* challenges[]={"НАЙДИТЕ 5 ЯИЦ НА ПЛОЩАДИ","ДОБАВЬТЕ ДЫНЮ В СУП","ПОКАЖИТЕ ТЫКВУ НА ЯРМАРКЕ","ПОДАРИТЕ ХЛЕБ"};
constexpr const char* villagers[]={"АБИГЕЙЛ","АЛЕКС","КЭРОЛАЙН","КЛИНТ","ДЕМЕТРИУС","ЭЛЛИОТ","ЭМИЛИ","ЭВЕЛИН","ДЖОРДЖ","ГАС","ХЕЙЛИ","ХАРВИ",
    "ДЖАС","ДЖОДИ","ЛЕЯ","ЛЬЮИС","ЛИНУС","МАРНИ","МАРУ","ПЭМ","ПЕННИ","ПЬЕР","РОБИН","СЭМ","СЕБАСТИАН","ШЕЙН","ВИНСЕНТ","ВИЛЛИ","МАГ"};
struct Place{u8 z,x,y;};
#include "nuts.inc"
constexpr const char* others[]={"ЛЕО","ДЕДУШКА","КЕНТ","ПТАШКА","КИ","ДВОРФ","КРОБУС","МАРЛОН","ГЮНТЕР","МОРРИС","СЭНДИ","УЛИТКИНС","МЕДВЕДЬ","ГОБЛИН","ГУРМАН","ПОПУГАЙ"};
const char* actor(int i){return i<29?villagers[i]:i<45?others[i-29]:"ДОЛИНА";}
int portrait(int i){return i<29?120+i:i<43?604+i-29:i<45?620+i-29:19;}
bool island(){return (s.zone>=41&&s.zone<=56)||s.zone>=72;}
bool volcano(){return s.zone>=72;}
bool restored(){return s.bundles==63;}
bool celebrated(){return seen(191393)||seen(502261);}
int available(){return ch.total-ch.spent;}
enum Milestone:u32{Resort=1,House=2,West=4,Forge=8,Shrine=16,Bananas=32,Pirates=64,Survey=128,Crystal=256,Theater=512,Magic=1024,Obelisk=2048,Shadow=4096,Stump=8192,Caldera=16384,Mayor=32768,Scarecrow=65536,Furnace=131072,Silo=262144,Tree=524288,Skull=1048576,Lab=2097152,Master=4194304};
bool has(u32 f){return (ch.flags&f)==f;}
bool married(int i){return ch.spouse==1+i&&seen(80027);}
int partnerIndex(int id){for(int i=0;i<12;i++)if(partners[i]==id)return i;return -1;}
int ceremony(){return weddingPC[max(0,partnerIndex(ch.spouse-1))+(s.style>=3?12:0)];}
bool perfect(){return celebrated()&&s.deep==120&&seen(418172)&&seen(10040609)&&ch.total==130&&seen(8959199)&&done(130)&&has(Forge|Theater)&&ch.candles==4;}
void load(int,int,int);
void newGame();
void villagersHere();
void startShop(int);
void islandScatter();
void islandDraw(int,int);
bool adventure(int,int);
bool gateStory(int,int,int);
void storyControls(unsigned,int,int);
void storyView();
void project(int id);
void book(int tab=0);
void progress();
void nut(int n){ch.total=min(130,ch.total+n);sound(1);say("ЗОЛОТОЙ ОРЕХ!");}
struct __attribute__((packed)) EventInfo{
    u32 id;u16 pc,day,start,end;u8 zone,mask,weather,week,spouse;u16 gold;u8 friends[12],deps[6],exclude[2],pad;
};
struct __attribute__((packed)) Speech{u16 next,alt;u8 op,who;u32 arg;int8_t delta;u8 pad;char body[180];};
struct QuestInfo{u16 id,pc,gold;u8 target,pad;char name[32];};
struct LetterInfo{u16 day,pc;u8 quest;char name[35];};
static_assert(sizeof(EventInfo)==40&&sizeof(Speech)==192&&sizeof(QuestInfo)==40&&sizeof(LetterInfo)==40);
EventInfo eventAt(int i){
    EventInfo e{};if(!readAt(story,512+40*i,&e,sizeof e))failed=true;return e;
}
QuestInfo questAt(int i){
    QuestInfo q{};if(!readAt(story,512+40*(eventTotal+i),&q,sizeof q))failed=true;return q;
}
void complete(int n){
    if(done(n))return;
    auto q=questAt(n<100?n-1:31+n-100);
    if(q.id!=n){failed=true;return;}
    mark(ch.quests,n);s.money+=q.gold;
}
LetterInfo letterAt(int i){
    LetterInfo l{};if(!readAt(story,512+40*(eventTotal+questTotal+i),&l,sizeof l))failed=true;return l;
}
Speech phrase,option;
int sceneIndex,sceneChoice,optionCount,optionFirst,sceneBack,chapterTab,chapterRow,projectID;
u8 entries[256];int countEntries;
bool replay;
bool answer(u32 id,bool set=false){
    for(unsigned i=0;i<sizeof(answerIDs)/4;i++)if(answerIDs[i]==id){
        if(set&&!replay)mark(ch.answers,i);
        return bit(ch.answers,i);
    }
    return false;
}
bool ready(const EventInfo& e){
    if(e.zone!=s.zone||s.day<e.day||s.time<e.start||s.time>e.end||s.money<e.gold||!(e.mask>>season()&1)||!(e.week>>((s.day-1)%7)&1))return false;
    if((e.weather&&e.weather!=1+int(rain()))||(e.spouse!=255&&!married(e.spouse)))return false;
    for(int j=0;j<12;j+=2)if(bond(e.friends[j])<e.friends[j+1])return false;
    for(int i:e.deps)if(i&&!bit(ch.seen,i-1))return false;
    for(int i:e.exclude)if(i&&bit(ch.seen,i-1))return false;
    switch(e.id){
    case 611439:return !restored()&&!ch.joja;
    case 191393:return restored()&&!ch.joja;
    case 502261:return restored()&&ch.joja;
    case 112:return seen(80008);
    case 529952:return celebrated();
    case 418172:return ch.witch==5;
    case 9348571:return celebrated()&&ch.boat!=7;
    case 1039573:return ch.total>=10&&ch.parrot;
    case 10040609:return ch.total>=100;
    case 6497428:case 6497423:case 6497421:return !seen(6497428);
    case 404798:return s.bundles&8;
    case 900553:return restored();
    case 992553:return bag(Copper)||done(10);
    case 66:return ch.donations>=5;
    case 0:return bag(Diamond)||bag(109);
    case 690006:return s.kills>=50;
    case 1590166:return !seen(897405)&&s.style%2==0;
    case 897405:return !seen(1590166)&&s.style%2==1;
    case 92:return bag(134);
    case 94:case 95:return bag(74)&&(e.id==94?year()==1:year()>1);
    case 3:return bond(0)>=80;
    case 55:return answer(60002);
    case 584059:return answer(60001);
    case 3917589:return answer(60007);
    case 3917590:return seen(3917589);
    case 3917601:return done(126);
    case 6184644:return bag(119);
    case 2123343:return bond(6)>=100;
    case 2120303:return bag(101);
    case 691039:return ch.donations>=5;
    case 611173:return has(Mayor)&&!seen(e.id)&&((e.spouse!=255)==married(20));
    case 503180:return seen(611173);
    case 101:return !married(6);
    case 901756:return !married(0);
    case 195019:case 195099:return bag(120)&&!ch.spouse;
    case 195012:case 195013:return !bag(120)&&!ch.spouse;
    case 992559:return s.animals&&!seen(e.id)&&((e.spouse!=255)==married(6));
    case 1053978:return s.owned&2;
    case 2123243:return done(102);
    case 80022:return s.delivered;
    case 963113:return s.harvest>=25;
    case 3131209:return s.fish>=20;
    case 5837189:return done(105);
    case 150938:return done(110);
    case 8357109:return s.fish>=10;
    case 3206194:return done(132);
    case 963313:return done(103);
    case 980559:return !s.fish;
    default:return true;
    }
}
int evaluation(){
    int n=restored()*3+(s.deep==120)*2+(s.harvest>=50)+(s.harvest>=150)+(s.kills>=20)+(s.fish>=20)+(s.money>=10000)+(s.animals==3)+bool(ch.spouse);
    for(auto b:s.friendship)if(b>=80)n++;
    return 1+(n>=4)+(n>=8)+(n>=12);
}
bool fetch(int pc,Speech& a){
    if(pc<=0||pc>=pageTotal||!readAt(story,pageBase+192*pc,&a,sizeof a)){failed=true;enter(Play);return false;}
    a.body[179]=0;return true;
}
void finishScene(){
    int id=sceneIndex<0?-1:eventIDs[sceneIndex];
    if(!replay&&sceneIndex>=0){
        mark(ch.seen,sceneIndex);
        switch(id){
        case 739330:complete(13);s.tool=Rod;break;
        case 100162:s.owned|=4;s.tool=Sword;break;
        case 80008:complete(26);break;
        case 112:complete(1);break;
        case 529952:ch.witch=1;break;
        case 80009:ch.witch=2;break;
        case 418172:ch.witch=6;ch.flags|=Magic;break;
        case 80003:ch.birdie=1;break;
        case 80004:ch.birdie=8;complete(130);nut(5);break;
        case 558291:case 558292:ch.candles=evaluation();break;
        case 80001:ch.flags|=Lab;break;
        case 80020:ch.flags|=Theater;break;
        case 80006:ch.flags|=Master;break;
        case 80019:complete(30);s.hp=maxHealth();break;
        case 92:if(bag(134))bag(134)--;complete(21);break;
        case 94:case 95:if(bag(74))bag(74)--;complete(22);break;
        case 6184644:if(bag(119))bag(119)--;complete(127);break;
        case 2120303:if(bag(101))bag(101)--;complete(29);break;
        case 3917587:if(answer(60007)&&s.money>=5000)s.money-=5000;break;
        }
    }
    if(sceneBack>=0){int row=chapterRow;book(sceneBack);menu=min(row,max(0,countEntries-1));return;}
    if(id==80005){load(2,22,23);sceneIndex=eventIndex(60367);enter(Scene);fetch(eventAt(sceneIndex).pc,phrase);return;}
    if(id==60367){load(0,64,16);save();return;}
    if(id==80021){load(14,4,4);save();return;}
    if(id==80017){enter(Voyage);return;}
    if(id==80020){load(3,96,51);save();return;}
    if(id==80027){load(0,64,16);save();return;}
    if(id>=80023&&id<=80026){enter(Report);return;}
    enter(Play);villagersHere();
    if(!replay&&id>=0&&(id<80100||id>=80200))save();
}
void advance(int pc){
    optionCount=0;
    for(int k=0;k<64;k++){
        if(!pc){finishScene();return;}
        if(!fetch(pc,phrase))return;
        switch(phrase.op){
        case 1:optionCount=phrase.arg;optionFirst=phrase.next;menu=0;fetch(optionFirst,option);return;
        case 3:pc=phrase.arg==unsigned(sceneChoice)?phrase.alt:phrase.next;break;
        case 4:pc=answer(phrase.arg)?phrase.alt:phrase.next;break;
        case 5:answer(phrase.arg,true);pc=phrase.next;break;
        case 7:pc=s.style>=3?phrase.alt:phrase.next;break;
        case 8:pc=unsigned(evaluation())==phrase.arg?phrase.alt:phrase.next;break;
        default:return;
        }
    }
    failed=true;enter(Play);
}
void beginScene(int index,int pc,int back=-1,bool again=false){
    sceneIndex=index;sceneChoice=-1;sceneBack=back;replay=again;chapterRow=menu;
    enter(Scene);advance(index>=0&&eventIDs[index]==80027?ceremony():pc);
}
void scene(int id){int i=eventIndex(id);if(i>=0)beginScene(i,eventAt(i).pc);}
bool trigger(){
    if(s.event==1||s.zone==9||volcano())return false;
    for(int id:{191393,502261,611439,529952,418172,9348571,1039573,6497423,6497421,6497428,8959199,10040609,112,558291,2146991}){
        int i=eventIndex(id);
        if(eventZones[i]==s.zone&&!bit(ch.seen,i)&&ready(eventAt(i))){scene(id);return true;}
    }
    for(int i=0;i<eventTotal;i++){
        if(eventZones[i]!=s.zone||bit(ch.seen,i))continue;
        auto e=eventAt(i);
        if(ready(e)){beginScene(i,e.pc);return true;}
    }
    return false;
}
constexpr Place homes[]={{4,10,20},{21,7,18},{4,17,14},{16,3,13},{12,15,16},{27,5,6},{25,7,18},{21,10,16},{21,13,16},{15,11,18},
    {25,3,17},{20,8,15},{13,9,16},{23,6,18},{29,6,6},{24,7,8},{31,3,3},{13,12,14},{12,5,15},{22,8,7},{22,14,7},{4,4,17},
    {12,8,18},{23,10,18},{34,1,2},{32,11,16},{23,4,17},{14,5,4},{28,9,18}};
constexpr Place routes[]={{3,40,59},{3,58,65},{3,37,59},{16,3,13},{7,20,25},{5,40,11},{15,14,20},{3,50,64},{3,55,66},{15,11,18},
    {3,31,60},{20,8,15},{6,75,12},{3,50,59},{6,96,24},{3,44,61},{7,29,10},{13,12,14},{7,13,28},{2,14,23},{3,47,63},{4,4,17},
    {12,8,18},{3,25,57},{7,49,10},{15,8,20},{3,42,63},{5,32,35},{28,9,18}};
constexpr int vx[]={0,1,0,-1},vy[]={1,0,-1,0};
int frontX(){return s.x+vx[s.dir];}
int frontY(){return s.y+vy[s.dir];}
int turn(int x,int y){return x?x>0?1:3:y>0?0:2;}
bool outside(){return s.zone==0||s.zone==2||s.zone==3||(s.zone>=5&&s.zone<=7)||s.zone==17||s.zone==19||s.zone==33||s.zone==41||s.zone==42||s.zone==45||s.zone==48||s.zone==54||s.zone==62||s.zone==63;}
void soundtrack(){
    music(!outside()?37:s.time>=1200?38:island()?34:season()==0&&date()%3?39+date()%2:33+season());
}
struct Node{int x,y;};
Node nearest(int x,int y){
    for(int r=0;r<32;r++)for(int j=-r;j<=r;j++)for(int k=-1;k<=1;k+=2){
        int a=x+j,b=y+k*(r-mag(j));
        if(tile(a,b)&0x6000)return {a,b};
    }
    return {s.x,s.y};
}
struct Thing{u8 x,y,id,hp;};
Thing field[256],monsters[8],locals[people+16];
int numField,numMob,numLocal,rocks,ladderX,ladderY;
int till(int x,int y){return s.zone==0?y*80+x:s.zone==37?6000+y*20+x:s.zone==48&&x>=72&&x<96&&y>=44&&y<63?6600+(y-44)*24+x-72:-1;}
Plot* findPlot(int loc){
    for(auto& p:s.plots)if(p.pos()==loc)return &p;
    return nullptr;
}
int mature(int c){return crops[c].phase[crops[c].count-1];}
int seedID(){return ch.seed?136+2*ch.seed:31+s.seed;}
int maturity(const Plot& p){return ch.plant[&p-s.plots]?ch.plant[&p-s.plots]==1?10:14:mature(p.crop());}
int phase(const Plot& p){
    auto& c=crops[p.crop()];int j=0;
    while(j<c.count&&p.days()>=c.phase[j])j++;
    return j;
}
void gain(int k,int n=1){s.skill[k]=min(250,s.skill[k]+n);}
void add(int i,int n=1){bag(i)=min(255,bag(i)+n);say(items[i].name);}
Thing* thing(int x,int y){
    for(int i=0;i<numField;i++)if(field[i].hp&&field[i].x==x&&field[i].y==y)return field+i;
    return nullptr;
}
int forageBase(){
    constexpr int places[]={0,2,3,5,6,7,17,18,19,33};
    for(int i=0;i<10;i++)if(s.zone==places[i])return i;
    return -1;
}
void scatter(){
    numField=numMob=rocks=0;ladderX=-1;
    rng=5971+s.zone*983;
    if(island()){islandScatter();return;}
    if(s.event==1){
        if(!season())for(int k=0;k<200&&numField<16;k++){
            int x=17+roll(24),y=51+roll(24);
            if(!(tile(x,y)&0x6000)||thing(x,y))continue;
            field[numField++]={u8(x),u8(y),Egg,1};
        }
        for(int j=0;j<numField;j++)if(s.eggs>>j&1)field[j].hp=0;
        return;
    }
    if(!s.zone){
        for(int k=0;k<2000&&numField<256;k++){
            int x=5+roll(68),y=13+roll(44);
            if((x>=58&&y<=24)||(x>=39&&x<=43)||y==17||!(tile(x,y)&0x4000)||thing(x,y))continue;
            int id=roll(9);id=id>2?(id==3?3:roll(3)):id;
            field[numField++]={u8(x),u8(y),u8(id),u8(id==3?7:1)};
        }
        for(int j=0;j<numField;j++)if(s.removed[j/8]>>(j%8)&1)field[j].hp=0;
    }else if(s.zone==9){
        rng+=s.day*127+s.level*47;
        for(int k=0;k<900&&numField<min(120,area.w*area.h/9);k++){
            int x=roll(area.w),y=roll(area.h);
            if(!(tile(x,y)&0x6000)||mag(x-area.x)+mag(y-area.y)<3||thing(x,y))continue;
            int id=roll(16);
            if(numMob<min(8,1+s.level/8)&&k%3==0)monsters[numMob++]={u8(x),u8(y),0,u8(2+s.level/30)};
            else field[numField++]={u8(x),u8(y),u8(id<5?4+(s.level-1)/40:id==5?7:1),u8(1+(id<6))};
        }
        if(s.level%10==0||numField==0){ladderX=area.x+1;ladderY=area.y;}
    }else if(forageBase()>=0){
        rng+=s.day*123;
        for(int k=0;k<500&&numField<8;k++){
            int x=roll(area.w),y=roll(area.h);
            if(!(tile(x,y)&0x6000)||thing(x,y))continue;
            int id=s.zone==5&&numField<3?107:s.zone==18?85:season()?80+season()*2+roll(2):78+roll(4);
            field[numField++]={u8(x),u8(y),u8(id),1};
        }
        for(int j=0;j<numField;j++)if(s.foraged[forageBase()]>>j&1)field[j].hp=0;
    }
}
void villagersHere(){
    numLocal=0;
    auto npc=[](int id,int z,int x,int y){
        if(z!=s.zone||s.event==1)return;
        auto p=nearest(x,y);locals[numLocal++]={u8(p.x),u8(p.y),u8(id),1};
    };
    if(year()>=2||ch.birdie)npc(31,23,8,17);
    npc(35,58,31,16);npc(34,8,43,6);npc(39,64,5,6);npc(37,26,4,10);
    if(seen(6497428))npc(29,57,3,6);else npc(29,43,5,7);
    npc(44,43,7,6);npc(32,48,18,59);npc(33,53,7,4);npc(33,66,8,9);
    if(has(Lab))npc(40,46,6,6);
    if(ch.witch<4)npc(42,60,20,25);
    npc(43,50,5,5);npc(44,41,9,12);npc(44,48,76,41);npc(44,41,22,18);
    if(has(Resort)&&s.time<1080)for(int j=0;j<4;j++)npc((s.day+j*5)%29,41,12+j*5,25);
    for(int j=0;j<people;j++){
        auto p=(s.time>=540&&s.time<1080&&!rain()?routes:homes)[j];
        if(married(j)&&s.time<540)p={1,5,6};
        if(s.event==1){
            auto t=guests[season()*people+j];if(!t[0])continue;
            p={s.zone,t[0],t[1]};
        }
        if(p.z!=s.zone)continue;
        Node n=nearest(p.x,p.y);
        locals[numLocal++]={u8(n.x),u8(n.y),u8(j),1};
    }
}
void load(int zone,int x,int y){
    if(zone==10&&s.bundles==63)zone=11;
    s.zone=zone;
    int id=zone<40?zone:zone+43,variant=zone<40?season():zone==40?ch.boat==7:zone==41?has(Resort):zone==48?has(House):0;
    if(s.event==1)id=79+season();
    if(zone==9){
        int f=(s.level-1)%40+1;
        if(f>1)id=38+f;
        variant=(s.level-1)/40;
    }
    area=areas[4*id+variant];
    int size=2*area.w*area.h;
    if(!readAt(world,512*area.pos,grid,size)){failed=true;memset(grid,0,sizeof grid);}
    base=area.pos+(size+511)/512;
    if(volcano())for(int i=0;i<ch.count;i++)grid[ch.cooled[i]]=(grid[ch.cooled[i]]&8191)|0x2000;
    memset(tags,0,sizeof tags);memset(stamp,0,sizeof stamp);
    if(zone==0){
        for(int j=0;j<3;j++){
            int left[]={49,39,25},bottom[]={11,11,15},width[]={6,7,7};
            if(j<2&&!(s.owned>>j&1))continue;
            for(int yy=bottom[j]-2;yy<=bottom[j];yy++)for(int xx=left[j];xx<left[j]+width[j];xx++)grid[yy*80+xx]&=8191;
        }
    }
    if(x<0){x=area.x;y=area.y;}
    Node p=nearest(x,y);s.x=p.x;s.y=p.y;
    scatter();villagersHere();soundtrack();
    step=swing=fatigue=0;walking=false;enter(Play);say(s.event==1?holidays[season()]:zones[zone]);
}
bool pass(int x,int y){return tile(x,y)&0x6000;}
void leaveEvent(){
    s.event=2;s.time=1320;s.dir=0;load(0,64,16);
}
bool warp(int x,int y,bool action){
    for(int j=0;j<area.count;j++){
        auto& g=gates[j+area.first];
        if(x!=g.x||y!=g.y||(!action&&g.door&&pass(x,y)))continue;
        if(s.event==1){if(!g.door)leaveEvent();return true;}
        if(holiday()&&!s.event&&s.time>=540&&s.time<900&&g.zone==(season()==1?5:3)){
            s.event=1;load(g.zone,season()==1?38:14,season()==1?4:54);enter(Festival);return true;
        }
        if((g.zone==37&&!restored())||((g.zone==38||g.zone==39)&&!(s.owned&(1<<(g.zone-38)))))return false;
        if(gateStory(g.zone,g.x2,g.y2))return true;
        s.dir=g.door?2:0;load(g.zone,g.x2,g.y2);sound(0);progress();trigger();return true;
    }
    return false;
}
void newGame(){
    u32 seq=s.seq;int style=s.style,volume=s.volume,fx=s.fx;
    s={};ch={};s.seq=seq;s.style=style;s.volume=volume;s.fx=fx;
    s.money=500;s.energy=270;s.hp=100;s.water=40;s.day=1;s.time=360;
    s.inventory[31]=15;s.level=1;s.inventory[97]=1;
    s.request=0;clockTime=0;load(0,64,16);
}
void morning(){
    bool hut=s.zone==49;ch.skull=ch.count=0;
    s.money+=s.shipped;s.shipped=0;s.day++;s.time=360;s.hp=maxHealth();s.energy=270;
    s.event=s.won=s.eggs=s.delivered=0;clockTime=0;
    constexpr int errands[][4]={{0,3,78,79},{8,10,82,83},{17,19,84,85},{30,73,86,87}};
    s.request=errands[season()][(s.day+year())%4];
    s.given=s.talked=0;s.produce=s.animals;memset(s.foraged,0,sizeof s.foraged);
    int sprinkler=8*s.sprinklers;
    for(auto& p:s.plots)if(p.pos()){
        int c=p.crop(),days=p.days();bool glass=p.pos()>=6000;
        if(c>=0&&!glass&&!(crops[c].season>>season()&1)){p={};continue;}
        bool autoWater=sprinkler>0&&c>=0;
        if(autoWater)sprinkler--;
        if(c>=0&&(p.wet()||autoWater))days=min(maturity(p),days+1);
        p.set(p.pos(),c,days,((!glass||p.pos()>=6600)&&rain())||autoWater);
    }
    s.dir=0;load(hut?49:1,hut?18:7,hut?11:7);progress();save();say(holiday()?holidays[season()]:"ИГРА СОХРАНЕНА");
    if(ch.spouse&&!seen(80027)&&s.day>=ch.married&&!holiday()){
        load(3,27,63);s.dir=1;numLocal=0;scene(80027);
    }else if(year()>=3&&!seen(558291))scene(558291);
}
void passOut(){
    s.money-=min<u32>(1000,s.money/10);
    if(!s.hp)scene(island()?80025:ch.skull?80023:s.zone==9?80026:80024);
    else{enter(Report);say("ВЫ ПОТЕРЯЛИ СОЗНАНИЕ");}
}
void mine(int level){
    s.level=level;if(!ch.skull)s.deep=max(int(s.deep),level);
    else ch.skullBest=max(int(ch.skullBest),level);
    load(9,-1,-1);s.tool=Pick;
    if(level%10==0&&!(s.owned&4)){s.owned|=4;s.tool=Sword;say("ПОЛУЧЕН МЕЧ");}
}
void startShop(int shop);
void inventory(Mode m);
float bite,fishPos,hook,speed,progressFish,fishTarget;
int catchID;
int eggCount(){
    int n=0;
    for(int bits=s.eggs;bits;bits&=bits-1)n++;
    return n;
}
void eventPrize(){
    if(s.won)return;
    s.won=1;s.money+=500;sound(1);
    for(int i=0;i<people;i++)bond(i)=min(married(i)?140:100,bond(i)+2);
    say("ПРАЗДНИК УДАЛСЯ! +500 G");
}
void fish(){
    enter(Fishing);bite=1+roll(30)*.1f;fishPos=hook=50;speed=0;progressFish=.28f;fishTarget=35+roll(30);
    catchID=Fish+(s.zone==5?roll(3):3+roll(5));
    if(s.zone==5&&roll(3)==0)catchID=108+3*roll(2);
    if(s.zone==6&&roll(3)==0)catchID=117;
    if(s.zone==63)catchID=135;
    if(island())catchID=roll(2)?116:75;
    sound(8);
}
bool interact(){
    int z=s.zone,x=frontX(),y=frontY();
    if(warp(x,y,true))return true;
    if(s.event!=1&&adventure(x,y))return true;
    if(!z){
        if(distance(71,16)<=2||distance(72,16)<=2){inventory(Ship);return true;}
        if(distance(68,16)<=1){book(2);return true;}
        if(distance(64,14)<=2){load(1,3,10);trigger();return true;}
    }
    if(z==1&&distance(8,7)<=3){enter(Sleep,1);return true;}
    if(z==8){
        if(distance(17,3)<3){enter(Lift);return true;}
        if(distance(23,9)<3||distance(67,9)<3){mine(1);return true;}
    }
    if(z==9){
        if(ladderX>=0&&distance(ladderX,ladderY)<2){
            if(ch.skull&&s.level==100){if(!done(30))scene(80019);else{ch.skull=0;load(65,7,7);}}
            else if(s.level==120){load(8,22,10);say("ДНО ШАХТЫ");}else mine(s.level+1);
            return true;
        }
        if(distance(area.x,area.y)<=1){load(ch.skull?65:8,ch.skull?7:22,ch.skull?7:10);ch.skull=0;return true;}
    }
    if(z==10||z==11){
        if(!restored()&&!seen(611439))say("ВСТРЕТЬТЕ ЛЬЮИСА В ГОРОДЕ. G - ЦЕЛИ");
        else if(!restored()&&!seen(80008))scene(80008);
        else if(!restored()&&!seen(112))say("ЗАГЛЯНИТЕ В БАШНЮ ВОЛШЕБНИКА");
        else enter(Bundle);
        return true;
    }
    if(z==38||z==39){
        int mask=1<<(z-38);
        if(s.produce&mask){s.produce^=mask;add(z==38?Egg:Milk);sound(4);}
        else say(s.animals&mask?"ЗАХОДИТЕ ЗАВТРА":"КУПИТЕ ЖИВОТНОЕ НА РАНЧО");
        return true;
    }
    for(auto shop:{Place{4,5,18},Place{12,8,19},Place{13,12,15},Place{14,5,5},Place{15,11,19},Place{16,3,14},Place{32,13,25}}){
        if(shop.z==z&&distance(shop.x,shop.y)<=3){startShop(z);return true;}
    }
    if(z==36){s.energy=270;s.hp=maxHealth();say("СИЛЫ ВОССТАНОВЛЕНЫ");return true;}
    Thing* t=thing(x,y);
    if(!t||t->id<78)t=thing(s.x,s.y);
    if(t&&t->id>=78){
        if(s.event==1){
            s.eggs|=1<<(t-field);t->hp=0;sound(4);say("ЯЙЦО НАЙДЕНО");
            if(eggCount()==5)eventPrize();
            return true;
        }
        add(t->id);s.foraged[forageBase()]|=1<<(t-field);t->hp=0;gain(2);sound(4);return true;
    }
    int closest=-1,best=3;
    for(int j=0;j<numLocal;j++){
        int d=distance(locals[j].x,locals[j].y);
        if(locals[j].x==x&&locals[j].y==y)d=-1;
        if(d<best){best=d;closest=j;}
    }
    if(closest>=0){
        person=locals[closest].id;
        if(person>=29){say(actor(person));return true;}
        ch.met|=1u<<person;enter(Dialog);
        if(!(s.talked>>person&1)){
            s.talked|=1u<<person;bond(person)=min(married(person)?140:100,bond(person)+1);
        }
        sound(0);return true;
    }
    return false;
}
void useTool(){
    int x=frontX(),y=frontY(),loc=till(x,y);
    if(swing>0)return;
    swing=.25f;
    Plot* p=loc>0?findPlot(loc):nullptr;
    int c=p?p->crop():-1;
    if(c>=0&&p->days()>=maturity(*p)){
        int qty=c==10?3:c==22?2:1;
        if(roll(100)<s.skill[0]/10)qty++;
        auto& trop=ch.plant[p-s.plots];int fruit=trop?trop==1?129:139:c;
        if(bag(fruit)+qty>255){say("РЮКЗАК ПОЛОН");return;}
        add(fruit,qty);s.harvest+=qty;gain(0);sound(4);if(!fruit)complete(6);
        if(s.zone==48&&ch.harvest<5){ch.harvest++;nut(1);}
        int reg=trop?trop==2?7:0:crops[c].reg;p->set(loc,reg?c:-1,reg?maturity(*p)-reg:0,p->wet());
        if(!reg)trop=0;
        return;
    }
    if(s.tool==Sword){
        sound(11);
        for(int i=0;i<numMob;i++){
            auto& m=monsters[i];if(!m.hp||distance(m.x,m.y)>2)continue;
            m.hp=max(0,m.hp-1-s.upgrade-2*int(has(Forge)));
            if(!m.hp){add(volcano()?126:95);s.kills++;gain(4);sound(1);if(volcano()&&roll(3)==0)add(127);}
        }
        return;
    }
    if(s.energy<2&&s.tool!=Seeds&&s.tool!=Scythe){say("НУЖЕН ОТДЫХ");return;}
    if(volcano()&&s.tool==Can&&(tile(x,y)&0x8000)){
        if(!s.water||ch.count>=40){say("R К ПОДНОЖИЮ ВУЛКАНА");return;}
        int i=y*64+x;ch.cooled[ch.count++]=i;grid[i]=(grid[i]&8191)|0x2000;s.water--;sound(8);return;
    }
    if(!volcano()&&(s.tool==Rod||s.tool==Can)){
        for(int d=1;d<=(s.tool==Rod?5:2);d++)if(tile(s.x+vx[s.dir]*d,s.y+vy[s.dir]*d)&0x8000){
            if(s.tool==Rod){s.energy-=2;fish();}
            else{s.water=40;say("ЛЕЙКА НАПОЛНЕНА");sound(8);}return;
        }
    }
    Thing* t=thing(x,y);
    if(t&&t->id<78){
        int tool=t->id==0||t->id==3?Axe:t->id==2?Scythe:Pick;
        if(s.tool!=tool){say(tools[tool]);return;}
        if(tool!=Scythe)s.energy-=2;
        sound(tool==Axe?9:12);
        t->hp=max(0,t->hp-1-s.upgrade);
        if(!t->hp){
            if(!s.zone)s.removed[(t-field)/8]|=1<<((t-field)%8);
            gain(tool==Pick?1:2);
            int amount=t->id==3?14:1+roll(3);
            if(roll(100)<s.skill[tool==Pick?1:2]/10)amount++;
            add(t->id==3||!t->id?Wood:t->id==2?Fiber:t->id==7?Diamond:t->id>=4?Copper+t->id-4:Stone,amount);
            if(s.zone==9){
                if(!roll(4))add(Coal);
                if(!roll(7))add(134);
                if(!roll(10))add(109);
                if(s.level>40&&!roll(8))add(121);
                if(s.level>80&&!roll(6))add(110);
                if((ch.skull||s.level>100)&&!roll(6))add(105);
                if(ch.skull&&!roll(22))add(137);
                if(ladderX<0&&++rocks>=min(5,numField)){ladderX=x;ladderY=y;say("ОТКРЫТ СПУСК");}
            }
        }
        return;
    }
    if(loc<=0||!(tile(x,y)&0x4000)){say(s.tool==Rod?"ЗАБРОСЬТЕ В ВОДУ":"ЗДЕСЬ НЕЛЬЗЯ");return;}
    if(s.tool==Hoe&&!p){
        p=findPlot(0);if(!p){say("МАКСИМУМ 80 ГРЯДОК");return;}
        p->set(loc,-1,0,s.zone==0&&rain());s.energy-=2;sound(2);
    }else if(s.tool==Can&&p){
        if(!s.water){say("НАБЕРИТЕ ВОДУ В ПРУДУ");return;}
        if(!p->wet()){s.water--;s.energy-=2;p->set(loc,c,p->days(),true);sound(8);}
    }else if(s.tool==Seeds&&p&&c<0){
        if(!bag(seedID())){say("НЕТ СЕМЯН");return;}
        if(ch.seed&&s.zone!=48&&s.zone!=37){say("САЖАЙТЕ НА ОСТРОВЕ ИЛИ В ТЕПЛИЦЕ");return;}
        if(s.zone==0&&!(crops[s.seed].season>>season()&1)){say("НЕ СЕЗОН");return;}
        bag(seedID())--;ch.plant[p-s.plots]=ch.seed;p->set(loc,ch.seed?28:s.seed,0,p->wet());sound(3);
    }else if(s.tool==Pick&&p){ch.plant[p-s.plots]=0;*p={};sound(2);s.energy-=2;}
    else say(p?"ГРЯДКА ЗАНЯТА":"СНАЧАЛА МОТЫГА");
}
constexpr const char* choices[]={"ВЕРНУТЬСЯ","СОХРАНИТЬ","КАРТА","ЗАДАНИЯ","РЕМЕСЛО","ЖИТЕЛИ","УПРАВЛЕНИЕ","МУЗЫКА","ЗВУКИ","В МЕНЮ"};
constexpr const char* projects[]={"КУРЯТНИК","ХЛЕВ","КУРИЦА","КОРОВА","УЛУЧШЕНИЕ ИНСТРУМЕНТОВ","УЛУЧШЕНИЕ УДОЧКИ"};
struct Trade{int id,cost;};
Trade list[N+8];int total;
void row(int i,int cost){list[total++]={i,cost};}
void inventory(Mode m){
    total=0;
    for(int j=0;j<N;j++)if(bag(j))row(j,items[j].price);
    if(!total){say("РЮКЗАК ПУСТ");return;}
    enter(m);
}
void startShop(int shop){
    storeID=shop;total=0;
    if(shop==4||shop==32){
        for(int j=0;j<31;j++)if(crops[j].season>>season()&1)row(j+31,crops[j].cost*(shop==4?4:5)/4);
    }else if(shop==12){row(N,4000);row(N+1,6000);row(Wood,10);row(Stone,20);row(103,60);}
    else if(shop==13){row(N+2,800);row(N+3,1500);}
    else if(shop==14){row(N+5,1800);}
    else if(shop==15){row(97,120);row(98,550);row(100,300);row(106,400);row(113,200);row(119,500);row(101,350);row(102,600);row(112,200);row(115,2000);}
    else if(shop==16){row(N+4,2000*(1+s.upgrade));row(Copper,75);row(Copper+1,150);row(Copper+2,400);row(Coal,150);row(104,1000);if(s.deep>=100)row(105,2000);row(109,250);}
    else if(shop==58){row(122,1000);row(110,200);row(121,200);row(120,2500);}
    else if(shop==64){row(118,200);row(46,400);row(54,50);row(35,50);row(43,20);row(39,80);row(123,250);}
    else if(shop==45){row(128,300);row(138,100);row(140,200);row(35,50);row(43,20);row(39,80);row(118,200);row(145,500);}
    enter(Store);
}
void trade(){
    auto [id,cost]=list[menu];
    if(page==Store){
        if(id>=N){
            int j=id-N;
            if((j<2&&(s.owned>>j&1))||(j>=2&&j<4&&(s.animals>>(j-2)&1))||(j==4&&s.upgrade==3)||(j==5&&(s.owned&8))){say("УЖЕ КУПЛЕНО");return;}
            if(j>=2&&j<4&&!(s.owned>>(j-2)&1)){say(projects[j-2]);return;}
            if(s.money<unsigned(cost)){say("НЕ ХВАТАЕТ ДЕНЕГ");return;}
            if(j<2){
                if(s.inventory[Wood]<100||s.inventory[Stone]<50){say("НУЖНО 100 ДЕРЕВА И 50 КАМНЯ");return;}
                s.inventory[Wood]-=100;s.inventory[Stone]-=50;s.owned|=1<<j;
            }else if(j<4)s.animals|=1<<(j-2);
            else if(j==4){
                if(s.inventory[Bar+s.upgrade]<5){say("НУЖНО 5 СЛИТКОВ");return;}
                s.inventory[Bar+s.upgrade]-=5;s.upgrade++;list[menu].cost+=2000;
            }else s.owned|=8;
            say("ГОТОВО");
        }else{
            if(bag(id)==255||s.money<unsigned(cost)){say("НЕТ МЕСТА ИЛИ ДЕНЕГ");return;}
            add(id);if(id>=31&&id<62){s.seed=id-31;ch.seed=0;}else if(id==138||id==140)ch.seed=(id-136)/2;
        }
        s.money-=cost;sound(1);return;
    }
    if(!bag(id))return;
    if(page==Ship){bag(id)--;s.shipped+=cost;sound(1);return;}
    if(page==Gift){
        if(s.given>>person&1){say("УЖЕ БЫЛ ПОДАРОК");return;}
        s.given|=1u<<person;bag(id)--;bond(person)=min(married(person)?140:100,bond(person)+(cost>99?5:2));complete(25);
        enter(Play);say("СПАСИБО ЗА ПОДАРОК!");sound(4);
        if(s.event==1&&season()==3&&id==97)eventPrize();
        return;
    }
    if(id>=31&&id<62){s.seed=id-31;ch.seed=0;s.tool=Seeds;enter(Play);say(items[id].name);}
    else if(id==138||id==140){ch.seed=(id-136)/2;s.tool=Seeds;enter(Play);say(items[id].name);}
    else if(id<31||(id>=70&&id<=91)||(id>=97&&id<=100)){
        s.inventory[id]--;int v=id>=97?90:28;s.energy=min(270,s.energy+v);s.hp=min(maxHealth(),s.hp+v/2);sound(10);say("СИЛЫ ВОССТАНОВЛЕНЫ");
    }else say("МАТЕРИАЛ ДЛЯ РЕМЕСЛА");
}
struct Recipe{int out,a,n,b,m;};
constexpr Recipe recipes[]={{92,65,5,68,1},{93,66,5,68,1},{94,67,5,68,1},{-1,92,1,93,1},{90,88,1,0,0},{91,89,1,0,0},{99,88,1,0,0},{68,62,10,0,0}};
constexpr const char* sets[]={"ВЕСЕННИЙ УРОЖАЙ","ЛЕТНИЙ УРОЖАЙ","ОСЕННИЙ УРОЖАЙ","РЫБАЛКА","МАСТЕРСКАЯ","ЖИВОТНОВОДСТВО"};
constexpr int needs[][3]={{0,2,3},{8,9,10},{17,19,21},{70,73,74},{92,93,94},{88,89,90}};
void craft(){
    auto [out,a,n,b,m]=recipes[menu];
    if(s.inventory[a]<n||s.inventory[b]<m){say("НЕ ХВАТАЕТ МАТЕРИАЛОВ");return;}
    if((out<0&&s.sprinklers>=10)||(out>=0&&s.inventory[out]==255)){say("НЕТ МЕСТА");return;}
    s.inventory[a]-=n;s.inventory[b]-=m;
    if(out<0){s.sprinklers++;say("АВТОПОЛИВ ЕЩЕ 8 ГРЯДОК");}
    else add(out);
    sound(12);
}
void donate(){
    if(s.bundles>>menu&1)return;
    for(int id:needs[menu])if(!s.inventory[id]){say("СОБЕРИТЕ ВЕСЬ НАБОР");return;}
    for(int id:needs[menu])s.inventory[id]--;
    s.bundles|=1<<menu;s.money+=500;sound(1);say("НАБОР СОБРАН! +500");
    if(s.bundles==63){load(11,32,22);enter(Victory);save();}
}
void update(unsigned t,unsigned keys,float dt){
    swing-=dt;step-=dt;fatigue-=dt;
    if(t&(Pause|SaveGame)){enter(PauseMenu);return;}
    if(t&Map){inventory(Bag);return;}
    if(t&CameraKey){enter(MapView);return;}
    if(t&Duck){enter(Make);return;}
    if(t&TimeKey){enter(s.event==1?Festival:Journal);return;}
    if(t&Collect){save();say("ИГРА СОХРАНЕНА");return;}
    if(t&NextWeapon){book();return;}
    if(t&Reset&&s.zone==9){if(ch.skull){ch.skull=0;load(65,7,7);}else load(8,22,10);return;}
    if(t&Reset&&island()){ch.count=0;if(volcano()||s.zone==56)load(45,40,23);else load(41,21,39);return;}
    if(t&Reset&&s.event==1){leaveEvent();return;}
    if(hotkey>=0||t&(PrevWeapon|Action)){
        s.tool=hotkey>=0?hotkey:wrap(s.tool+axis(t,PrevWeapon,Action),8);
        say(s.tool==Seeds?items[seedID()].name:tools[s.tool]);sound(11);
    }
    if(t&Use&&s.tool==Seeds){
        for(int j=1;j<=33;j++){int k=((ch.seed?30+ch.seed:s.seed)+j)%33;if(bag(k<31?31+k:136+2*(k-30))){ch.seed=k>=31?k-30:0;if(k<31)s.seed=k;break;}}
        say(items[seedID()].name);
    }
    int x=dx(keys),y=x?0:dy(keys);
    if(step<=0){
        walking=false;
        if(x||y){
            s.dir=turn(x,y);
            if(keys&Jump){x=0;y=0;}
            int a=s.x+x,b=s.y+y;
            if((x||y)&&warp(a,b,false))return;
            auto obj=thing(a,b);
            if((x||y)&&pass(a,b)&&(!obj||obj->id>=78)){
                s.x=a;s.y=b;step=.145f;walking=true;
            }
        }
    }
    if((t&Start)&&!interact())useTool();
    else if((t&Hand)||((keys&Hand)&&swing<-.08f&&s.tool!=Pick))useTool();
    if(page!=Play)return;
    if(s.event!=1)clockTime+=dt;
    if(clockTime>=7){
        clockTime-=7;s.time+=10;
        if(s.time>=1560){passOut();return;}
        if(s.time==540||s.time==1080)villagersHere();
        if(s.time==1200)soundtrack();
    }
    if((s.zone==9||volcano())&&fatigue<=0){
        fatigue=.82f;
        for(int j=0;j<numMob;j++){
            auto& m=monsters[j];if(!m.hp||distance(m.x,m.y)>8)continue;
            if(distance(m.x,m.y)<=1){s.hp=max(0,s.hp-5-s.level/20+s.skill[4]/75);sound(12);if(!s.hp){passOut();return;}}
            else{
                int a=int(s.x)-m.x,b=int(s.y)-m.y;
                int dir=mag(a)>mag(b)?turn(a,0):turn(0,b);
                if(pass(m.x+vx[dir],m.y+vy[dir])){m.x+=vx[dir];m.y+=vy[dir];}
            }
        }
    }
}
void rod(unsigned keys,float dt){
    if((bite-=dt)>0)return;
    if(bite>=-dt)sound(6);
    speed=clamp(speed+((keys&OK)?-182:138)*dt,-88.f,88.f);
    hook=clamp(hook+speed*dt,0.f,100.f);
    if(hook==0||hook==100)speed*=.3f;
    if(mag(int(fishTarget-fishPos))<2)fishTarget=8+roll(84);
    fishPos+=clamp(fishTarget-fishPos,-20*dt,20*dt);
    int radius=15+int(bool(s.owned&8))*5+s.skill[3]/40;
    progressFish+=dt*(mag(int(fishPos-hook))<radius?.23f:-.12f);
    if(progressFish>=1){enter(Play);add(catchID);s.fish++;gain(3,3);sound(7);
        if(island()&&ch.fish<5){ch.fish++;nut(1);}
        if(s.zone==63&&++ch.islandFish>=3)complete(131);
    }
    else if(progressFish<0){enter(Play);say("СОРВАЛАСЬ");}
}
void titleScreen(){
    restore();background();music(32);enter(Title,hasSave?1:0);
}
void controls(unsigned t,unsigned keys,float dt){
    int x=dx(t),y=dy(t),v=x?x:y;
    bool ok=t&OK,back=t&(Pause|SaveGame);
    if(page==Splash){if(age>1.45f||ok)titleScreen();return;}
    if(page==Title){
        if(v){menu=wrap(menu+v,3);sound(0);}
        if(back)menu=2;
        if(ok){
            if(menu==0)enter(hasSave?Replace:Create,hasSave?1:0);
            else if(menu==1){
                if(hasSave)load(s.zone,s.x,s.y);else say("НЕТ СОХРАНЕНИЯ");
            }else{
#ifdef __XTENSA__
                software_reset();
#else
                titleScreen();
#endif
            }
        }
        return;
    }
    if(page==Replace||page==Sleep){
        if(v)menu^=1;
        if(back||(ok&&menu)){if(page==Replace)titleScreen();else enter(Play);}
        else if(ok)enter(page==Sleep?Report:Create);
        return;
    }
    if(page==Create||page==Letter){
        if(back)titleScreen();
        else if(page==Create){
            if(v){s.style=wrap(s.style+v,6);sound(0);}
            if(ok)enter(Letter);
        }else if(ok){newGame();scene(80005);}
        return;
    }
    if(page==Report){if(ok)morning();return;}
    if(page>=Scene){storyControls(t,x,y);return;}
    if(back||(page==Bag&&(t&Map))||(page==MapView&&(t&CameraKey))){
        enter(Play);return;
    }
    if(page==Fishing){rod(keys,dt);return;}
    if(page==PauseMenu){
        menu=wrap(menu+y,10);
        if(menu==7||menu==8){
            auto& a=menu==7?s.volume:s.fx;
            if(x||ok)a=wrap(a+(x?x:1),6);
        }else if(ok){
            if(!menu)enter(Play);
            else if(menu==1){save();enter(Play);say("ИГРА СОХРАНЕНА");}
            else if(menu==9){save();if(!failed)titleScreen();}
            else{constexpr Mode modes[]={MapView,Journal,Make,Friends,Help};enter(modes[menu-2]);}
        }
    }else if(page==Bag||page==Ship||page==Gift||page==Store){
        menu=wrap(menu+y+5*x,total);
        if(ok)trade();
        else if(page==Ship&&t&Use){
            int id=list[menu].id;s.shipped+=bag(id)*items[id].price;bag(id)=0;sound(1);
        }
    }else if(page==Make){menu=wrap(menu+v,8);if(ok)craft();}
    else if(page==Bundle){menu=wrap(menu+v,6);if(ok)donate();}
    else if(page==Friends){menu=wrap(menu+y+5*x,people);}
    else if(page==Dialog){if(t&Use)inventory(Gift);else if(t&NextWeapon)project(18);else if(ok)enter(Play);}
    else if(page==Lift){menu=wrap(menu+v,s.deep/5+1);if(ok){if(menu)mine(menu*5);else enter(Play);}}
    else if(page==Journal){
        if(t&NextWeapon){book();return;}
        if(v)menu=wrap(menu+v,3);
        if(t&Use&&menu==1&&!s.delivered){
            if(!s.inventory[s.request]){say("НУЖНО ПРИНЕСТИ ПРЕДМЕТ");return;}
            s.delivered=1;s.inventory[s.request]--;s.money+=items[s.request].price*3;sound(1);
        }
        if(ok)enter(Play);
    }
    else if(page==Festival){
        if(ok)enter(Play);
        else if((t&Use)&&!s.won&&(season()==1||season()==2)){
            int id=season()==1?8:19;
            if(!s.inventory[id]){say("НЕТ ПРЕДМЕТА");return;}
            s.inventory[id]--;eventPrize();
        }
    }
    else if(page==Help){if(v)menu^=1;if(ok)enter(Play);}
    else if(page==MapView){if(v)menu^=1;if(ok)enter(Play);}
    else if(ok)enter(Play);
}
void box(int x,int y,int w,int h,u16 c=cream){
    fill(x+1,y+2,w,h,edge);fill(x,y,w,h,brown);
    fill(x+1,y+1,w-2,h-2,honey);border(x+2,y+2,w-4,h-4,0xfded);
    fill(x+3,y+3,w-6,h-6,c);
}
void caption(const char* t){box(6,4,228,20);center(11,t,edge);}
void footer(const char* t){box(6,113,228,19);center(119,t,brown);}
void line(int x,int y,int w,const char* t,bool sel){
    if(sel){fill(x,y,w,12,0xff57);fill(x,y,2,12,red);text(x+4,y+2,">",red);}
    text(x+13,y+2,t,edge);
}
void digits(int x,int y,int n){
    if(n<10)text(x,y,"0",edge);
    num(x+(n<10?6:0),y,n,edge);
}
void meter(int x,int y,int w,int h,int n,int total,u16 c){
    fill(x,y,w,h,edge);int d=clamp(n,0,total)*(h-2)/total;
    fill(x+1,y+h-1-d,w-2,d,c);fill(x+1,y+h-1-d,1,d,0xffd5);
}
void label(int x,int y,const char* t,int n,u16 c=brown){text(x,y,t,c);num(x+strlen(t)*6,y,n,c);}
void sky(){
    memcpy(screen,cache.splash,sizeof screen);
    int y=page==Title?max(3,3+int(74-age*98)):3;
    mid(1,120,y+43);
    for(int j=0;j<4;j++)sprite(12,wrap(18+j*73+int(anim*(9+j)),250)-10,wrap(8+j*36+int(anim*(13+j)),140));
    if(page==Title){
        for(int j=0;j<3;j++)mid(2+2*j+(menu==j),63+57*j,menu==j?110:113);
        fill(57+57*menu,89,13,2,0xffff);
    }else if(page==Create){
        box(27,30,186,91);center(40,"НОВАЯ ФЕРМА",brown);
        for(int j=0;j<6;j++){
            if(j==s.style)box(38+28*j,53,25,40,0xff79);
            foot(20+j*16+(j==s.style?int(anim*6)%4:0),50+28*j,89);
        }
        center(103,"A/D ВНЕШНОСТЬ   ENTER НАЧАТЬ",edge);
    }else if(page==Letter){
        box(6,12,228,112);mid(19,39,57);
        const char* lines[]={"Я ОСТАВЛЯЮ ТЕБЕ ФЕРМУ","В ДОЛИНЕ СТАРДЬЮ.","ТЕПЕРЬ ОНА ТВОЯ.","","В РЮКЗАКЕ 15 СЕМЯН.","САЖАЙ И ПОЛИВАЙ ИХ","КАЖДЫЙ ДЕНЬ."};
        for(int j=0;j<7;j++)text(70,23+j*11,lines[j],edge);
        center(107,"ENTER   В ДОЛИНУ",brown);
    }
}
void hud(){
    box(177,2,60,35);text(182,7,week[(s.day-1)%7],edge);num(198,7,date(),edge);
    text(182,16,seasons[season()],brown);digits(182,26,s.time/60%24);text(194,26,":",brown);digits(200,26,s.time%60);
    if(rain()){fill(217,10,14,5,0xb6fc);for(int j=0;j<3;j++)fill(218+j*5,16,1,4,0x353c);}
    else{fill(219,8,9,13,honey);fill(217,10,13,9,honey);fill(219,10,9,9,s.time<1200?0xffe6:0x9cff);}
    box(181,37,56,15,0xff37);text(185,41,"G",red);num(194,41,s.money,edge);
    if(s.event==1){box(2,2,55,17);text(7,7,"T / R",brown);if(!season())num(41,7,eggCount(),red);}
    int yy=114;
    box(32,yy-2,166,22);
    for(int i=0;i<8;i++){
        int x=35+i*20;
        if(i==s.tool){fill(x,yy,20,18,0xffb7);border(x-1,yy-1,21,20,red);border(x,yy,19,18,red);}
        else border(x,yy,19,18,0xd3c5);
        mid(i==7?icon(seedID()):350+i,x+9,yy+9);
    }
    if(s.tool==Can||s.tool==Seeds){
        box(2,116,29,16);num(7,121,s.tool==Can?s.water:bag(seedID()),edge);
    }
    if(s.zone==9){box(2,3,33,16);num(8,8,s.level,edge);meter(219,86,7,46,s.hp,maxHealth(),red);}
    if(island()){
        box(2,2,68,19);mid(637,12,11);num(22,8,available(),edge);text(40,8,"/",brown);num(47,8,ch.total,brown);
        if(volcano()){meter(219,86,7,46,s.hp,maxHealth(),red);box(2,21,68,15);text(7,25,zones[s.zone],brown);}
    }
    meter(230,84,7,48,s.energy,270,s.energy>45?0x8764:scarlet);
}
void landscape(){
    frameNo++;
    int shift=walking?clamp(int(16*step/.145f),0,16):0;
    int px=16*s.x+8-vx[s.dir]*shift,py=16*s.y+15-vy[s.dir]*shift;
    int X=area.w<15?(area.w*16-W)/2:clamp(px-120,0,area.w*16-W);
    int Y=area.h*16<H?(area.h*16-H)/2:clamp(py-71,0,area.h*16-H);
    bool wedding=page==Scene&&sceneIndex>=0&&eventIDs[sceneIndex]==80027&&!replay;
    if(wedding)Y=py-41;
    // Keep exits and the farmer visible when near the lower edge.
    if(s.y>=area.h-2)Y+=21;
    fill(0,0,W,H,0);
    for(int y=max(0,Y/16);y<area.h&&y*16<Y+H;y++)for(int x=max(0,X/16);x<area.w&&x*16<X+W;x++){
        int id=tile(x,y);ground(id&8191,x*16-X,y*16-Y);
        if((id&0x8000)&&((x*13+y*23+int(anim*3))%12==0))fill(x*16-X+5,y*16-Y+8,5,1,0x663f);
    }
    auto place=[&](int i,int x,int y){foot(i,x*16+8-X,y*16+16-Y);};
    if(!s.zone){
        if(s.owned&1)place(582,51,11);
        if(s.owned&2)place(583,42,11);
        place(584+(s.bundles==63),28,15);
    }
    if(!s.zone||s.zone==37||s.zone==48){
        for(auto& p:s.plots)if(p.pos()&&((p.pos()>=6600?48:p.pos()>=6000?37:0)==s.zone)){
            int k=p.pos()-(s.zone==48?6600:s.zone?6000:0),w=s.zone==48?24:s.zone?20:80;
            int x=k%w+(s.zone==48?72:0),y=k/w+(s.zone==48?44:0);
            place(376+p.wet(),x,y);
            int trop=ch.plant[&p-s.plots];
            if(p.crop()>=0)place(trop?682+6*(trop-1)+min(5,p.days()*5/maturity(p)):380+6*p.crop()+phase(p),x,y);
        }
    }
    for(int i=0;i<numField;i++){
        auto& t=field[i];if(!t.hp)continue;
        int id=t.id>=78?icon(t.id):t.id==3?372+season():t.id==7?309:360+t.id-(t.id>3);
        place(id,t.x,t.y);
    }
    islandDraw(X,Y);
    if(s.zone==9){
        if(ladderX>=0)place(596,ladderX,ladderY);
        for(int i=0;i<numMob;i++)if(monsters[i].hp)place(578+int(anim*5)%4,monsters[i].x,monsters[i].y);
    }
    if(s.zone==38&&(s.animals&1))place(570+int(anim*4)%4,6,6);
    if(s.zone==39&&(s.animals&2))place(574+int(anim*3)%4,8,9);
    if(wedding){
        place(150+3*(ch.spouse-1),28,63);place(150+3*15,27,62);
        for(int i=0;i<8;i++){
            int who=(i*4+1)%29;if(who==ch.spouse-1||who==15)continue;
            place(150+3*who,22+i+(i>=4?4:0),63);
        }
        mid(14,28*16-X,63*16-Y-13+int(anim*2)%3);
    }
    for(int j=0;j<numLocal;j++){
        auto& n=locals[j];place(n.id>=29?620+n.id-29:150+3*n.id+(int(anim+j)%7==0?1:0),n.x,n.y);
        if(page==Play&&distance(n.x,n.y)<3){int x=n.x*16+8-X,y=n.y*16-27-Y;fill(x-3,y-1,8,9,cream);text(x-2,y,"!",red);}
    }
    int fx=frontX()*16-X,fy=frontY()*16-Y;
    if(!walking&&page==Play)for(int j=0;j<4;j++){
        fill(fx+12*(j&1),fy+15*(j>>1),4,1,0xffff);fill(fx+15*(j&1),fy+12*(j>>1),1,4,0xffff);
    }
    px-=X;py-=Y;
    shade(px-6,py-2,13,3);
    foot(20+16*s.style+4*s.dir+(walking?int(anim*10)%4:0),px,py);
    if(swing>0)mid(s.tool==Seeds?icon(seedID()):350+s.tool,fx+8,fy+4-int(swing*38));
    if(outside()){
        if(s.time>=1200||rain())shade(0,0,W,H);
        if(s.time>=1380)shade(0,0,W,H);
        if(rain())for(int j=0;j<47;j++)fill(wrap(j*79-int(anim*33),240),wrap(j*67+int(anim*145),135),1,4,0x9ebd);
    }
    if(page==Play)hud();
}
void mapView(){
    fill(0,0,W,H,brown);box(2,1,235,131);
    if(!menu&&island()){
        mid(636,120,60);
        int x=s.zone==48||s.zone>=49&&s.zone<=53?75:s.zone==42||s.zone==43||s.zone==44?165:120;
        foot(20+s.style*16,x,volcano()||s.zone==56?34:s.zone==45?55:88);
    }else if(!menu){
        mid(8+season(),120,66);
        constexpr Node pos[]={{90,84},{90,84},{127,81},{182,88},{171,75},{201,150},{89,122},{195,36},{229,20},{229,20},
            {175,53},{175,53},{155,39},{120,103},{198,157},{181,96},{222,95},{102,53},{92,70},{43,109}};
        Node p=s.zone<20?pos[s.zone]:s.zone>=37?pos[0]:pos[3];
        foot(20+s.style*16,18+p.x*205/300,9+p.y*123/180);
    }else{
        int d=max(1,min(4,min(216/area.w,102/area.h)));
        int x0=120-area.w*d/2,height=min(102,area.h*d);
        auto row=[&](int y){return 57-height/2+y*height/area.h;};
        for(int y=0;y<area.h;y++)for(int x=0;x<area.w;x++){
            int v=tile(x,y);fill(x0+x*d,row(y),d,d,v&32768?0x453c:v&24576?0xac88:0x32e5);
        }
        for(int j=0;j<area.count;j++){
            auto& g=gates[j+area.first];fill(x0+g.x*d-1,row(g.y)-1,3,3,0xffe0);
        }
        for(int i=0;i<65;i++){auto p=walnuts[i];if(p.z==s.zone&&!bit(ch.nuts,i))fill(x0+p.x*d-1,row(p.y)-1,3,3,0xfc21);}
        fill(x0+s.x*d-2,row(s.y)-2,5,5,red);
    }
    box(4,113,232,19);text(11,119,zones[s.zone],brown);text(135,119,menu?"A/D ДОЛИНА":"A/D ВЫХОДЫ",edge);
}
void fishingView(){
    box(156,4,47,126);fill(162,10,21,114,0x2435);
    if(bite>0){center(58,"...",cream,172);return;}
    int radius=15+int(bool(s.owned&8))*5+s.skill[3]/40;
    fill(163,17+max(0,int(hook)-radius),19,min(100,int(hook)+radius)-max(0,int(hook)-radius),0x6da5);
    mid(icon(catchID),172,17+int(fishPos));meter(189,10,8,114,int(progressFish*100),100,green);
    box(4,111,145,20);center(117,"ПРОБЕЛ   ПОДНЯТЬ",edge,76);
}
void tradeView(){
    box(4,2,231,130);
    text(11,9,page==Bag?"РЮКЗАК":page==Ship?"ЯЩИК ПРОДАЖ":page==Gift?"ПОДАРОК":zones[storeID],brown);
    label(164,9,"G ",page==Ship?s.shipped:s.money,edge);
    int start=clamp(menu-2,0,max(0,total-5));
    for(int j=start;j<min(start+5,total);j++){
        auto [id,cost]=list[j];int y=20+(j-start)*17;
        if(j==menu){fill(9,y,221,17,0xff58);border(9,y,221,17,0xcc24);}
        mid(id<N?icon(id):id-N==2?570:id-N==3?329:id-N==5?355:350,20,y+8);
        text(32,y+5,id<N?items[id].name:projects[id-N],edge);
        if(id<N)num(174,y+5,bag(id),brown);
        num(200,y+5,cost,edge);
    }
    int id=list[menu].id;
    if(page==Store&&id>=31&&id<62)label(13,116,"ДНЕЙ ДО УРОЖАЯ: ",mature(id-31));
    else center(115,page==Store?"ENTER КУПИТЬ   ESC НАЗАД":page==Ship?"ENTER 1 ШТ.   F ВСЕ   ESC НАЗАД":page==Gift?"ENTER ПОДАРИТЬ":"ENTER СЪЕСТЬ ИЛИ ВЫБРАТЬ СЕМЕНА",brown);
}
void dialogue(){
    box(3,45,233,87);box(9,51,56,56,0xef19);mid(120+person,37,79);
    center(115,villagers[person],brown,38);
    char lines[161]={};int j=s.event==1?24+season():s.friendship[person]<=1?0:1+(s.day+person)%23;
    int block=person;
    if(married(person)&&s.zone==1){
        block=29+partnerIndex(person);j=(s.time>=1080?14:0)+7*rain()+s.day%7;
    }
    readAt(dialogs,(block*28+j)*160,lines,160);
    char* at=lines;
    for(int k=0;k<6;k++){
        char* end=strchr(at,'\n');if(end)*end=0;
        text(72,54+k*9,at,edge);if(!end)break;at=end+1;
    }
    text(72,115,"F ПОДАРОК  G БРАК  ENTER",brown);
}
void pages(){
    if(page==PauseMenu){
        box(43,3,154,128);
        for(int j=0;j<10;j++)line(48,7+j*12,144,choices[j],j==menu);
        num(175,93,s.volume,edge);num(175,105,s.fx,edge);
    }else if(page==Festival){
        caption(holidays[season()]);box(6,25,228,86);
        center(39,s.won?"ПРАЗДНИК УДАЛСЯ!":challenges[season()],edge);
        center(61,!season()?"ENTER РЯДОМ С ЯЙЦОМ":season()==3?"F В ДИАЛОГЕ С ЖИТЕЛЕМ":"F ПЕРЕДАТЬ ПРЕДМЕТ",brown);
        center(86,"T ЗАДАНИЕ   R ДОМОЙ В 22:00",brown);footer("ENTER НА ПРАЗДНИК");
    }else if(page==Journal&&menu==1){
        caption("ЗАКАЗ ДНЯ");box(6,25,228,86);
        mid(240+s.request,120,43);center(57,items[s.request].name,edge);
        label(73,72,"ОПЛАТА G ",3*items[s.request].price);
        center(93,s.delivered?"ВЫПОЛНЕНО":"F ОТПРАВИТЬ",green);
        footer("A/D СТРАНИЦА   ENTER НАЗАД");
    }else if(page==Journal&&menu==2){
        caption("НАВЫКИ");box(6,25,228,86);
        const char* names[]={"ФЕРМЕРСТВО","ГОРНОЕ ДЕЛО","СОБИРАТЕЛЬСТВО","РЫБАЛКА","БОЙ"};
        for(int j=0;j<5;j++){
            text(14,32+15*j,names[j],edge);
            for(int k=0;k<10;k++)fill(112+10*k,32+15*j,8,7,k<s.skill[j]/25?green:honey);
        }
        footer("A/D СТРАНИЦА   ENTER НАЗАД");
    }else if(page==Journal){
        caption("ДНЕВНИК ФЕРМЕРА");box(6,25,228,86);
        label(15,32,"ГОД ",year());label(80,32,"ЭНЕРГИЯ ",s.energy);label(174,32,"HP ",s.hp);
        label(15,46,"СОБРАНО ",s.harvest);label(126,46,"РЫБА ",s.fish);
        label(15,60,"ЭТАЖ ",s.deep);label(126,60,"ПОБЕД ",s.kills);
        label(15,74,"АВТОПОЛИВ ",8*s.sprinklers);label(126,74,"ПРОДАЖИ ",s.shipped);
        center(94,s.bundles==63?"КЛУБ ВОССТАНОВЛЕН":"ЦЕЛЬ: 6 НАБОРОВ ДЛЯ КЛУБА",edge);
        footer(holiday()?"С 9:00 ДО 15:00 ПРАЗДНИК":"G ИСТОРИЯ   A/D ЗАКАЗ И НАВЫКИ");
    }else if(page==Help){
        caption("УПРАВЛЕНИЕ     A/D СТРАНИЦА");
        const char* help[]={"WASD  ХОДЬБА   Z+WASD  ПОВОРОТ","1-8 ИЛИ Q/E  СМЕНА ИНСТРУМЕНТА","ENTER  ДЕЙСТВИЕ   ПРОБЕЛ  РАБОТА","TAB  РЮКЗАК   V  КАРТА","T  ДНЕВНИК   C  РЕМЕСЛО","X  СОХРАНИТЬ   R  ИЗ ШАХТЫ",
            "1 МОТЫГА  8 СЕМЕНА  2 ЛЕЙКА","F  СМЕНИТЬ СЕМЕНА ИЛИ ПОДАРИТЬ","ВОДА В ПРУДУ К ЮГУ ОТ ДОМА","ПРОДАЖА: ЯЩИК СПРАВА ОТ ДОМА","СОН: ENTER У КРОВАТИ","ПЬЕР: ВОСТОК ЧЕРЕЗ ОСТАНОВКУ"};
        box(6,25,228,86);
        for(int j=0;j<6;j++)text(14,32+j*13,help[menu*6+j],edge);
        footer("ENTER ВЕРНУТЬСЯ");
    }else if(page==Make||page==Bundle){
        bool craft=page==Make;caption(craft?"РЕМЕСЛО":"ГОРОДСКОЙ КЛУБ");box(6,25,228,86);
        int first=clamp(menu-2,0,craft?3:1);
        for(int j=first;j<first+5;j++){
            int id=recipes[j].out;
            line(11,30+(j-first)*12,218,craft?(id<0?"РАЗБРЫЗГИВАТЕЛЬ":items[id].name):sets[j],j==menu);
            if(!craft&&(s.bundles>>j&1))text(209,32+(j-first)*12,"OK",green);
        }
        Recipe r=recipes[menu];
        for(int j=0;j<(craft?2:3);j++){
            int id=craft?(j?r.b:r.a):needs[menu][j],n=craft?(j?r.m:r.n):1;
            if(!n)continue;
            mid(240+id,27+j*71,99);label(40+j*71,96,"X",n,s.inventory[id]>=n?green:red);
        }
        footer(craft?"ENTER СОЗДАТЬ":"ENTER СДАТЬ НАБОР");
    }else if(page==Friends){
        caption("ЖИТЕЛИ");box(6,25,228,86);
        mid(120+menu,42,60);center(91,villagers[menu],edge,42);
        int idx=clamp(menu-2,0,people-5);
        for(int j=idx;j<idx+5;j++){
            line(80,32+(j-idx)*14,146,villagers[j],menu==j);
            num(186,34+(j-idx)*14,s.friendship[j],red);
        }
        footer("W/S  ВЫБОР    A/D  СТРАНИЦА");
    }else if(page==Lift){
        box(34,32,172,71);center(45,"ЛИФТ",brown);
        label(89,64,"ЭТАЖ ",menu*5);center(84,"A/D ВЫБОР   ENTER",edge);
    }else if(page==Replace||page==Sleep){
        box(20,37,200,64);center(50,page==Sleep?"ЛЕЧЬ СПАТЬ?":"ЗАМЕНИТЬ СОХРАНЕНИЕ?",edge);
        line(51,74,60,"ДА",!menu);line(132,74,60,"НЕТ",menu);
    }else if(page==Report||page==Victory){
        fill(0,0,W,H,0x110c);
        for(int i=0;i<72;i++)fill((i*71)%240,i*i%135,1,1,0xffdc);
        box(18,26,204,82);
        if(page==Report){
            center(39,"ИТОГИ ДНЯ",edge);label(43,58,"ПРОДАЖИ    G ",s.shipped);label(43,73,"БАЛАНС     G ",s.money+s.shipped);
            center(91,"ENTER   СЛЕДУЮЩИЙ ДЕНЬ",brown);
        }else{
            center(41,"КЛУБ ВОССТАНОВЛЕН!",edge);
            center(62,"ТЕПЛИЦА ОТКРЫТА",brown);center(86,"ENTER ПРОДОЛЖИТЬ",edge);
        }
    }
}
void draw(){
    if(page==Splash){fill(0,0,W,H,0);mid(13,120,67);return;}
    if(page==Voyage){
        sprite(958,0,0);int a=clamp(int(100*age/3.6f),0,100);
        int x=105+a/3,y=24+a*61/100;
        for(int k=0;k<6;k++)fill(x+(k%2?1:-1)*(2+k/2),y-7-k*2-int(anim*13)%3,2,1,0xafff);
        mid(959+int(anim*5)%2,x,y);
        for(int i=0;i<3;i++)mid(961,(i*95+int(age*10))%300-30,31+i*30);
        box(43,114,154,18);center(120,"К ИМБИРНОМУ ОСТРОВУ",edge);return;
    }
    if(page<=Letter)sky();
    else if(page==MapView)mapView();
    else{
        landscape();
        if(page!=Play&&page!=Fishing&&page!=Dialog)shade(0,0,W,H);
    }
    if(page>=Scene)storyView();
    else if(page==Store||page==Bag||page==Gift||page==Ship)tradeView();
    else if(page==Dialog)dialogue();
    else if(page==Fishing)fishingView();
    else pages();
    if(notice>0||failed){
        const char* t=failed?"ОШИБКА SD / STATE.SAV":message;
        int w=min(230,14+6*int(strlen(t)));
        int y=page==Play?4:111;
        if(page==Play&&w>112)y=92;
        box(120-w/2,y,w,16);center(y+5,t,failed?red:edge);
    }
}

// Story actions share the farm inventory. Only the extension goes into chapter.sav.
bool take(int i,int amount=1){
    if(bag(i)<amount){say(items[i].name);return false;}
    bag(i)-=amount;return true;
}
bool pay(int n){
    if(s.money<unsigned(n)){say("НЕ ХВАТАЕТ ДЕНЕГ");return false;}
    s.money-=n;return true;
}
bool spend(int n){
    if(available()<n){say("МАЛО ЗОЛОТЫХ ОРЕХОВ");return false;}
    ch.spent+=n;return true;
}
void project(int id){projectID=id;enter(Project);}
void progress(){
    if(s.owned&1)complete(7);
    if(s.zone==16&&bag(Copper))complete(10);
    if(bag(92))complete(12);
    if(s.deep>=5)complete(14);
    if(s.kills>=10){complete(15);if(s.zone==30)complete(16);}
    if(s.deep>=40)complete(17);
    if(s.deep==120)complete(18);
    if(ch.skullBest>=25)complete(20);
    if(s.zone==26)complete(23);
    if(s.inventory[Egg])complete(132);
    if(__builtin_popcount(ch.met)>=28)complete(9);
    if(s.zone==28&&seen(80008)&&!seen(112))complete(1);
}
constexpr int turnins[]={131,2,132,106,8,11,25,133,19,108,109,110,93,103,111,112,80,113,75,15,115,116,104,105,117,118,64};
bool deliver(int who){
    for(int n=100;n<=126;n++){
        if(done(n)||!bag(turnins[n-100]))continue;
        auto q=questAt(31+n-100);
        if(q.target!=who||n==126&&!seen(3917600))continue;
        if(!take(turnins[n-100],n==113?10:n==126?200:1))continue;
        complete(n);bond(who)=min(married(who)?140:100,bond(who)+6);sound(1);say("ЗАКАЗ ВЫПОЛНЕН!");return true;
    }
    return false;
}
constexpr int chain[]={0,31,9,39,8,28,27,32};
constexpr const char* souvenirs[]={"","ФОТО ДЛЯ КЕНТА","СОЛЬ ДЛЯ ГАСА","РОЗА ДЛЯ СЭНДИ","ПУЛЬТ ДЛЯ ДЖОРДЖА","ОСКОЛОК ДЛЯ ВОЛШЕБНИКА","ЧЕРВЯК ДЛЯ ВИЛЛИ","МЕДАЛЬОН ДЛЯ ПТАШКИ","ПТАШКА ПОЛУЧИЛА МЕДАЛЬОН"};
bool exchange(int who){
    if((who==0||who==2)&&bag(130)&&!done(128)&&!done(129)){
        bag(130)--;complete(128+who/2);bond(who)=min(married(who)?140:100,bond(who)+(who?2:4));
        scene(80124+who/2);return true;
    }
    if(ch.birdie&&ch.birdie<8&&chain[ch.birdie]==who){
        if(ch.birdie==7)scene(80004);
        else{ch.birdie++;say(souvenirs[ch.birdie]);sound(1);}
        return true;
    }
    return deliver(who);
}
void completeProject(){
    switch(projectID){
    case 0:
        if(menu==3){
            if(ch.boat!=7){say("СНАЧАЛА ПОЧИНИТЕ ЛОДКУ");return;}
            if(!pay(1000))return;
            if(!seen(80017))scene(80017);else enter(Voyage);
            return;
        }
        if(ch.boat>>menu&1)return;
        if(!take(menu==0?103:menu==1?104:105,menu?5:200))return;
        ch.boat|=1<<menu;
        if(ch.boat==7){load(40,5,10);save();say("ЛОДКА СНОВА НА ПЛАВУ!");}
        else{sound(1);save();}return;
    case 1:if(!spend(1))return;ch.parrot=1;break;
    case 2:if(!spend(10))return;ch.flags|=West;break;
    case 3:if(!spend(20))return;ch.flags|=House;break;
    case 4:if(!spend(20))return;ch.flags|=Resort;break;
    case 5:if(!take(126,10))return;ch.flags|=Forge;break;
    case 6:
        if(!bag(102)||!bag(137)||!bag(91)||!bag(75)||!bag(145)){say("СОБЕРИТЕ ПЯТЬ ПРЕДМЕТОВ");return;}
        for(int i:{102,137,91,75,145})bag(i)--;
        scene(80020);return;
    case 7:
        if(ch.joja||s.bundles){say("ПУТЬ УЖЕ ВЫБРАН");return;}
        if(!pay(5000))return;
        ch.joja=1;break;
    case 8:{
        constexpr int price[]={15000,25000,35000,40000,20000};
        if((s.bundles>>menu&1)||!pay(price[menu]))return;
        s.bundles|=1<<menu;
        if(s.bundles==31||s.bundles==63){s.bundles=63;enter(Victory);save();return;}
        save();return;}
    case 9:if(!pay(500))return;load(63,18,28);trigger();return;
    case 10:if(!take(122))return;ch.witch=4;complete(27);break;
    case 11:if(!take(128))return;ch.flags|=Bananas;nut(3);break;
    case 12:
        if(!take(103,100))return;
        ch.flags|=Stump;complete(134);break;
    case 13:
        if(!pay(50000))return;
        ch.flags|=Mayor;break;
    case 14:if(!pay(20000))return;ch.flags|=Obelisk;break;
    case 15:
        if(!take(69))return;
        scene(558292);return;
    case 16:
        if(has(Scarecrow<<menu))return;
        if(!take(menu==0?Wood:menu==1?Copper:Stone,menu==0?50:menu==1?20:100))return;
        ch.flags|=Scarecrow<<menu;complete(menu==0?8:menu==1?11:133);break;
    case 17:
        if(!take(141,3))return;
        ch.lab=1;add(143);break;
    case 18:{
        if(partnerIndex(person)<0||ch.spouse||bond(person)<100){say("НУЖНА ВЗАИМНОСТЬ И 100 ДРУЖБЫ");return;}
        if(!pay(5000))return;
        ch.spouse=person+1;ch.married=s.day+3;scene(80200+person);return;}
    case 19:
        if(!take(104))return;
        ch.qi=1;break;
    case 20:
        if(!take(103,10))return;
        ch.bridge=1;break;
    case 21:
        if(!pay(1000))return;
        ch.flags|=Theater;break;
    case 22:
        if(!take(Stone,20))return;
        scene(80001);return;
    case 23:
        if(menu==0){if(ch.job&1||!take(139,10))return;ch.job|=1;ch.gem+=20;}
        else if(menu==1){if(ch.job&2||!take(126,20))return;ch.job|=2;ch.gem+=30;}
        else if(menu==2){if(ch.gem<20){say("НУЖНО 20 САМОЦВЕТОВ");return;}ch.gem-=20;add(137);}
        break;
    }
    load(s.zone,s.x,s.y);save();sound(1);say("ГОТОВО!");
}
bool gateStory(int z,int x,int y){
    if(z==10&&ch.joja){say("ПРОЕКТЫ В ДЖОДЖАМАРТЕ");return true;}
    if(z==32&&celebrated()){
        if(ch.joja&&!has(Theater)){project(21);return true;}
        if(has(Theater))load(68,13,14);else load(67,9,13);return true;
    }
    if(z==40){
        if(s.zone==41){scene(80021);return true;}
        if(!celebrated()){say("СНАЧАЛА ЗАВЕРШИТЕ ПРОЕКТЫ ГОРОДА");return true;}
    }
    if(z==41&&s.zone==40){project(0);if(ch.boat==7)menu=3;return true;}
    if(z==48&&s.zone==41&&!has(West)){
        if(!ch.parrot)say("ПОПУГАЙ В ХИЖИНЕ НА ВОСТОКЕ");else project(2);return true;
    }
    if(z==45&&s.zone==41&&!ch.parrot){say("УГОСТИТЕ ПОПУГАЯ В ХИЖИНЕ");return true;}
    if(z==49&&!has(House)){project(3);return true;}
    if(z==53&&ch.total<100){say("НАЙДИТЕ 100 ЗОЛОТЫХ ОРЕХОВ");return true;}
    if(z==54&&s.zone==41&&!has(Resort)){project(4);return true;}
    if(z==57&&!seen(6497428)){say("ЛЕО ЕЩЕ НА ОСТРОВЕ");return true;}
    if(z==47&&!has(Lab)){project(22);return true;}
    if(z==46&&!has(Lab)){say("СПАСИТЕ ПРОФЕССОРА В РАСКОПКАХ");return true;}
    if(z>=72||volcano()){
        if(volcano()){
            int j=s.zone-72;
            if(!bit(ch.levelNuts,j)){mark(ch.levelNuts,j);nut(1);}
            add(126,2);if(j%3==2)add(127);
        }
        ch.count=0;s.water=40;
        if(z==56){load(z,x,y);if(!has(Caldera)){ch.flags|=Caldera;nut(2);add(137);}save();}
        else{load(z,-1,-1);s.tool=Can;}
        return true;
    }
    if(z==58&&s.zone==6&&ch.donations<5){say("КЛЮЧ У ГЮНТЕРА: 5 МИНЕРАЛОВ");return true;}
    if(z==59&&ch.witch<2){say("СПРОСИТЕ КРОБУСА О ТАЛИСМАНЕ");return true;}
    if(z==60&&s.zone==33&&ch.witch<3){say("НУЖЕН ТЕМНЫЙ ТАЛИСМАН");return true;}
    if(z==61&&ch.witch<4){if(!seen(80010))scene(80010);else project(10);return true;}
    if(z==62&&!perfect()){say("ПУТЬ ЗАКРЫТ. G - ЦЕЛИ ДОЛИНЫ");return true;}
    if(z==63&&s.zone==2){if(!restored())say("СНАЧАЛА ВОССТАНОВИТЕ АВТОБУС");else project(9);return true;}
    if(z==66&&ch.qi!=5){say("НУЖНА КЛУБНАЯ КАРТА КИ");return true;}
    if(z==43&&!seen(80002)){load(z,x,y);scene(80002);return true;}
    if(z==46&&!seen(80016)){load(z,x,y);scene(80016);return true;}
    if(z==66&&!seen(80018)){load(z,x,y);scene(80018);return true;}
    return false;
}
void islandScatter(){
    if(!volcano())return;
    rng+=s.day*97;
    for(int j=0;j<800&&numMob<6;j++){
        int x=roll(64),y=roll(64);
        if(pass(x,y)&&distance(x,y)>4)monsters[numMob++]={u8(x),u8(y),0,3};
    }
}
constexpr Place lost[]={{6,110,81},{13,13,13},{17,27,27}};
constexpr int lostQ[]={100,102,107};
void islandDraw(int x,int y){
    auto place=[&](int i,int a,int b){mid(i,a*16+8-x,b*16+8-y);};
    if(volcano()){
        auto g=gates[area.first];place(596,g.x,g.y);
        for(int j=0;j<ch.count;j++)place(376,ch.cooled[j]%64,ch.cooled[j]/64);
        for(int i=0;i<numMob;i++)if(monsters[i].hp)place(638,monsters[i].x,monsters[i].y);
    }
    for(int i=0;i<65;i++){auto p=walnuts[i];if(p.z==s.zone&&!bit(ch.nuts,i))place(637,p.x,p.y);}
    for(int i=0;i<3;i++){auto p=lost[i];if(p.z==s.zone&&!done(lostQ[i])&&!bag(131+i))place(icon(131+i),p.x,p.y);}
    if(s.zone==59&&ch.witch==2)place(309,31,5);
    if(s.zone==61&&ch.witch==4)place(icon(110),4,11);
    if(s.zone==10&&!seen(112))place(639,31,21);
    if(s.zone==0&&ch.candles)for(int j=0;j<ch.candles;j++)fill(116+7*j-x,109-y,3,7,0xff85);
    if(s.zone==48&&!has(House))place(637,77,39);
    if(s.zone==45)place(icon(128),40,42);
    if(s.zone==0&&has(Obelisk))place(309,58,16);
    if(s.zone==0&&has(Scarecrow))place(586,59,20);
    if(s.zone==0&&has(Furnace))place(589,66,16);
    if(s.zone==41&&has(Resort))place(icon(118),23,22);
    if(s.zone==19&&ch.lastStump!=s.day)place(icon(103),55,15);
    if(s.zone==33&&done(31)&&!done(128)&&!done(129)&&!bag(130))place(icon(130),10,57);
}
int puzzle,roundNo,typed;u8 pattern[8];
void puzzleStart(int i){
    puzzle=i;roundNo=typed=0;
    for(auto& n:pattern)n=roll(5);
    enter(Puzzle);
}
bool adventure(int x,int y){
    int z=s.zone;
    auto near=[](int a,int b){return distance(a,b)<=2;};
    for(int i=0;i<65;i++){
        auto p=walnuts[i];
        if(z==p.z&&!bit(ch.nuts,i)&&(distance(p.x,p.y)==0||(x==p.x&&y==p.y))){
            mark(ch.nuts,i);nut(1);if(z==45||z==47)add(141);return true;
        }
    }
    for(int i=0;i<3;i++){auto p=lost[i];if(p.z==z&&near(p.x,p.y)&&!done(lostQ[i])&&!bag(131+i)){add(131+i);return true;}}
    if(z==40){if(!seen(9348571)&&ch.boat!=7)scene(9348571);else{project(0);if(ch.boat==7)menu=3;}return true;}
    if(z==41&&near(21,42)){scene(80021);return true;}
    if(z==41&&near(9,12)&&!has(West)){if(ch.parrot)project(2);else say("ИЩИТЕ ХИЖИНУ НА ВОСТОКЕ");return true;}
    if(z==41&&near(22,18)&&!has(Resort)){project(4);return true;}
    if(z==42&&near(16,26)&&!has(Bananas)){project(11);return true;}
    if(z==43||z==57){
        if(z==43&&seen(6497428))say("ЛЕО ТЕПЕРЬ ЖИВЕТ В ГОРАХ");
        else if(!ch.parrot)project(1);
        else if(!seen(1039573)){if(ch.total>=10)scene(1039573);else say("ЛЕО ЖДЕТ 10 НАЙДЕННЫХ ОРЕХОВ");}
        else{
            if(ch.lastLeo!=s.day){ch.lastLeo=s.day;bond(29)=min(100,bond(29)+10);}
            scene(80100+s.day%7+(z==57?7:0));
        }
        return true;
    }
    if(z==44&&!has(Shrine)){puzzleStart(1);return true;}
    if(z==45&&near(40,42)){startShop(45);return true;}
    if(z==45&&near(21,46)&&!has(Lab)){project(22);return true;}
    if(z==46){if(!has(Survey))puzzleStart(2);else if(!ch.lab)project(17);else say("МУЗЕЙ ОСТРОВА СОБРАН");return true;}
    if(z==48&&near(18,59)){
        if(!ch.birdie)scene(80003);else if(!exchange(32))say(souvenirs[ch.birdie]);return true;
    }
    if(z==48&&near(77,40)&&!has(House)){project(3);return true;}
    if(z==49&&near(19,11)){enter(Sleep,1);return true;}
    if(z==50){
        if(!seen(80012)){scene(80012);return true;}
        if(ch.gourmet>=3){say("ГУРМАН ДОВОЛЕН");return true;}
        int id=ch.gourmet==0?8:ch.gourmet==1?12:4;
        for(auto& p:s.plots)if(p.pos()>=6600&&p.crop()==id&&p.days()>=mature(id)){nut(5);scene(80013+ch.gourmet++);return true;}
        say(ch.gourmet==0?"ВЫРАСТИТЕ ДЫНЮ И НЕ СРЫВАЙТЕ":ch.gourmet==1?"НУЖНА СПЕЛАЯ ПШЕНИЦА НА ГРЯДКЕ":"НУЖЕН ЧЕСНОК НА ГРЯДКЕ");return true;
    }
    if(z==51&&!has(Crystal)){puzzleStart(0);return true;}
    if(z==53){project(23);return true;}
    if(z==55&&!has(Pirates)){puzzleStart(3);return true;}
    if(z==56&&s.y<=26&&!has(Forge)){project(5);return true;}
    if(z==58&&ch.witch==1){scene(80009);return true;}
    if(z==58&&near(31,16)&&!seen(80121)){scene(80121);return true;}
    if(z==58&&near(31,16)){if(!exchange(35)){bond(35)=min(140,bond(35)+2);startShop(58);}return true;}
    if(z==59&&near(31,5)&&ch.witch==2){ch.witch=3;complete(28);say("ТЕМНЫЙ ТАЛИСМАН");return true;}
    if(z==60&&ch.witch<4){if(!seen(80010))scene(80010);else project(10);return true;}
    if(z==61&&near(4,11)&&ch.witch==4){ch.witch=5;say("ВОЛШЕБНЫЕ ЧЕРНИЛА");return true;}
    if(z==28&&has(Magic)&&!seen(80011)){scene(80011);return true;}
    if(z==28&&has(Magic)&&!has(Obelisk)&&!near(9,18)){project(14);return true;}
    if(z==62&&s.y<19){scene(80006);return true;}
    if(z==64){if(!seen(80122))scene(80122);else if(!exchange(39))startShop(64);return true;}
    if(z==65){if(s.deep<120)say("НУЖЕН КЛЮЧ СО ДНА ШАХТЫ");else{complete(19);ch.skull=1;mine(max(1,10*(ch.skullBest/10)));}return true;}
    if(z==67){project(6);return true;}
    if(z==68){say("СЕАНС НАЧИНАЕТСЯ");book(3);return true;}
    if(z==35&&near(17,6)&&!ch.qi){project(19);return true;}
    if(z==33&&near(45,40)&&ch.qi==1){if(take(107)){ch.qi++;complete(2);say("ДАЛЬШЕ - ДОМ МЭРА");}return true;}
    if(z==24&&ch.qi==2){if(take(23,10)){ch.qi++;complete(3);say("ДАЛЬШЕ - ПЕСЧАНЫЙ ДРАКОН");}return true;}
    if(z==63&&near(9,36)&&ch.qi==3){if(take(121)){ch.qi++;complete(4);say("ПОЛЕННИЦА У ДОМА");}return true;}
    if(!z&&near(60,15)&&ch.qi==4){ch.qi=5;complete(5);say("КЛУБНАЯ КАРТА КИ");return true;}
    if(!z&&near(58,16)&&has(Obelisk)){load(41,21,39);return true;}
    if(!z&&near(8,7)){if(ch.candles)project(15);else scene(80007);return true;}
    if(z==6&&near(42,6)&&!has(Stump)){project(12);return true;}
    if(z==19&&near(55,15)&&ch.lastStump!=s.day){ch.lastStump=s.day;add(103,12);return true;}
    if(z==33&&near(10,57)&&done(31)&&!done(128)&&!done(129)&&!bag(130)){add(130);return true;}
    if(z==3&&near(28,12)&&seen(520702)&&!done(31)){complete(31);say("ПОЛУЧЕНА ЛУПА");return true;}
    if(z==26&&ch.donations<5){
        for(int k:{109,69,65,66,67})if(bag(k)&&!(ch.artifact&(1<<(k==109?4:k==69?3:k-65)))){
            ch.artifact|=1<<(k==109?4:k==69?3:k-65);bag(k)--;ch.donations++;complete(24);
            say(ch.donations==5?"РЖАВЫЙ КЛЮЧ ПОЛУЧЕН":"ГЮНТЕР ПРИНЯЛ МИНЕРАЛ");return true;
        }
        say("МЕДЬ ЖЕЛЕЗО ЗОЛОТО АМЕТИСТ АЛМАЗ");return true;
    }
    if(z==32&&near(21,25)&&!restored()){project(ch.joja?8:7);return true;}
    if(z==12&&near(11,19)&&restored()&&!has(Mayor)){project(13);return true;}
    if(z==8&&near(43,6)){bond(34)=min(100,bond(34)+2);scene(80123);return true;}
    if(z==23&&near(8,17)&&(year()>=2||ch.birdie)){if(!exchange(31)){bond(31)=min(100,bond(31)+2);scene(80120);}return true;}
    for(int i=0;i<numLocal;i++){auto a=locals[i];if(a.id<29&&distance(a.x,a.y)<3&&exchange(a.id))return true;}
    if(z==14&&near(5,5)&&exchange(27))return true;
    if(z==15&&near(11,19)&&exchange(9))return true;
    if(z==12&&near(8,19)&&exchange(22))return true;
    if(z==16&&near(3,14)&&exchange(3))return true;
    if(z==4&&near(5,18)&&exchange(21))return true;
    return false;
}
bool arrived(int i,LetterInfo l){
    if(l.day)return s.day>=l.day;
    switch(i){
    case mail_wizardJunimoNote:return seen(80008);
    case mail_willyBackRoomInvitation:case mail_ccBulletinThankYou:return celebrated();
    case mail_willyHours:return ch.boat==7;
    case mail_guildQuest:return s.kills>0;
    case mail_skullCave:return s.deep==120;
    case mail_pennySpa:return bond(20)>=100;
    case mail_abbySpiritBoard:return bond(0)>=80;
    case mail_elliottReading:return bond(5)>=80;
    case mail_harveyBalloon:return bond(11)>=100;
    case mail_samMessage:return bond(23)>=100;
    case mail_joshMessage:return bond(1)>=100;
    case mail_afterSamShow:return seen(4081148);
    case mail_afterArtShow:return seen(53);
    case mail_CarolineTea:return seen(719926);
    case mail_georgeGifts:return done(105);
    case mail_linusTrashCleanup:return s.fish>=10;
    case mail_gusGiantOmelet:return done(132);
    case mail_emilyStones:return done(110);
    case mail_pamNewChannel:return done(103);
    case mail_SeaAmulet:case mail_Bouquet:for(int b:s.friendship)if(b>=80)return true;return false;
    default:return s.day>=5;
    }
}
void book(int tab){
    progress();chapterTab=tab;countEntries=0;
    if(tab==1){
        for(int pass=0;pass<2;pass++)for(int i=0;i<questTotal;i++){
            auto q=questAt(i);
            if((q.id==128||q.id==129)&&!done(q.id)&&!(q.id==128&&bag(130)))continue;
            if(done(q.id)==bool(pass))entries[countEntries++]=i;
        }
    }else if(tab==2){
        for(int pass=0;pass<2;pass++)for(int i=letterTotal-1;i>=0;i--)
            if(bit(ch.letters,i)==bool(pass)&&arrived(i,letterAt(i)))entries[countEntries++]=i;
    }else if(tab==3){
        for(int i=0;i<eventTotal;i++)if(bit(ch.seen,i))entries[countEntries++]=i;
    }else if(tab==4){
        for(int i=0;i<eventTotal;i++)if(!seen(eventIDs[i])&&eventAt(i).day<65535)entries[countEntries++]=i;
    }else countEntries=tab==0?6:1;
    enter(Book);
}
void storyControls(unsigned t,int x,int y){
    bool ok=t&OK,back=t&(Pause|SaveGame);int v=x?x:y;
    if(page==Voyage){if(ok||back||age>3.7f){load(41,21,39);save();trigger();}return;}
    if(page==Scene){
        if(back){finishScene();return;}
        if(optionCount){
            if(v){menu=wrap(menu+v,optionCount);fetch(optionFirst+menu,option);sound(0);}
            if(ok){
                sceneChoice=menu;
                if(option.arg)answer(option.arg,true);
                if(!replay&&option.who<45)bond(option.who)=clamp(bond(option.who)+option.delta,0,married(option.who)?140:100);
                advance(option.next);
            }
        }else if(ok)advance(phrase.next);
        return;
    }
    if(back){enter(Play);return;}
    if(page==Book){
        if(t&NextWeapon){enter(Play);return;}
        if(x){book(wrap(chapterTab+x,5));return;}
        if(!countEntries)return;
        menu=wrap(menu+y+10*axis(t,PrevWeapon,Action),countEntries);
        int i=entries[menu];
        if(!chapterTab){
            if(t&Use)project(16);
            else if(ok&&!trigger())say("НЕТ НОВОЙ СЦЕНЫ В ЭТОМ МЕСТЕ");
        }else if(ok&&chapterTab==1)beginScene(-1,questAt(i).pc,1,true);
        else if(ok&&chapterTab==2){mark(ch.letters,i);beginScene(-1,letterAt(i).pc,2,true);}
        else if(ok&&chapterTab==3)beginScene(i,eventAt(i).pc,3,true);
        else if(ok&&chapterTab==4){
            auto e=eventAt(i);if(ready(e)&&s.event!=1)beginScene(i,e.pc);else say("УСЛОВИЯ ЕЩЕ НЕ ВЫПОЛНЕНЫ");
        }
    }else if(page==Project){
        int count=projectID==0?4:projectID==8?5:projectID==16||projectID==23?3:1;
        menu=wrap(menu+v,count);
        if(ok)completeProject();
    }else if(page==Puzzle){
        if(puzzle==2){
            menu=wrap(menu+v,31);
            if(ok){
                if(menu!=(roundNo?18:22)){say("ПОПРОБУЙТЕ ЕЩЕ РАЗ");return;}
                if(!roundNo){roundNo=1;menu=0;return;}
                ch.flags|=Survey;enter(Play);nut(5);save();
            }
        }else if(puzzle==3){
            if(ok){
                if(mag(int(anim*95)%180-90)<15)roundNo++;else say("МИМО!");
                if(roundNo==3){ch.flags|=Pirates;enter(Play);nut(5);save();}
            }
        }else{
            int n=3+roundNo;
            if(age<.65f*n)return;
            menu=wrap(menu+v,5);
            if(hotkey>=0&&hotkey<5){menu=hotkey;ok=true;}
            if(ok){
                if(menu!=pattern[typed]){typed=0;age=0;return;}
                sound(1);typed++;
                if(typed==n){roundNo++;typed=0;age=0;}
                if(roundNo==3){ch.flags|=puzzle?Shrine:Crystal;enter(Play);nut(5);save();}
            }
        }
    }
}
void paragraph(const char* body,int x,int y){
    for(int row=0;row<6&&*body;row++){
        char line[27]={};int j=0;
        while(*body&&*body!='\n'&&j<26)line[j++]=*body++;
        text(x,y+row*10,line,edge);if(*body=='\n')body++;
    }
}
void objective(){
    const char* a="";const char* b="";const char* c="";
    switch(menu){
    case 0:
        if(!seen(611439)&&!ch.joja){a="ГОРОДСКОЙ КЛУБ";b="С 5 ДНЯ: ГОРОД В ЯСНУЮ ПОГОДУ";c="8-13 ЧАСОВ ИЛИ ПУТЬ ДЖОДЖА";}
        else if(ch.joja&&!restored()){a="ПРОГРАММА ДЖОДЖА";b="ОПЛАТИТЕ 5 ПРОЕКТОВ У МОРРИСА";}
        else if(!seen(80008)&&!restored()){a="ИССЛЕДУЙТЕ СТАРЫЙ КЛУБ";b="К СЕВЕРУ ОТ ЛАВКИ ПЬЕРА";}
        else if(!seen(112)&&!restored()){a="ЗАПИСКА ДЖУНИМО";b="В БАШНЮ НА ЗАПАДЕ ЛЕСА";}
        else if(!restored()){a="ШЕСТЬ НАБОРОВ";b="СДАЙТЕ ПРЕДМЕТЫ В КЛУБ";}
        else if(!celebrated()){a="ПРАЗДНИК В ГОРОДЕ";b="ВОЙДИТЕ В ГОРОД В ЯСНЫЙ ДЕНЬ";}
        else if(ch.boat!=7){a="СТАРАЯ ЛОДКА ВИЛЛИ";b="ЗА ПРИЛАВКОМ РЫБНОЙ ЛАВКИ";c="МАСТЕРСКАЯ РОБИН И КУЗНИЦА";}
        else if(!ch.parrot){a="ЗЕМЛЯ ЗА МОРЕМ";b="ОТ ПРИЧАЛА НА ВОСТОК К ЛЕО";c="УГОСТИТЕ ПОПУГАЯ ОРЕХОМ";}
        else if(!seen(1039573)){a="МАЛЬЧИК В ДЖУНГЛЯХ";b="10 ОРЕХОВ И СНОВА В ХИЖИНУ";c="V И D - ОРЕХИ НА СХЕМЕ";}
        else if(!seen(6497428)){a="ДРУЖБА С ЛЕО";b="20 ЗАПАД   40 СЕВЕР   60 ЮГ";c="ДНЕМ В СОЛНЕЧНУЮ ПОГОДУ";}
        else if(!seen(8959199)){a="НОВЫЙ ДОМ ЛЕО";b="В ГОРАХ ПРИ 90 ДРУЖБЫ";c="ЛЕО ЖИВЕТ В ДОМЕ НА ДЕРЕВЕ";}
        else {a="ПУТЬ НА ВЕРШИНУ";b="W/S - ПРОВЕРЬТЕ ВСЕ ЦЕЛИ";c="ПРОХОД К СЕВЕРУ ОТ ВОКЗАЛА";}
        break;
    case 1:
        a="ЖЕНА ПИРАТА";b=ch.birdie?souvenirs[ch.birdie]:"ПТАШКА У ЗАПАДНОГО БЕРЕГА";
        c="ЛЕО: ДРУЖБА";num(194,82,bond(29),red);break;
    case 2:{
        const char* steps[]={"ВОКЗАЛ ПОСЛЕ ВОССТАНОВЛЕНИЯ","НАЙДИТЕ КРОБУСА В КАНАЛИЗАЦИИ","ТАЛИСМАН В ЛОГОВЕ НА СЕВЕРЕ","БОЛОТО У ВОКЗАЛА И МАЙОНЕЗ","ЗАБЕРИТЕ ЧЕРНИЛА В ХИЖИНЕ","ВЕРНИТЕСЬ В БАШНЮ","ОБЕЛИСК В БАШНЕ ВОЛШЕБНИКА"};
        a="ТЕМНЫЙ ТАЛИСМАН";b=steps[ch.witch];c="КЛЮЧ: 5 РАЗНЫХ МИНЕРАЛОВ В МУЗЕЙ";break;}
    case 3:{
        const char* steps[]={"АККУМУЛЯТОР В ТОННЕЛЕ","РАКУШКА В ЯЩИК НА ВОКЗАЛЕ","10 СВЕКОЛ В ДОМ МЭРА","СОЛНЕЧНАЯ ЭССЕНЦИЯ ДРАКОНУ","ПОЛЕННИЦА СЛЕВА ОТ ДОМА","КАЗИНО ЗА ЛАВКОЙ СЭНДИ"};
        a="ТАИНСТВЕННЫЙ КИ";b=steps[ch.qi];c="АВТОБУС: ОСТАНОВКА ЗА 500 G";break;}
    case 4:
        a="ЗОЛОТЫЕ ОРЕХИ";label(23,61,"НАЙДЕНО ",ch.total);label(133,61,"ОСТАЛОСЬ ",130-ch.total);c="100 - КОМНАТА КИ НА ЗАПАДЕ";break;
    case 5:
        label(18,38,"СВЕЧИ ",ch.candles);label(117,38,"ОРЕХИ ",ch.total);
        label(18,53,"КУЗНЯ ",has(Forge));label(117,53,"КИНО ",has(Theater));
        label(18,68,"ЛЕО ",seen(8959199));label(117,68,"ПТАШКА ",done(130));
        label(18,83,"ЧЕРНИЛА ",seen(418172));label(117,83,"КИ ",seen(10040609));
        center(98,perfect()?"ПУТЬ НА ВЕРШИНУ ОТКРЫТ":"4 СВЕЧИ  130 ОРЕХОВ  ЭТАЖ 120",red);return;
    }
    center(39,a,red);center(61,b,edge);center(82,c,brown);
}
void storyView(){
    if(page==Scene){
        auto& p=optionCount?option:phrase;
        box(3,43,233,89);box(9,49,56,56,0xef19);
        int who=p.who;int face=portrait(who);
        if(!p.op&&p.arg>0&&p.arg<=6&&who<43&&pics[699+6*who+p.arg].w)face=699+6*who+p.arg;
        if(who==255&&!optionCount){
            box(18,65,39,25,0xff38);fill(21,69,33,16,0xfffe);
            for(int j=0;j<16;j++){fill(21+j,69+j/2,1,1,brown);fill(53-j,69+j/2,1,1,brown);}
            fill(35,76,5,5,red);
        }else mid(who==255?20+16*s.style:face,37,77);
        center(114,optionCount?"ОТВЕТ":actor(who),brown,37);
        if(p.op==6){label(78,61,"СВЕЧЕЙ НА АЛТАРЕ: ",evaluation());text(78,85,evaluation()==4?"Я ГОРЖУСЬ ТОБОЙ!":"Я ЕЩЕ ВЕРНУСЬ...",edge);}
        else paragraph(p.body,72,52);
        if(optionCount){label(73,114,"A/D ",menu+1);label(103,114,"/",optionCount);text(129,114,"ENTER ВЫБОР",red);}
        else text(72,114,"ENTER ДАЛЕЕ  ESC ПРОПУСК",brown);
        return;
    }
    box(6,25,228,86);
    if(page==Book){
        const char* names[]={"ИСТОРИЯ","ПОРУЧЕНИЯ","ПИСЬМА","ВОСПОМИНАНИЯ","СЦЕНЫ ВПЕРЕДИ"};
        caption(names[chapterTab]);num(14,11,menu+int(countEntries!=0),brown);num(202,11,countEntries,brown);
        footer(!chapterTab?"A/D ВКЛАДКИ  W/S ЦЕЛЬ  F СТРОИТЬ":"A/D ВКЛАДКИ  W/S ВЫБОР  ENTER");
        if(!countEntries){center(62,"ПОКА ПУСТО",brown);return;}
        int i=entries[menu];
        if(!chapterTab)objective();
        else if(chapterTab==1){
            auto q=questAt(i);center(37,q.name,edge);
            if(q.target<45){mid(portrait(q.target),44,76);text(78,61,actor(q.target),brown);}
            label(78,75,"G ",q.gold);text(78,90,done(q.id)?"ВЫПОЛНЕНО":"ENTER ПОДРОБНЕЕ",done(q.id)?green:red);
        }else if(chapterTab==2){
            auto l=letterAt(i);center(37,l.name,edge);
            box(95,54,50,31,0xff38);fill(99,58,42,23,0xfffe);
            for(int j=0;j<21;j++){fill(99+j,58+j/2,1,1,brown);fill(140-j,58+j/2,1,1,brown);}
            fill(117,66,6,6,red);center(94,bit(ch.letters,i)?"ПРОЧИТАНО":"НОВОЕ ПИСЬМО",red);
        }else{
            auto e=eventAt(i);Speech p{};fetch(e.pc,p);int who=e.friends[1]?e.friends[0]:p.who;
            mid(portrait(who),42,59);center(92,actor(who),brown,42);text(78,36,zones[e.zone],edge);
            if(chapterTab==3){text(78,60,"ПОВТОР СЦЕНЫ",green);label(78,82,"НОМЕР ",e.id);}
            else{
                label(78,51,"ДЕНЬ ",e.day);label(159,51,"ДРУЖБА ",e.friends[1]);
                digits(78,66,e.start/60);digits(92,66,e.start%60);text(106,66,"-",edge);digits(114,66,e.end/60);digits(128,66,e.end%60);
                text(154,66,e.weather==2?"ДОЖДЬ":e.weather?"СОЛНЦЕ":"",brown);
                center(89,ready(e)?"ENTER НАЧАТЬ":e.spouse!=255?"НУЖЕН БРАК":"ЕЩЕ НЕ ДОСТУПНО",red,150);
            }
        }
        return;
    }
    if(page==Project){
        const char* titles[]={"ЛОДКА ВИЛЛИ","ПОПУГАЙ ЛЕО","ЗАПАД ОСТРОВА","ОСТРОВНОЙ ДОМ","КУРОРТ","КУЗНЯ ВУЛКАНА","НЕДОСТАЮЩИЙ НАБОР","ЧЛЕНСТВО ДЖОДЖА","ПРОЕКТЫ ДЖОДЖА","АВТОБУС","ГОБЛИН","БАНАНОВЫЙ АЛТАРЬ","ОГРОМНЫЙ ПЕНЬ","ДОМ ПЭМ","ОБЕЛИСК ОСТРОВА","АЛТАРЬ ДЕДУШКИ","ПОСТРОЙКИ","КОСТИ ДЛЯ МУЗЕЯ","ПРЕДЛОЖЕНИЕ РУКИ","СЕЙФ В ТОННЕЛЕ","МОСТ","КИНОТЕАТР","ОСВОБОДИТЬ ПРОФЕССОРА","ЗАДАНИЯ КИ"};
        const char* cost[]={"","1 ОРЕХ","10 ОРЕХОВ","20 ОРЕХОВ","20 ОРЕХОВ","10 ТЛЕЮЩИХ ОСКОЛКОВ","ВИНО СЫР ИГЛОБРЮХ","5000 G  ВМЕСТО КЛУБА","","500 G","МАЙОНЕЗ ПУСТОТЫ","1 БАНАН","100 ТВЕРДОЙ ДРЕВЕСИНЫ","50000 G","20000 G","1 АЛМАЗ","","3 ПОЗВОНКА","5000 G И 100 ДРУЖБЫ","1 АККУМУЛЯТОР","10 ТВЕРДОЙ ДРЕВЕСИНЫ","1000 G","20 КАМНЕЙ",""};
        caption(titles[projectID]);footer("ENTER ПОДТВЕРДИТЬ   ESC НАЗАД");
        if(!projectID||projectID==8||projectID==16||projectID==23){
            const char* parts[]={"КОРПУС 200 ТВЕРДОЙ ДРЕВЕСИНЫ","5 АККУМУЛЯТОРОВ","5 ИРИДИЕВЫХ СЛИТКОВ","БИЛЕТ НА ОСТРОВ 1000 G"};
            const char* joja[]={"ВАГОНЕТКИ 15000","ПРОМЫВКА 25000","МОСТ 35000","АВТОБУС 40000","ТЕПЛИЦА 20000"};
            const char* build[]={"ПУГАЛО 50 ДЕРЕВА","ПЕЧЬ 20 МЕДНОЙ РУДЫ","СИЛОС 100 КАМНЯ"};
            const char* qi[]={"10 АНАНАСОВ  +20","20 ОСКОЛКОВ  +30","РАДУЖНЫЙ ОСКОЛОК ЗА 20"};
            int mask=!projectID?ch.boat:projectID==8?s.bundles:projectID==16?ch.flags>>16:ch.job;
            for(int j=0;j<(!projectID?4:projectID==8?5:3);j++){
                int y=32+j*14;line(11,y,218,!projectID?parts[j]:projectID==8?joja[j]:projectID==16?build[j]:qi[j],menu==j);
                if(mask>>j&1)text(208,y+2,"OK",green);
            }
            if(projectID==23)label(20,88,"САМОЦВЕТЫ ",ch.gem);
        }else{
            center(46,cost[projectID],edge);
            if(projectID==6)center(70,"РАДУЖНЫЙ ОСКОЛОК И ЗОЛОТОЙ КОКОС",brown);
            else if(projectID==18)center(70,actor(person),red);
            else if(projectID>=1&&projectID<=4)label(64,73,"ЕСТЬ ОРЕХОВ ",available());
            else label(70,73,"БАЛАНС G ",s.money);
        }
        return;
    }
    if(page==Puzzle){
        const char* titles[]={"ПОЮЩИЕ КРИСТАЛЛЫ","СВЯТИЛИЩЕ ПТИЦ","ПОЛЕВОЙ ОПРОС","ПИРАТСКИЙ ДАРТС"};
        caption(titles[puzzle]);footer("A/D ВЫБОР  ENTER  ESC НАЗАД");
        if(puzzle==2){center(45,roundNo?"СКОЛЬКО ФИОЛЕТОВЫХ МОРСКИХ ЗВЕЗД?":"СКОЛЬКО НА ОСТРОВЕ ЛИЛОВЫХ ЦВЕТОВ?",edge);num(114,77,menu,red);}
        else if(puzzle==3){
            center(42,"ENTER В ЦЕНТРЕ",edge);fill(30,65,180,8,brown);fill(105,65,30,8,green);fill(29+int(anim*95)%180,61,3,16,red);label(78,87,"ПОПАДАНИЙ ",roundNo);
        }else{
            bool show=age<.65f*(3+roundNo);center(38,show?"ЗАПОМНИТЕ":"ПОВТОРИТЕ КЛАВИШАМИ 1-5",edge);
            constexpr u16 colors[]={0xf165,0x4699,0x3e27,0xd157,0xfc60};
            for(int i=0;i<5;i++){
                int x=38+35*i;fill(x,59,23,21,colors[i]);num(x+9,66,i+1,edge);
                if(show?(pattern[int(age/.65f)]==i&&int(age*100)%65<48):menu==i)border(x-2,57,27,25,edge);
            }
            label(74,92,"РАУНД ",roundNo+1);num(155,92,typed,green);
        }
    }
}
