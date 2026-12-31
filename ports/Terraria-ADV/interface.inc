void line(int i,int y,const char* msg){
    if(menu==i){fill(28,y-2,184,11,0x3253);text(32,y,">",yellow);}
    title(y,msg,i==menu?yellow:white);
}
void heading(const char* msg){
    panel(5,3,230,129);title(9,msg,yellow);fill(13,20,214,1,blue);
}
void helpScreen(){
    heading(tr("Управление","CONTROLS"));
    const char* hints[][7]={
        {tr("A D  Идти   Пробел  Прыгать","A D  MOVE    SPACE  JUMP"),
         tr("E  Предмет или атака","E  USE ITEM OR ATTACK"),tr("F  Открыть или говорить","F  OPEN OR TALK"),
         tr("1-0  Выбор   Q G  Листать","1-0  SELECT   Q G  CYCLE"),tr("I J K L  Прицел   N  Авто","I J K L  AIM   N  AUTO"),
         tr("W S  Вверх и вниз / Веревка","W S  UP AND DOWN / ROPE"),tr("T  Крюк    R  Лечение","T  GRAPPLE    R  HEAL")},
        {tr("Tab  Рюкзак    C  Крафт","TAB  BACKPACK    C  CRAFT"),tr("V  Карта     B  Боссы","V  MAP     B  BOSSES"),
         tr("В рюкзаке 1-0 ставят на панель","IN PACK 1-0 ASSIGN TO BAR"),tr("Enter  Выбор или экипировка","ENTER  SELECT OR EQUIP"),
         tr("Y  Книга   C и F  Все рецепты","Y  BOOK   C THEN F  ALL RECIPES"),tr("F у стула  Проверить жилье","F AT CHAIR  CHECK HOUSING"),
         tr("P  Запись    Esc  Пауза","P  SAVE    ESC  PAUSE")},
        {tr("3 и E  Сруби дерево","3 AND E  CHOP A TREE"),tr("C  Создай верстак из 10 дерева","C  MAKE WORK BENCH FROM 10 WOOD"),
         tr("Поставь его рядом клавишей E","PLACE IT NEXT TO YOU WITH E"),tr("Кирка 2 и E  Добыча","PICK 2 AND E  MINE"),
         tr("Факел  Дерево и гель слизня","TORCH  WOOD AND SLIME GEL"),tr("Собери 6 линз с глаз ночью","COLLECT 6 LENSES AT NIGHT"),
         tr("Ищи кристаллы жизни под землей","FIND LIFE CRYSTALS UNDERGROUND")}
    };
    for(int i=0;i<7;i++)text(16,28+12*i,hints[menu][i],i%2?sky:white);
    title(117,tr("A D   Страницы    Esc   Назад","A D   PAGES    ESC   BACK"),mint);
}
void inventoryScreen(){
    if(page==Craft){
        heading(tr("Создание","CRAFTING"));
        int base=menu/18*18;
        for(int i=0;i<18&&base+i<recipeTotal;i++){
            auto& r=recipes[order[base+i]];
            int x=13+i%6*18,y=25+i/6*18;
            cell(x,y,17,0,menu==base+i,ready(r));bookIcon(r.result.id,x+8,y+8);
        }
        auto& r=recipes[order[menu]];
        text(126,27,tr("Нужно","NEED"),gold);
        for(int i=0;i<min(3,int(r.n));i++){
            auto a=r.in[i];int y=43+i*15;bookIcon(a.id,133,y);
            num(144,y-3,stock[a.id],stock[a.id]>=a.n?mint:scarlet);
            text(170,y-3,"/");num(178,y-3,a.n);
        }
        if(r.n>3)text(187,27,"+ Y",sky);
        num(14,86,r.result.n);text(34,86,definition(r.result.id).name[s.en],ready(r)?mint:white);
        text(14,100,r.condition?tr("Вода","WATER"):r.station==26?tr("Алтарь","ALTAR"):r.bench?definition(r.bench).name[s.en]:tr("Вручную","BY HAND"),
             (r.condition?waterNear:r.station<0||benches[r.station])?mint:scarlet);
        title(117,tr("E Создать  F Все рецепты  Y Книга","E MAKE   F MORE RECIPES   Y BOOK"),sky);
        return;
    }
    bool box=page==Stash&&phase;
    heading(box?tr("Сундук","CHEST"):tr("Рюкзак","BACKPACK"));
    int total=box?12:countItems,base=menu/40*40,nx=box?6:10;
    for(int i=0;i<min(40,total-base);i++){
        int id=box?s.boxes[container].id[i]:inventory[base+i];
        int x=13+i%nx*21,y=24+i/nx*16;
        cell(x,y,16,id,base+i==menu);
        if(id&&equipped(id))fill(x+12,y+1,3,3,mint);
    }
    if(total){
        int id=box?s.boxes[container].id[menu]:inventory[menu];
        char name[31]={};strncpy(name,label(id),30);
        text(13,91,name,yellow);num(198,91,box?s.boxes[container].qty[menu]:s.qty[id]);
        if(weapon(id)){text(13,102,tr("Урон","DAMAGE"));num(55,102,weapon(id),gold);}
        else if(gearSlot(id)>=0)text(13,102,equipped(id)?tr("Снять","REMOVE"):tr("Надеть","EQUIP"),mint);
    }
    icon(Coin,102,105);num(112,102,s.coins);text(167,102,tr("Защита","DEF"));num(209,102,defense());
    title(117,page==Stash?tr("Tab Сторона   E Переместить","TAB SIDE   E TRANSFER"):tr("1-0 Панель  E Выбор  C Крафт","1-0 BAR    E SELECT    C CRAFT"),sky);
}
void mapScreen(){
    heading(tr("Карта мира","WORLD MAP"));fill(44,26,152,77,ink);
    constexpr u16 colors[]={0x6da8,white,gold,0x3626,lav,sky,dim,0x7bb5,scarlet,0xb6df};
    if(menu){
        int left=clamp(mapX-54,0,MW-108),top=clamp(mapY-20,0,MH-40);
        fill(12,24,216,80,ink);
        for(int y=top;y<top+40;y++)for(int x=left;x<left+108;x++){
            int i=x/CW+y/CH*150;
            if(!(s.seen[i/8]&(1<<(i%8))))continue;
            int t=tile(x,y);u16 color=solid(t)?dim:y<335?blue:pane;
            if(t==Dirt||t==Timber||t==Trunk)color=0x9b07;
            if(t==Grass||t==Leaves)color=mint;
            if(t>=Copper&&t<=Gold)color=gold;
            if(t==Water)color=sky;
            if(t==Lava||t==Life)color=scarlet;
            if(t==Chest||t==Torch)color=yellow;
            fill(12+2*(x-left),24+2*(y-top),2,2,color);
        }
        if(tx()>=left&&tx()<left+108&&ty()>=top&&ty()<top+40)
            border(10+2*(tx()-left),20+2*(ty()-top),6,7,white);
    }else{
        for(int i=0;i<Chunks;i++)if(s.seen[i/8]&(1<<(i%8))){
            int x=i%150,y=i/150;fill(45+x,27+y,1,1,colors[biome(x*CW,y*CH)]);
        }
        int x=45+tx()/CW,y=27+ty()/CH;
        if(s.flags&1)for(int i=0;i<4;i++)if(!hasBoss(13+i))fill(44+pillarX[i]/CW,37,3,6,lav);
        border(x-2,y-2,5,5,yellow);fill(45+s.spawnX/CW,27+s.spawnY/CH,2,2,mint);
    }
    text(18,107,"X");num(28,107,tx());text(69,107,"Y");num(80,107,ty());
    text(124,107,tr("День","DAY"));num(160,107,s.day);
    title(119,menu?tr("WASD Сдвиг   R Центр   E Масштаб","WASD PAN   R CENTER   E ZOOM"):tr("E Масштаб   V Назад","E ZOOM   V BACK"),sky);
}
void journal(){
    heading(tr("Боссы","BOSSES"));
    const char* tips[]={tr("Корона слизня","SLIME CROWN"),tr("Глаз ночью","EYE AT NIGHT"),
        tr("Червь в искажении","WORM IN CORRUPTION"),tr("Масса в джунглях","BEE IN JUNGLE"),
        tr("Старик ночью","OLD MAN AT NIGHT"),tr("Кукла в аду","DOLL IN HELL"),tr("Мех. глаз ночью","MECH EYE AT NIGHT"),"",
        tr("Мех. червь 556 ночью","MECHANICAL WORM 556 AT NIGHT"),tr("Мех. череп 557 ночью","MECHANICAL SKULL 557 AT NIGHT"),
        tr("После трех мех. боссов F у бутона","AFTER 3 MECH BOSSES F AT PINK BULB"),
        tr("Батарея 1293 в храме X 3150 Y 730","CELL 1293 IN TEMPLE X 3150 Y 730"),
        tr("После Голема F у данжа X 815","AFTER GOLEM PRESS F AT X 815"),
        "X 630","X 1490","X 2710","X 3570",tr("Четыре башни или печать 3601","FOUR PILLARS OR SIGIL 3601"),
        tr("Позвоночник 1331 в искажении","BLOODY SPINE 1331 IN CORRUPTION"),
        tr("Глаз 5120 в снегах","DEER THING 5120 IN SNOW"),tr("Кристалл 4988 на поверхности","CRYSTAL 4988 ON SURFACE"),
        tr("Лови в океане на червя 2673","FISH IN OCEAN WITH WORM 2673"),
        tr("Бабочка 4961 ночью","LACEWING 4961 AT NIGHT"),tr("Медальон 1844 ночью","MEDALLION 1844 AT NIGHT"),
        tr("Подарок 1958 ночью","PRESENT 1958 AT NIGHT"),tr("После Голема охоться в небе","HUNT IN THE SKY AFTER GOLEM"),
        tr("Кристалл 3828 у стойки 3816","CRYSTAL 3828 BY STAND 3816")};
    static_assert(sizeof tips/sizeof *tips==BossCount);
    int first=menu/7*7;
    for(int i=first;i<min(BossCount-1,first+7);i++){
        int y=26+12*(i-first),k=i+(i>=7);
        text(14,y,hasBoss(k)?"+":"-",hasBoss(k)?mint:dim);
        text(25,y,bossName(k),i==menu?yellow:white);
    }
    int k=menu+(menu>=7),id=bossArt(k);pic(id,185-pics[id].w/2,67-pics[id].h/2);
    num(201,9,menu+1);title(117,tips[k],sky);
}
void oneLine(int x,int y,const char* msg,int n,u16 c){
    char tmp[40]={};strncpy(tmp,msg,min(39,n));text(x,y,tmp,c);
}
void bookScreen(){
    if(page==Bestiary){
        heading(tr("Бестиарий","BESTIARY"));num(195,9,creature);
        bool shown=false;
        for(int i=0;i<400;i++)if(auto c=portrait.pixels[i]){
            fill(90+3*(i%20),24+3*(i/20),3,3,flip(c));shown=true;
        }
        if(!shown)title(52,tr("Нет отдельного кадра","NO SEPARATE FRAME"),dim);
        int n=strlen(portrait.name[s.en]);
        if(n<=34)title(88,portrait.name[s.en],yellow);
        else{oneLine(16,87,portrait.name[s.en],34,yellow);oneLine(16,96,portrait.name[s.en]+34,30,yellow);}
        title(108,tr("0-9 Номер   A D Выбор   Q G Сотни","0-9 ID   A D SELECT   Q G SKIP 100"),sky);
        title(119,tr("B Назад","B BACK"),mint);return;
    }
    if(page==Details){
        heading(tr("Описание из APK","APK DESCRIPTION"));num(195,9,bookID);
        oneLine(15,26,definition(bookID).name[s.en],35,yellow);
        for(int i=0;i<8;i++)text(15,39+9*i,description[i]);
        if(!description[0][0])title(60,tr("Нет описания","NO DESCRIPTION"),dim);
        title(118,tr("A D Выбор  E Рецепт  Tab Назад","A D SELECT  E RECIPE  TAB BACK"),sky);return;
    }
    if(page==Book){
        heading(tr("Справочник предметов","ITEM COMPENDIUM"));num(195,9,bookID);
        auto& a=definition(bookID);bookIcon(bookID,34,46,3);
        oneLine(61,27,a.name[s.en],27,yellow);
        if(strlen(a.name[s.en])>27)oneLine(61,37,a.name[s.en]+27,27,yellow);
        text(62,51,tr("Урон","DMG"));num(95,51,a.attack);text(130,51,tr("Защита","DEF"));num(177,51,a.armor);
        text(62,62,tr("Мана","MANA"));num(95,62,a.mana);text(130,62,tr("Вещей","OWNED"));num(177,62,owned(bookID),mint);
        for(int i=-5;i<=5;i++){
            int x=120+19*i;bookIcon(1+wrap(bookID-1+i,LastItem),x,82);
            if(!i)border(x-8,74,17,17,yellow);
        }
        title(97,tr("0-9 Номер   Q G Сдвиг на 100","0-9 ID   Q G SKIP 100"),sky);
        title(108,tr("E Создание  F Применение","E RECIPE  F USED IN"),white);
        title(119,tr("Tab Текст   B Бестиарий   Y Выход","TAB TEXT   B BESTIARY   Y CLOSE"),mint);return;
    }
    const char* tabs[]={tr("Доступно","CRAFTABLE"),tr("Создание","RECIPE"),tr("Применение","USED IN"),tr("Все рецепты","ALL RECIPES")};
    heading(tabs[formulaMode]);num(13,9,matchCount?menu+1:0);num(197,9,matchCount);
    if(!matchCount){title(52,tr("Нет подходящих рецептов","NO MATCHING RECIPES"));title(91,tr("C Список   Esc Назад","C LIST   ESC BACK"),mint);return;}
    auto& r=selectedFormula;
    bookIcon(r.result.id,22,32);num(32,29,r.result.n);oneLine(56,29,definition(r.result.id).name[s.en],28,ready(r)?mint:yellow);
    const char* bench=r.condition==1?tr("Вода","WATER"):r.condition==2?tr("Мед","HONEY"):r.station<0?tr("Вручную","BY HAND"):r.station==26?tr("Алтарь","ALTAR"):r.bench?definition(r.bench).name[s.en]:"STATION";
    oneLine(15,43,bench,35,(r.condition==1?waterNear:r.condition==2?honeyNear:r.station<0||benches[r.station])?mint:scarlet);
    for(int i=0;i<r.n;i++){
        int x=15+i*17;bookIcon(r.in[i].id,x+7,63);border(x,55,16,16,i==ingredient?yellow:stock[r.in[i].id]>=r.in[i].n?mint:scarlet);
    }
    auto a=r.in[ingredient];oneLine(15,77,definition(a.id).name[s.en],26,white);
    num(173,77,stock[a.id],stock[a.id]>=a.n?mint:scarlet);text(198,77,"/");num(205,77,a.n);
    title(90,tr("A D Рецепт  W S Материал  F Поиск","A D RECIPE  W S MATERIAL  F LOOK UP"),sky);
    title(101,tr("E Создать  C Фильтр  Q G Страница","E MAKE   C FILTER   Q G PAGE"),mint);
}
void draw(){
    if(page==Play||page==Dead||page==Victory||page==Paused)scene();
    else backdrop(Forest,int(anim*12),10);
    switch(page){
    case Book:case Workshop:case Details:case Bestiary:bookScreen();break;
    case Title:
        pic(logoPic,26,3+int(anim*2)%2);
        line(0,66,tr("Играть","PLAY"));line(1,80,tr("Настройки","SETTINGS"));
        line(2,94,tr("Управление","CONTROLS"));line(3,108,tr("Выход","EXIT"));
        shadow(4,125,"ADV 0.2.0",paper);shadow(198,125,s.en?"EN":"RU",sky);break;
    case Slots:
        heading(tr("Персонаж и мир","PLAYER AND WORLD"));
        for(int i=0;i<3;i++){
            int y=25+i*29;
            fill(12,y,216,25,menu==i?blue:ink);if(menu==i)border(12,y,216,25,yellow);
            num(18,y+9,i+1);auto a=saves[i];
            if(!a.seq)text(37,y+9,tr("Создать мир","CREATE WORLD"),mint);
            else{
                text(37,y+4,a.seed?tr("Мир","WORLD"):"TUTORIAL",sky);if(a.seed)num(82,y+4,a.seed);
                text(37,y+15,tr("День","DAY"));num(70,y+15,a.day);pic(redHeart,157,y+8);num(170,y+9,a.hp);
            }
        }
        title(117,tr("Enter Играть   R Заменить","ENTER PLAY    R REPLACE"),sky);break;
    case Confirm:
        heading(tr("Заменить мир?","REPLACE WORLD?"));title(48,tr("Прогресс слота будет потерян","SLOT PROGRESS WILL BE LOST"),scarlet);
        title(82,tr("Enter Да   Esc Назад","ENTER YES   ESC BACK"));break;
    case Create:
        heading(tr("Новый мир","NEW WORLD"));
        line(0,29,worldSeed?tr("Свой мир","CUSTOM SEED"):"TUTORIAL");
        if(worldSeed)num(100,43,worldSeed,mint);else title(43,tr("Из APK   4200 X 1200","FROM APK   4200 X 1200"),mint);
        line(1,58,tr("Персонаж","CHARACTER"));
        for(int i=0;i<3;i++){pic(heroPics+12*i,72+i*40,72);if(i==buildStyle)border(69+i*40,70,25,30,yellow);}
        title(106,tr("A D Выбор   0-9 Зерно   R Сброс","A D SELECT   0-9 SEED   R RESET"),sky);
        title(118,tr("Enter Начать","ENTER START"),mint);break;
    case Options:
        heading(tr("Настройки","SETTINGS"));line(0,31,s.en?"ENGLISH":"Русский");
        line(1,51,tr("Музыка","MUSIC"));num(185,51,s.music);line(2,71,tr("Звуки","SOUNDS"));num(185,71,s.volume);
        line(3,91,s.hints?tr("Подсказки вкл","HINTS ON"):tr("Подсказки выкл","HINTS OFF"));
        title(117,tr("A D Изменить   Esc Назад","A D CHANGE   ESC BACK"),sky);break;
    case Paused:
        shade(0,0,W,H);panel(24,12,192,111);title(19,tr("Пауза","PAUSED"),sky);
        line(0,35,tr("Продолжить","RESUME"));line(1,49,tr("Боссы","BOSSES"));line(2,63,tr("Настройки","SETTINGS"));
        line(3,77,tr("Управление","CONTROLS"));line(4,91,tr("Сохранить","SAVE"));line(5,105,tr("Запись и выход","SAVE AND QUIT"));break;
    case Help:helpScreen();break;
    case Stash:case Pack:case Craft:inventoryScreen();break;
    case Atlas:mapScreen();break;
    case Journal:journal();break;
    case Shop:
        heading(residentName(npc));
        icon(Coin,19,12);num(28,9,s.coins);
        if(npc!=2)for(int i=0;i<shopCount();i++){
            int y=25+i%8*11;oneLine(16,y,definition(shopKey(i)).name[s.en],27,menu==i?yellow:white);num(188,y,shopCost(i),gold);
        }else{title(50,tr("Восстановить здоровье","RESTORE LIFE"));num(106,70,max(1,(s.maxhp-s.hp)*10),gold);}
        title(118,tr("Enter Купить    Esc Назад","ENTER BUY    ESC BACK"),mint);break;
    case Dead:
        shade(0,0,W,H);center(45,tr("Вы погибли","YOU DIED"),scarlet,120,2);
        title(72,tr("Потеряна половина монет","DROPPED HALF YOUR COINS"));num(115,89,int(deathTime+.999f));break;
    case Ending:
        shade(0,0,W,H);pic(bossArt(17)+2,94,5);
        title(73,tr("Лунный лорд повержен","MOON LORD DEFEATED"),yellow);
        title(88,tr("Мир спасен","THE WORLD IS SAFE"),mint);
        title(113,tr("Enter Вернуться в мир","ENTER RETURN TO WORLD"),sky);break;
    case Victory:
        panel(24,34,192,69);title(44,tr("Победа!","VICTORY!"),mint);title(61,bossName(menu),yellow);
        title(81,menu==5?tr("Открыт сложный режим","HARDMODE UNLOCKED"):tr("Enter Продолжить","ENTER CONTINUE"),sky);break;
    case Quit:heading("BINDECK");title(57,tr("Выйти в загрузчик?","RETURN TO LOADER?"));title(85,"ENTER / ESC",mint);break;
    case Failure:heading(tr("Ошибка карты памяти","SD CARD ERROR"));title(47,"GAMES/TER   FAT32",scarlet);
        title(65,tr("Проверь файлы и запись","CHECK FILES AND WRITE ACCESS"));title(97,"ESC",sky);break;
    default:break;
    }
    if(toast>0&&page!=Failure){
        int len=strlen(note)*6;shade(116-len/2,108,len+8,12);title(110,note,yellow);
    }
}
