// The build step encodes uppercase Cyrillic as single-byte LCD glyphs.
struct Label {const char *en,*ru;const char* get()const{return russian?ru:en;}};
const char* tr(const char* en,const char* ru){return russian?ru:en;}
constexpr Label names[]={
    {"CENTRIFUGE","ЦЕНТРИФУГА"},{"REPLICATOR","РЕПЛИКАТОР"},{"AMPLIFIER","УСИЛИТЕЛЬ"},
    {"DRUG TEST","ТЕСТ"},{"EXTRACTOR","ЭКСТРАКТОР"},{"MOUTH CLAMP","ЗАЖИМ"},{"HAMMER","МОЛОТОК"},
    {"HEAL VACCINE","СЫВОРОТКА"},{"LOBOTOMY","ЛОБОТОМИЯ"},{"PLIERS","ЩИПЦЫ"},
    {"PRESCRIPTION","РЕЦЕПТ"},{"SHOCK THERAPY","ШОКЕР"},{"MINT","МЯТА"},{"SWAP","ОБМЕН"},{"VACCINE","ВАКЦИНА"}
};
constexpr Label tips[]={
    {"FLIP PLACEBO AND DEATH","МЕНЯЕТ ПЛАЦЕБО И ЯД МЕСТАМИ"},
    {"COPY A RANDOM RIVAL ITEM TWICE","ДВЕ КОПИИ СЛУЧАЙНОЙ ВЕЩИ ВРАГА"},
    {"DOUBLE THE PILL SHIELD EFFECT","УДВАИВАЕТ ЭФФЕКТ ДЛЯ ЩИТА"},
    {"REVEAL IF A PILL IS DEADLY","ПОКАЖЕТ ЕСТЬ ЛИ В ТАБЛЕТКЕ ЯД"},
    {"LOSE 1 HP / RIVAL MAX SHIELD -1","-1 ЖИЗНЬ / ВРАГУ -1 МАКС. ЩИТ"},
    {"MAKE THE RIVAL TAKE A PILL","ВРАГ ПРИМЕТ ВАШУ ТАБЛЕТКУ"},
    {"DESTROY ONE PILL","РАЗБИТЬ ОДНУ ТАБЛЕТКУ"},
    {"NEXT PILL / HEART LOSS BECOMES HEAL","ЯД В СЛЕДУЮЩЕЙ ТАБЛЕТКЕ ЛЕЧИТ"},
    {"MAX SHIELD +1 / NEED A HAMMER","МАКС. ЩИТ +1 / НУЖЕН МОЛОТОК"},
    {"RIVAL SHIELD -1","ЩИТ ПРОТИВНИКА -1"},
    {"ADD A PLACEBO FOR YOUR NEXT GOAL","ДОБАВИТЬ ПЛАЦЕБО ДЛЯ ЦЕПОЧКИ"},
    {"REFILL YOUR SHIELD","ПОЛНОСТЬЮ ВОССТАНОВИТЬ ЩИТ"},
    {"END YOUR TURN","ПРОПУСТИТЬ ХОД"},
    {"TRADE THIS FOR A RIVAL ITEM","ОБМЕНЯТЬ НА ПРЕДМЕТ ВРАГА"},
    {"INVERT NEXT PILL SHIELD EFFECT","СМЕНИТЬ ЗНАК ЭФФЕКТА ДЛЯ ЩИТА"}
};
constexpr Label mods[]={
    {"COIN TOSS","МОНЕТА"},{"EXTRACTOR","ЭКСТРАКТОР"},{"MOUTH CLAMP","ЗАЖИМ"},
    {"RANDOM PILL ORDER","СЛУЧАЙНАЯ РАЗДАЧА"},{"TRAY REROLL","СМЕНА ЛОТКА"},{"PILL TRACKER","ЦЕПОЧКИ ТАБЛЕТОК"},
    {"RIVAL HP +1","ВРАГУ +1 ЖИЗНЬ"},{"LOBOTOMY","ЛОБОТОМИЯ"},{"SHOCK THERAPY","ШОКЕР"},
    {"HEAL VACCINE","СЫВОРОТКА"},{"AMPLIFIER","УСИЛИТЕЛЬ"},{"PRESCRIPTION","РЕЦЕПТ"},
    {"CENTRIFUGE","ЦЕНТРИФУГА"},{"RIVAL SHIELD +1","ВРАГУ +1 ЩИТ"}
};
constexpr Label menuText[]={{"START TRIAL","ИСПЫТАНИЕ"},{"MODIFIERS","МОДИФИКАТОРЫ"},{"HOW TO PLAY","КАК ИГРАТЬ"},{"STATISTICS","СТАТИСТИКА"}};
constexpr Label hints[][6]={
    {{"STAY ALIVE LONGER THAN YOUR RIVAL","ПЕРЕЖИВИТЕ СОПЕРНИКА"},
     {"A/D SELECT / ENTER TAKE PILL","A/D ВЫБОР / ENTER ПРИНЯТЬ"},
     {"POISON TAKES ONE HEART","ЯД ОТНИМАЕТ ЖИЗНЬ"},
     {"PLACEBO CHANGES YOUR SHIELD","ПЛАЦЕБО МЕНЯЕТ ЩИТ"},
     {"EMPTY SHIELD COSTS ONE HEART","ПУСТОЙ ЩИТ ОТНИМАЕТ ЖИЗНЬ"},
      {"Q / LOOK AROUND   A/D / LEAN","Q / ОБЗОР   A/D / НАКЛОН"}},
    {{"TAKE TWO ITEMS FROM EACH TRAY","БЕРИТЕ ДВА ПРЕДМЕТА ИЗ ЛОТКА"},
     {"FIVE INVENTORY SLOTS","В ИНВЕНТАРЕ ПЯТЬ МЕСТ"},
     {"S / ITEMS   W / PILLS","S / ПРЕДМЕТЫ   W / ТАБЛЕТКИ"},
     {"USING AN ITEM KEEPS YOUR TURN","ПРЕДМЕТ НЕ ЗАВЕРШАЕТ ХОД"},
     {"MINT SKIPS YOUR TURN","МЯТА ПРОПУСКАЕТ ХОД"},
     {"TAB / INSPECT THE TABLE","TAB / СОСТАВ РАЗДАЧИ"}},
    {{"WINS UNLOCK TRIAL MODIFIERS","ПОБЕДЫ ОТКРЫВАЮТ МОДИФИКАТОРЫ"},
     {"TURN THEM ON IN THE MAIN MENU","ВКЛЮЧАЙТЕ ИХ В МЕНЮ"},
     {"R / NEW TRAY FOR ONE SHIELD","R / СМЕНА ЛОТКА ЗА ОДИН ЩИТ"},
     {"TRACKER / TAKE THREE IN ORDER","ЦЕПОЧКА / ТРИ ЦВЕТА ПО ПОРЯДКУ"},
     {"FIRST TO FINISH GAINS A HEART","КТО УСПЕЛ ПЕРВЫМ ПОЛУЧАЕТ ЖИЗНЬ"},
     {"THE GOAL RESETS FOR BOTH","НОВАЯ ЦЕПОЧКА ОБЩАЯ ДЛЯ ОБОИХ"}}
};
