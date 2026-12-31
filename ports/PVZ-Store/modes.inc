const char* houses[]={"День","Ночь","Бассейн","Туман","Крыша","Зомбосс"};
const char* modes[]={"Приключение","Быстрая игра","Выживание","Мини-игры","Разбей вазы","Я, зомби","Последний рубеж",
                     "Сад дзен","Магазин Дейва","Альманах","Достижения","Управление","Выход"};
const char* rules[]={"Оборона","Зомби-растения","Боулинг","Автомат","Дождь из семян","Три в ряд","Невидимки","Звёзды",
    "Зомбиквариум","Три в ряд: поворот","Малыши","Порталы","Целая колонна","Бобслей","Ускорение","Ударь зомби",
    "Последний рубеж","Зомби-растения 2","Боулинг: экстрим","Прыгуны","Зомбосс","Рисуем орех","Солнечный день",
    "Без газона","Гиганты","Рисуем подсолнух","Воздушный налёт","Ледяная дорожка","Гравитация","Могилы","Раскопки",
    "Гроза","Атака с воздуха","Разбей вазы","Я, зомби"};
const char* plants[]={"Горохострел","Подсолнух","Вишневая бомба","Стенорех","Картофельная мина","Снежный горох","Зубастик","Двойной горох",
    "Спорогриб","Солнцегриб","Дымогриб","Могилоед","Гипногриб","Трусогриб","Ледогриб","Гриб Судьбы",
    "Кувшинка","Кабачок","Тройной горох","Водоросль","Халапеньо","Шипы","Факел","Высокий орех",
    "Морегриб","Фонарь","Кактус","Клевер","Раздвоенный горох","Звезда","Тыква","Магнитогриб",
    "Капустопульта","Горшок","Кукурузопульта","Кофе","Чеснок","Зонтик","Бархатцы","Арбузопульта",
    "Пулемёт","Двойной подсолнух","Мракогриб","Кошкамыш","Зимний арбуз","Золотой магнит","Каменные шипы","Кукурузная пушка","Имитатор"};
const char* names[]={"Зомби","Знаменосец","Конус","Прыгун с шестом","Ведро","Газетчик","Дверь","Регбист","Танцор","Подтанцовка",
    "Утка","Ныряльщик","Ледоуборщик","Бобслей","Дельфин","Шкатулка","Шарик","Шахтёр","Пого","Йети","Тарзан","Лестница",
    "Катапульта","Гаргантюа","Бесёнок","Доктор Зомбосс"};
