const char* tr(const char* ru,const char* en){return opt.en?en:ru;}
const char* item(int i){
    static const char* names[][2]={
        {"МОЛОТОК","HAMMER"},{"КУСАЧКИ","CUTTING PLIERS"},{"КЛЮЧ ОТ ЗАМКА","PADLOCK KEY"},
        {"ГЛАВНЫЙ КЛЮЧ","MASTER KEY"},{"КОД","PADLOCK CODE"},{"БАТАРЕЙКА","BATTERY"},
        {"КЛЮЧ ОТ МАШИНЫ","CAR KEY"},{"АККУМУЛЯТОР","CAR BATTERY"},{"ДЕТАЛЬ МОТОРА","ENGINE PART"},
        {"СВЕЧА","SPARK PLUG"},{"ГАЕЧНЫЙ КЛЮЧ","WRENCH"},{"БЕНЗИН","GASOLINE"},
        {"РЖАВЫЙ КЛЮЧ","RUSTY KEY"},{"БОЛТОРЕЗ","CHAIN CUTTER"},{"ШТУРВАЛ","WHEEL CRANK"},
        {"АРБАЛЕТ","CROSSBOW"},{"КЛЮЧ ОТ СЕЙФА","SAFE KEY"},{"ОРУЖЕЙНЫЙ КЛЮЧ","WEAPON KEY"},
        {"МИШКА","TEDDY"},{"КАПКАН","BEAR TRAP"},{"МЯСО","MEAT"},{"КОРМ","BIRD SEED"},
        {"РУЧКА КОЛОДЦА","WINCH HANDLE"},{"ДЫНЯ","MELON"},{"КЛЮЧ ОТ ДОМИКА","PLAYHOUSE KEY"},
        {"ШЕСТЕРНЯ 1","COGWHEEL 1"},{"ШЕСТЕРНЯ 2","COGWHEEL 2"},{"ЧАСТЬ РУЖЬЯ 1","SHOTGUN PART 1"},
        {"ЧАСТЬ РУЖЬЯ 2","SHOTGUN PART 2"},{"ЧАСТЬ РУЖЬЯ 3","SHOTGUN PART 3"},{"ОСОБЫЙ КЛЮЧ","SPECIAL KEY"},
        {"ПАЛКА","WOODEN STICK"},{"ПУЛЬТ","REMOTE CONTROL"},{"КНИГА","BOOK"},{"РУЖЬЕ","SHOTGUN"}
    };return names[i][opt.en];
}
const char* target(int i){
    if(i<NI)return item(i);
    if(i<NI+17||i>=137)return g.opened&doorBit(doorIndex(i))?tr("ЗАКРЫТЬ","CLOSE"):tr("ОТКРЫТЬ","OPEN");
    if(i>=100)return tr("ПРОХОД","PASSAGE");
    static const char* names[][2]={
        {"ВХОДНАЯ ДВЕРЬ","FRONT DOOR"},{"МАШИНА","CAR"},{"ВЫХОД ИЗ ТОННЕЛЯ","TUNNEL EXIT"},
        {"СЕЙФ","SAFE"},{"ОРУЖЕЙНЫЙ ШКАФ","WEAPON LOCKER"},{"КОЛОДЕЦ","WELL"},{"ГИЛЬОТИНА","GUILLOTINE"},
        {"ИГРОВОЙ ДОМИК","PLAYHOUSE"},{"ВЕРСТАК","WORKBENCH"},{"ВОРОНА","CROW"},{"ПАУК","SPIDER"},
        {"КОЛЫБЕЛЬ","CRIB"},{"КНИЖНАЯ ПОЛКА","BOOKSHELF"},{"ПУЛЬТ ВОРОТ","GARAGE SWITCH"},
        {"СПРЯТАТЬСЯ","HIDE"},{"ВЫЛЕЗТИ","GET OUT"},{"ЩИТОК","BREAKER BOX"},{"ЛЮК","HATCH"}
    };return names[i-60][opt.en];
}
const char* levelName(int i){
    static const char* names[][2]={{"ПРАКТИКА","PRACTICE"},{"ЛЕГКО","EASY"},{"ОБЫЧНО","NORMAL"},{"СЛОЖНО","HARD"},{"ЭКСТРИМ","EXTREME"}};
    return names[i][opt.en];
}
const char* themeName(int i){
    static const char* names[][2]={{"ОБЫЧНАЯ","CLASSIC"},{"ХЭЛЛОУИН","HALLOWEEN"},{"РОЖДЕСТВО","CHRISTMAS"},{"КОШМАР","NIGHTMARE"}};
    return names[i][opt.en];
}
const char* label(int i){
    static const char* names[][2]={
        {"НАЧАТЬ","CONTINUE"},{"СЛОЖНОСТЬ","DIFFICULTY"},{"ТЕМА","GAME THEME"},{"ТЕМНОТА","DARKER"},
        {"ДОП. ЗАМКИ","EXTRA LOCKS"},{"МУЗЫКА","MUSIC"},{"ЗВУКИ","SOUNDS"},{"КАМЕРА","SENSITIVITY"},
        {"ГРАФИКА","QUALITY"},{"ЯЗЫК","LANGUAGE"},{"НАЗАД","BACK"},{"ПРОДОЛЖИТЬ","RESUME"},
        {"СОХРАНИТЬ","SAVE GAME"},{"ПОДСКАЗКА","HINT"},{"УПРАВЛЕНИЕ","CONTROLS"},{"В МЕНЮ","MAIN MENU"},
        {"НОВАЯ ИГРА","NEW GAME"},{"ЗАГРУЗИТЬ","LOAD GAME"},{"ГАЛЕРЕЯ","GALLERY"},{"ВЫХОД","QUIT"},
        {"МОДЕЛИ","MODELS"},{"ТЕКСТУРЫ","TEXTURES"},{"АНИМАЦИИ","ANIMATIONS"},{"ПЕРСОНАЖИ","CHARACTERS"}
    };return names[i][opt.en];
}
const char* hintLine(int i){
    static const char* lines[][2]={
        {"W/S ХОДЬБА   A/D ПОВОРОТ","W/S MOVE   A/D TURN"},
        {"Q/G ШАГ ВБОК   I/K ВЗГЛЯД","Q/G STRAFE   I/K LOOK"},
        {"E ВЗЯТЬ / ПРИМЕНИТЬ / ОТКРЫТЬ","E TAKE / USE / OPEN"},
        {"F БРОСИТЬ   C ПРИСЕСТЬ","F DROP   C CROUCH"},
        {"ПРОБЕЛ ВЫСТРЕЛ   R ПЕРЕЗАРЯДКА","SPACE FIRE   R RELOAD"},
        {"TAB МАРШРУТ    P СОХРАНИТЬ","TAB ROUTE   P SAVE"},
        {"BACKSPACE ПАУЗА    ENTER ВЫБОР","BACKSPACE PAUSE   ENTER SELECT"},
        {"НЕ ШУМИ. ПРЯЧЬСЯ ПОД КРОВАТЬЮ.","BE QUIET. HIDE UNDER A BED."},
        {"У ТЕБЯ ПЯТЬ ДНЕЙ.","YOU HAVE FIVE DAYS."},
        {"ВЫБИРАЙСЯ ЧЕРЕЗ ГЛАВНУЮ ДВЕРЬ,","ESCAPE THROUGH THE FRONT DOOR,"},
        {"ПОЧИНИ МАШИНУ ИЛИ НАЙДИ ТОННЕЛЬ.","FIX THE CAR OR FIND THE TUNNEL."},
        {"ОНА СЛЫШИТ ПАДЕНИЕ ПРЕДМЕТОВ.","SHE HEARS OBJECTS FALL."},
        {"ПРОВЕРЯЙ ШКАФЫ И СЕЙФ.","CHECK THE LOCKERS AND THE SAFE."},
        {"TAB ПОКАЖЕТ ПУТЬ К ЦЕЛИ.","TAB SHOWS THE WAY TO A GOAL."}
    };return lines[i][opt.en];
}