constexpr int durability[]={270,270,270,500,270,270,270,270,500,270,270,270,1350,400,500,500,270,340,500,1350,450,500,850,3000,160,6500};
constexpr int shields[]={0,0,370,0,1100,150,1100,1400,0,0,0,0,0,0,0,0,0,0,0,0,0,500,0,0,0,0};
constexpr int zombieCards[]={0,CONE,POLE,BUCKET,FOOT,DIGGER,DANCE,BUNGEE,LADDER,GIANT};
constexpr int zombieCost[]={50,75,75,125,175,125,200,125,150,300};
constexpr int bases[]={DOUBLE,FLOWER,FUME,LILY,MELON,MAGNET,SPIKE,CORN};
constexpr int prices[]={5000,5000,7500,10000,10000,3000,7500,20000,30000};
constexpr int maxLevels[]={50,50,15,32,10,10,6};
constexpr int X(int c){return 37+21*c;}
bool pool(){return b.field==2||b.field==3;}
bool wet(int r){return pool()&&(r==2||r==3);}
bool night(){return b.field==1||b.field==3||b.field==5||b.storm;}
bool roof(){return b.field==4||b.field==5;}
bool campaign(){return b.kind==Adventure||b.kind==Quick;}
int boardField(){return b.rule==Aquarium?12:campaign()&&b.level<=3?(b.level==1?13:14):b.field;}
bool bowling(){return b.rule==Bowling||b.rule==Extreme;}
bool endless(){return (b.kind==Survive&&b.level>10)||(b.kind==Stand&&b.level==6)||((b.kind==Vase||b.kind==Invasion)&&b.level==10);}
bool match(){return b.rule==Match||b.rule==Twist;}
bool art(){return b.rule==Stars||b.rule==ArtNut||b.rule==ArtSun;}
int pattern(int r,int c){return (b.rule==Stars?artStarfruit:b.rule==ArtNut?artWallnut:artSunFlower)[r*9+c];}
bool lane(int row){
    if(row<0||row>=b.rows)return false;
    if(!campaign()&&b.rule!=Unsod)return true;
    if(b.rule==Unsod)return !(row%2);
    return b.level==1?row==2:b.level==2||b.level==3?row>0&&row<4:true;
}
int unlock(int level){
    int n=level-1;
    return min(40,n/10*8+n%10-(n%10>=5)+1);
}
bool available(int id){
    if(id<0||id>=49)return false;
    if(b.kind==Stand)return id!=FLOWER&&id!=SUNSH&&id!=TWIN&&id!=PUFF&&id!=SEA;
    if(b.kind==Quick)return true;
    if(id>=40)return user.bought&(1u<<(id-40));
    if(b.kind==Adventure)return id<unlock(b.level);
    return true;
}
int HP(int p){return p==NUT?4000:p==TALL?8000:p==GARLIC?400:p==ROCK?1800:300;}
void removePlant(Cell& t){
    t.type=-1;t.hp=t.age=t.wait=t.anim=0;t.asleep=false;
}
void put(Cell& t,int id){
    t.type=id;t.hp=HP(id);t.age=0;t.anim=0;
    t.asleep=!night()&&((id>=PUFF&&id<=DOOM&&id!=GRAVE)||id==SEA||id==MAGNET||id==GLOOM);
    t.wait=id==MINE?280:id==FLOWER||id==SUNSH||id==TWIN?110:id==COB?80:
        id==ICE||id==DOOM||id==CHERRY||id==PEPPER||id==BLOW?15:5;
}
Zombie* spawn(int id,int r,float x){
    if(!lane(r))return nullptr;
    bool giga=id==32;
    if(giga)id=GIANT;
    if(id<0||id>BOSS)return nullptr;
    for(auto& z:b.zombies)if(z.hp<=0){
        z={};z.type=id;z.row=r;z.x=x;z.hp=durability[id];z.guard=shields[id];
        if(giga){z.hp*=2;z.angry=true;}
        z.metal=id==BUCKET||id==DOOR||id==FOOT||id==LADDER||id==DIGGER||id==POGO||id==JACK;
        z.mini=b.rule==Small;if(z.mini){z.hp=z.hp/2;z.guard/=2;}
        if(id==DIGGER)z.x=220;
        if(id==BUNGEE){z.x=X(rnd(8));z.action=58;sound(s_bungee_scream,1);}
        if(id==BOSS)z.x=210;
        if(id==JACK)z.action=120+rnd(340);
        return &z;
    }
    return nullptr;
}
int live(){
    int n=0;for(auto& z:b.zombies)if(z.hp>0&&!z.ally)n++;return n;
}
// Preserve the PVZADV01 save layout; low byte = actor, next = action,
// upper half = duration. Old effect IDs (0..2) are handled on playback.
void burst(int r,int x,int id,int ticks=12,int slot=0){
    Effect* best=&b.effects[0];
    for(auto& f:b.effects){
        if(!f.life){best=&f;break;}
        if(f.life<best->life)best=&f;
    }
    if(best->life<ticks)*best={x,r,id|(slot<<8)|(ticks<<16),ticks};
}
void fxAt(int r,int c,int id){
    burst(r,X(c),id,12);
}
void drop(int r,int c,int amount,bool sky=false){
    for(auto& d:b.drops)if(d.life==0){
        d={float(X(c)+rnd(11)-5),sky?-1.5f:r-.65f,float(r),amount,185};return;
    }
}
void collect(bool coinsOnly=false){
    bool coin=false,sun=false;
    for(auto& d:b.drops)if(d.life&&(!coinsOnly||d.value<0)){
        if(d.value<0){user.coins-=d.value;coin=true;}
        else{b.sun=min(9990,b.sun+d.value);user.suns+=d.value;sun=true;}
        d.life=0;
    }
    if(coin||sun)sound(coin?s_coin:s_points,1);
}
void soundTrack(){
    song(b.rule==DrZ?s_boss:b.belt?s_conveyor:b.rule==Vases||b.rule==Brains?s_cerebrawl:
         b.kind==Mini?s_loonboon:s_day+b.field);
}
void win(){
    collect();user.wins++;user.coins+=100;
    for(auto& p:user.pots)if(p.water)p.water--;
    if(user.suns>=10000)award(7);
    if(user.wins>=25)award(8);
    if(b.kind==Adventure){
        user.cleared=max(user.cleared,b.level);
        if(b.level%10==0)award(b.level/10-1);
        if(b.level%5==0)user.coins+=400;
    }
    if(b.kind==Mini)user.miniWins|=1u<<(b.level-1);
    if(b.kind==Survive)user.survWins|=1u<<(b.level-1);
    if(b.kind==Vase||b.kind==Invasion)user.puzzleWins|=1u<<(b.level-1+(b.kind==Vase?0:10));
    if(b.rule==DrZ)award(5);
    if(user.wins%3==0)for(auto& p:user.pots)if(!p.type){p={rnd(40)+1,0,0};break;}
    user.best[b.kind]=max(user.best[b.kind],b.round+1);user.resume=false;
    enter(Win);song(-1);sound(s_winmusic);save();
}
void lose(){
    enter(Loss);song(-1);sound(s_losemusic);user.resume=false;save();
}
void nextRound(){
    user.flags++;b.round++;
    if(!endless()&&b.round>=b.flags){win();return;}
    user.best[b.kind]=max(user.best[b.kind],b.round);
    b.wave=0;b.timer=150;b.budget=0;b.pending=0;
    if(b.rule==Last){b.sun+=b.kind==Stand?standBonus[b.level-1]:250;b.planning=true;}
    else if(b.kind==Survive){enter(Seeds);seedCursor=0;song(s_chooseyourseeds);}
    else if(b.rule==Vases||b.rule==Brains){win();return;}
    sound(s_finalfanfare);user.resume=true;save();
}
void defaultDeck(){
    b.slots=b.kind==Quick?10:user.slots;
    fill_n(b.cards,10,-1);b.copy=PEA;b.imitate=-1;
    if(b.kind==Stand&&b.level<=5){
        b.slots=standSlots[b.level-1];
        copy_n(standCards+8*(b.level-1),b.slots,b.cards);
        return;
    }
    int n=0;
    auto add=[&](int p){
        if(n<b.slots&&available(p)&&find(b.cards,b.cards+n,p)==b.cards+n)b.cards[n++]=p;
    };
    if(b.rule==Last){if(pool())add(LILY);if(roof())add(POT);add(roof()?CABBAGE:DOUBLE);add(TORCH);add(NUT);add(MELON);add(CHERRY);}
    if(roof()){add(POT);add(FLOWER);add(CABBAGE);add(CORN);add(MELON);add(NUT);add(LEAF);}
    if(night()){add(PUFF);add(SUNSH);if(pool())add(LILY);add(FUME);if(b.field==3){add(CACTUS);add(BLOW);}else add(GRAVE);}
    if(b.rule==ArtSun){add(LEAF);add(STAR);add(NUT);}
    if(b.rule==Stars)add(STAR);
    if(b.rule==AirRaid)add(CACTUS);
    add(FLOWER);if(pool())add(LILY);add(PEA);add(NUT);add(CHERRY);add(SNOW);add(DOUBLE);add(MINE);
    for(int id=0;id<40;id++)add(id);
}
int beltCard(){
    if(bowling())return rnd(5)==0?CHERRY:b.rule==Extreme&&rnd(4)==0?TALL:NUT;
    if(b.rule==DrZ){constexpr int ids[]={CABBAGE,CORN,MELON,ICE,PEPPER,POT,CABBAGE,CORN};return ids[rnd(8)];}
    if(b.rule==Rain)return rnd(8);
    if(b.rule==War||b.rule==War2)return rnd(4)==0?NUT:rnd(3)==0?CHOMP:PEA;
    if(b.rule==Drop)return rnd(5)==0?POT:rnd(4)?CABBAGE:LEAF;
    if(roof())return rnd(4)==0?POT:rnd(4)?CABBAGE:PEPPER;
    if(pool()){
        int pads=0,spare=0;
        for(int r:{2,3})for(auto& t:b.cells[r])pads+=t.base==LILY;
        for(int p:b.cards)spare+=p==LILY;
        if(!spare&&(pads<2||(pads<10&&rnd(5)==0)))return LILY;
        if(b.field==3&&rnd(6)==0)return rnd(2)?BLOW:CACTUS;
        if(rnd(8)==0)return KELP;
    }
    constexpr int ids[]={PEA,NUT,CHERRY,SNOW,CHOMP,DOUBLE,PEA,PEA};
    return ids[rnd(8)];
}
void start(){
    enter(Play);b.slot=0;b.held=-1;b.cannon=-1;
    if(b.belt&&b.ticks==0){
        b.slots=9;fill_n(b.cards,10,-1);b.conveyor=38;
        for(int i=0;i<4;i++)b.cards[i]=beltCard();
        if(!bowling()){b.cards[0]=roof()?CABBAGE:PEA;b.cards[1]=roof()?CORN:PEA;}
        if(pool())b.cards[2]=LILY;
    }
    if(b.rule==Brains){b.slots=10;for(int i=0;i<10;i++)b.cards[i]=zombieCards[i];}
    if(b.rule==Vases){b.slots=10;fill_n(b.cards,10,-1);}
    soundTrack();sound(s_readysetplant);
}
void puzzle(){
    if(b.rule==Vases){
        int difficulty=campaign()?1+b.round:b.level;
        int width=4+min(4,difficulty/2);
        b.col=8;b.sun=0;
        for(int r=0;r<5;r++)for(int x=9-width;x<9;x++){
            constexpr int p[]={PEA,DOUBLE,SQUASH,CHERRY,NUT,SNOW,PEA,SPLIT};
            auto& t=b.cells[r][x];
            t.vase=x==8||rnd(5)<2?-(1+(rnd(5)==0?CONE:0)):1+p[rnd(8)];
            if(x==9-width)t.vase=(campaign()?DOUBLE:PEA)+1;
        }
        if(difficulty>=4)b.cells[2][7].vase=-BUCKET-1;
        if(difficulty>=8)b.cells[4][8].vase=-GIANT-1;
    }else{
        b.sun=200+25*(b.level%3);b.col=6;
        for(int r=0;r<5;r++){
            b.brains[r]=1;
            for(int c=0;c<3+min(2,b.level/3);c++){
                constexpr int p[]={PEA,SNOW,NUT,PUFF,SPIKE,DOUBLE,STAR,FUME};
                int id=c==0||c==2?FLOWER:p[rnd(min(8,b.level+2))];
                put(b.cells[r][c],id);b.cells[r][c].asleep=false;
            }
        }
    }
}
void setup(Kind kind,int level,int round=0){
    resetMotion();
    b={};b.kind=kind;b.level=level;b.round=round;b.rng=0x5ab912u+level*37+round*11+kind*113+user.wins;
    b.sun=50;b.timer=580;b.sky=95;b.flags=1;b.waves=20;b.held=b.cannon=-1;
    if(campaign()){
        b.field=(level-1)/10;b.waves=waveCount[level-1];
        if(level==1){b.sun=150;b.timer=170;}
        if(level%10==5){constexpr Rule special[]={Bowling,Whack,Small,Vases,Drop};b.rule=special[b.field];}
        if(level==40){b.rule=Storm;b.storm=true;}
        if(level==50)b.rule=DrZ;
        b.belt=level%10==0||level==5||level==45;
    }else if(kind==Survive||kind==Stand){
        b.field=(level-1)%5;
        if(kind==Stand){b.rule=Last;b.field=standField[level-1];}
        b.flags=kind==Survive&&level>5?10:5;b.waves=10;
    }else if(kind==Mini){
        b.rule=Rule(level);
        constexpr int fields[]={0,0,0,0,1,1,2,0,2,1,2,1,4,2,2,1,2,2,0,4,5,0,0,0,0,0,0,2,0,1,1,3,4};
        b.field=fields[level];b.storm=b.rule==Storm;
        b.belt=bowling()||b.rule==War||b.rule==War2||b.rule==Rain||b.rule==DrZ||b.rule==Drop||b.rule==Invisible||b.storm;
    }else b.rule=kind==Vase?Vases:Brains;
    if(b.rule==DrZ){b.field=5;b.belt=true;b.timer=100;b.waves=30;}
    else if(b.belt)b.timer=180;
    if(b.rule==Vases)b.field=1;
    b.rows=pool()?6:5;b.row=b.rows/2;
    for(int r=0;r<b.rows;r++){
        b.mowers[r]=lane(r)&&b.rule!=Brains&&b.rule!=Vases&&b.rule!=Aquarium?1:0;
        for(int c=0;c<9;c++){
            auto& t=b.cells[r][c];t.type=t.base=-1;
            if(roof()&&c<(b.field==5?7:5))t.base=POT;
            if(match()){constexpr int ids[]={PEA,FLOWER,NUT,CHOMP,PUFF};put(t,ids[(c+2*r+rnd(2))%5]);t.asleep=false;}
            if(b.rule==DigMode&&c>1)put(t,NUT);
            if((b.rule==Bobsled||b.rule==IceLane)&&c>4&&!wet(r))t.ice=600;
        }
    }
    if(b.field==1&&b.rule!=Vases&&!match()){
        for(int i=0;i<(b.rule==Whack||b.rule==Graves?14:5);i++)b.cells[rnd(5)][4+rnd(5)].grave=true;
    }
    if(b.rule==DrZ)spawn(BOSS,2,210);
    if(b.rule==Last){b.sun=5000;b.planning=true;b.flags=5;b.waves=10;}
    if(kind==Stand){b.sun=standSun[level-1];b.flags=standFlags[level-1];b.waves=standWaves[level-1];}
    if(b.rule==Whack){b.timer=50;b.waves=18;}
    if(b.rule==Slot){b.sun=50;b.goal=2000;fill_n(b.cards,10,-1);b.slots=8;}
    if(b.rule==Aquarium){b.sun=100;b.goal=1000;spawn(DUCK,2,140);spawn(DUCK,3,80);}
    if(match())b.goal=75;
    if(b.rule==Vases||b.rule==Brains)puzzle();
    loadField(boardField());
    if(b.belt||b.rule==Vases||b.rule==Brains||match()||b.rule==Slot||b.rule==Whack||b.rule==Aquarium)start();
    else{
        defaultDeck();seedCursor=0;
        if(kind==Adventure&&level<=6)start();else{enter(Seeds);song(s_chooseyourseeds);}
    }
    if(kind==Adventure&&!round){
        switch(level){
        case 5:converse(line2400,line2406,Digging);break;
        case 11:converse(line201,line207,page);break;
        case 15:converse(line401,line406,page);break;
        case 21:converse(line501,line505,page);break;
        case 25:converse(line701,line703,page);break;
        case 31:converse(line801,line803,page);break;
        case 35:converse(line2500,line2502,page);break;
        case 40:converse(line1101,line1103,page);break;
        case 41:converse(line1201,line1204,page);break;
        case 50:converse(line2300,line2310,page);break;
        }
    }
}
