constexpr const char* names[]={"SPRINGTRAP","SPRINGTRAP","PHANTOM FOXY","PHANTOM BB","PHANTOM CHICA","PHANTOM FREDDY","PHANTOM PUPPET"};
const char* titleRow(int i){
    const char* ru[]={"НОВАЯ ИГРА","ПРОДОЛЖИТЬ","КОШМАР","ДОПОЛНИТЕЛЬНО","НАСТРОЙКИ","УПРАВЛЕНИЕ","ВЫХОД"};
    const char* en[]={"NEW GAME","CONTINUE","NIGHTMARE","EXTRA","OPTIONS","CONTROLS","QUIT"};
    return s.en?en[i]:ru[i];
}
bool locked(int i){return (i==1&&!s.started)||((i==2||i==3)&&!(s.stars&1));}
void newGame(){
    s.night=1;s.started=1;s.secrets=0;s.cheats=0;save();
    audioOff();enter(Ad);music(20);
}
void option(int dir){
    switch(menu){
    case 0:s.en^=1;break;
    case 1:s.subs^=1;break;
    case 2:s.calls^=1;break;
    case 3:s.vol=wrap(s.vol+dir,9);break;
    case 4:s.music=wrap(s.music+dir,9);break;
    case 5:s.hints^=1;break;
    case 6:s.flash^=1;break;
    case 7:save();title(4);break;
    }
    play(74);
}
void handle(unsigned t,float dt){
    bool ok=confirm(t),back=t&Pause;
    switch(page){
    case Intro:if(ok||age>3)title(s.started?1:0);break;
    case Title:
        navigate(t,7);
        if(back)menu=6;
        if(ok){
            if(locked(menu)){say(menu==1?tr("НЕТ СОХРАНЕНИЯ","NO SAVED NIGHT"):tr("ПРОЙДИ НОЧЬ 5","COMPLETE NIGHT 5"));break;}
            switch(menu){
            case 0:if(s.started)enter(Confirm,1);else newGame();break;
            case 1:ready(s.night);break;
            case 2:ready(6);break;
            case 3:enter(Extras);break;
            case 4:enter(Options);break;
            case 5:helpBack=Title;enter(Help);break;
            case 6:enter(Quit,1);break;
            }
        }break;
    case Confirm:case Quit:
        navigate(t,2);
        if(back||(ok&&menu))title(page==Quit?6:0);
        else if(ok){
            if(page==Confirm)newGame();
            else{
#ifdef __XTENSA__
                software_reset();
#else
                title();
#endif
            }
        }break;
    case Ad:if(ok||back||age>16)ready(1);break;
    case Ready:if(ok||age>3.9f)beginNight();break;
    case Paused:
        navigate(t,4);
        if(back||(ok&&!menu))enter(Night,selected);
        else if(ok&&menu==1){helpBack=Paused;enter(Help);}
        else if(ok&&menu==2)ready(night);
        else if(ok)title(1);
        break;
    case Help:
        if(back||(ok&&menu==1)){if(helpBack==Title)title(5);else enter(Paused,1);}
        else if(ok||t&(Left|Right|Gas|Brake))menu^=1;
        break;
    case Options:
        if(back){save();title(4);}
        else if(t&(Left|Right)||ok)option(t&Left?-1:1);
        else navigate(t,8);
        break;
    case Extras:
        navigate(t,5);
        if(back||(ok&&menu==4))title(3);
        else if(ok){
            kind=menu;
            if(!menu||menu==2)enter(Gallery);
            else if(menu==1)enter(ArcadeList);
            else if(s.stars&4)enter(Cheats);
            else say(tr("ПРОЙДИ КОШМАР","COMPLETE NIGHTMARE"));
        }break;
    case ArcadeList:
        navigate(t,6);
        if(back)enter(Extras,1);
        else if(ok)arcade(menu,true);
        break;
    case Cheats:
        navigate(t,4);
        if(back){save();enter(Extras,3);}
        else if(ok)s.cheats^=1<<menu;
        break;
    case Gallery:
        navigate(t,7);
        if(back)enter(Extras,kind);
        else if(ok&&kind==2)attack(menu,true);
        break;
    case Scare:
        if(age>=scareLength()||(showcase&&back)){
            if(showcase){enter(Gallery,variant);showcase=false;channels[2]={};}
            else if(variant<3){enter(Lost);music(68);}
            else{enter(Night);g.flash=.12f;g.blackout=1.5f;fault(4);}
        }break;
    case Lost:
        if(back)title(1);
        else if(ok)ready(night);
        else if(age>6){if(roll(50)==0)enter(Rare,roll(3));else title(1);}
        break;
    case Rare:if(age>1.1f||ok)title(1);break;
    case Won:if(age>7||(age>.5f&&ok))afterShift();break;
    case Ending:case Fire:if(ok||back||age>40)title(1);break;
    default:break;
    }
}
void row(int i,int y,const char* str,int x=36,bool disabled=false){
    if(menu==i)text(x-17,y,">>",green);
    text(x,y,str,disabled?dim:menu==i?green:white);
}
void heading(const char* label){
    backdrop(3199);center(10,label,green);fill(17,21,206,1,0x5347);
}
void help(){
    heading(menu?tr("КАК ВЫЖИТЬ   2/2","SURVIVAL   2/2"):tr("УПРАВЛЕНИЕ   1/2","CONTROLS   1/2"));
    const char* ru[]={"A/D     ОСМОТРЕТЬ ОФИС","TAB     МОНИТОР / ЗАКРЫТЬ","1-0     КАМЕРА 01-10","F       КАМЕРЫ / ШАХТЫ","1-5     ШАХТА 11-15","E       ПРИМАНКА / ЗАКРЫТЬ ШАХТУ","R       СИСТЕМЫ. W/S И ENTER","T       ОТКЛЮЧИТЬ ЗВОНОК","X       СЕКРЕТЫ    ESC ПАУЗА",
      "ДОЖИВИ ДО 6 УТРА.","ВКЛЮЧИ ГОЛОС В СОСЕДНЕЙ КОМНАТЕ,","ЧТОБЫ УВЕСТИ СПРИНГТРАПА.","СЛЫШИШЬ СКРЕЖЕТ? ПРОВЕРЬ ШАХТЫ.","МОЖНО ЗАКРЫТЬ ТОЛЬКО ОДНУ.","ПРИ СБОЕ ЖМИ R И ЧИНИ СИСТЕМУ.","УВИДЕЛ ФАНТОМА? СМЕНИ КАМЕРУ.","НЕ СМОТРИ НА ФРЕДДИ В ОКНЕ.","ПРОВЕРЬ ПЛАКАТ НА КАМЕРЕ 08."};
    const char* en[]={"A/D     LOOK AROUND","TAB     MONITOR / CLOSE","1-0     CAMERA 01-10","F       CAMERAS / VENTS","1-5     VENT 11-15","E       LURE / SEAL VENT","R       SYSTEMS. W/S AND ENTER","T       MUTE CALL","X       SECRETS    ESC PAUSE",
      "SURVIVE UNTIL 6 AM.","PLAY AUDIO IN AN ADJACENT ROOM","TO DRAW SPRINGTRAP AWAY.","HEAR SCRAPING? CHECK THE VENTS.","ONLY ONE VENT CAN BE SEALED.","PRESS R TO REBOOT FAILED SYSTEMS.","PHANTOM ON SCREEN? SWITCH CAMS.","AVOID WATCHING FREDDY PASS BY.","CHECK THE POSTER IN CAM 08."};
    for(int i=0;i<9;i++)text(10,28+i*10,(s.en?en:ru)[menu*9+i],white);
    center(123,menu?tr("ENTER НАЗАД","ENTER BACK"):tr("ENTER ДАЛЬШЕ","ENTER NEXT"),green);
}
void drawTitle(){
    int k=int(age*15)%61;backdrop(titleFrames[k<5?k:0]);snow(s.flash?520:70);
    for(int i=0;i<4;i++)if(s.stars&(1<<i))image(840,174+15*i,5,14,13);
    text(11,7,"FIVE NIGHTS AT",white);text(11,17,"FREDDY'S",white,2);text(113,17,"3",green,2);
    for(int i=0;i<7;i++)row(i,40+i*12,titleRow(i),24,locked(i));
    if(s.started){text(99,52,tr("НОЧЬ","NIGHT"),dim);num(134,52,s.night,green);}
    if(s.cheats)text(187,121,"MODS ON",gold);
    if(s.flash)shade(0,int(age*32)%135,240,2);
}
void preferences(){
    heading(titleRow(4));
    const char* ru[]={"ЯЗЫК","СУБТИТРЫ","ЗВОНКИ","ЗВУК","МУЗЫКА","ПОДСКАЗКИ","ВСПЫШКИ","НАЗАД"};
    const char* en[]={"LANGUAGE","SUBTITLES","PHONE CALLS","SOUND","MUSIC","HINTS","FLASHES","BACK"};
    int val[]={s.en,s.subs,s.calls,s.vol,s.music,s.hints,s.flash};
    for(int i=0;i<8;i++){
        int y=29+i*13;row(i,y,(s.en?en:ru)[i]);
        if(i==3||i==4){
            for(int j=0;j<8;j++)fill(155+8*j,y,6,7,j<val[i]?green:dim);
        }else if(i<7)text(161,y,i==0?(s.en?"ENGLISH":"РУССКИЙ"):val[i]?tr("ВКЛ","ON"):tr("ВЫКЛ","OFF"),mint);
    }
}
void bonus(){
    heading(titleRow(3));
    if(page==Extras){
        const char* ru[]={"АНИМАТРОНИКИ","МИНИ-ИГРЫ","СКРИМЕРЫ","МОДИФИКАТОРЫ","НАЗАД"};
        const char* en[]={"ANIMATRONICS","MINIGAMES","JUMPSCARES","CHEATS","BACK"};
        for(int i=0;i<5;i++)row(i,33+i*18,(s.en?en:ru)[i],33,i==3&&!(s.stars&4));
        fit(283,66,103,182,77);
    }else if(page==ArcadeList){
        for(int i=0;i<6;i++)row(i,30+i*15,games[i],23);
        if(menu<5)image(203+menu+(menu>=3),140,40,96,72);
        else mid(21,27,54,190,75);
        center(123,tr("ТРЕНИРОВКА    ENTER ИГРАТЬ","PRACTICE    ENTER PLAY"),mint);
    }else if(page==Cheats){
        const char* ru[]={"БЫСТРЫЕ НОЧИ","РАДАР","АГРЕССИЯ","БЕЗ СБОЕВ"};
        const char* en[]={"FAST NIGHTS","RADAR","AGGRESSIVE","NO ERRORS"};
        for(int i=0;i<4;i++){row(i,38+i*19,(s.en?en:ru)[i]);border(184,36+i*19,12,12,dim);
            if(s.cheats&(1<<i))image(352,183,35+i*19,15,14);}
    }else{
        if(kind==2){image(1500+menu*50+counts[menu]*3/4,42,26,156,88);stripe(121,tr("A/D ВЫБОР    ENTER СКРИМЕР","A/D SELECT    ENTER PLAY"));}
        else {fit(gallery[menu],148,91,120,71);center(122,names[menu],white);}
        num(19,54,menu+1,green);text(25,54,"/7",dim);text(15,76,"<",green);text(219,76,">",green);
    }
}
void draw(){
    fill(0,0,W,H,0);
    switch(page){
    case Intro:
        center(34,"FNAF 3",green,120,2);
        center(62,tr("ВСПЫШКИ СВЕТА, ГРОМКИЕ ЗВУКИ","FLASHING LIGHTS, LOUD NOISES"),white);
        center(74,tr("И РЕЗКИЕ СКРИМЕРЫ","AND JUMPSCARES"),white);
        center(109,"ENTER",dim);break;
    case Title:drawTitle();break;
    case Confirm:case Quit:
        heading(page==Quit?tr("ВЫЙТИ В DECKDUO?","QUIT TO DECKDUO?"):tr("НАЧАТЬ С ПЕРВОЙ НОЧИ?","START FROM NIGHT ONE?"));
        if(page==Confirm)center(37,tr("ПРОГРЕСС НОЧЕЙ И СЕКРЕТЫ СБРОСЯТСЯ","NIGHT AND SECRET PROGRESS WILL RESET"),scarlet);
        row(0,61,tr("ДА","YES"),104);row(1,80,tr("НЕТ","NO"),104);break;
    case Options:preferences();break;
    case Help:help();break;
    case Paused:
        heading(tr("ПАУЗА","PAUSED"));
        row(0,35,tr("ПРОДОЛЖИТЬ","RESUME"));row(1,56,titleRow(5));
        row(2,77,tr("НАЧАТЬ НОЧЬ ЗАНОВО","RESTART NIGHT"));row(3,98,tr("ГЛАВНОЕ МЕНЮ","MAIN MENU"));break;
    case Extras:case Cheats:case ArcadeList:case Gallery:bonus();break;
    case Ad:notice(90);break;
    case Fire:notice(91);break;
    case Ready:{
        constexpr int cards[]={1098,837,838,842,843,844};
        if(s.en)mid(cards[night-1],111,48);
        else {center(46,"12:00 AM",white,120,2);char t[]="НОЧЬ 0";t[5]+=night;center(72,t,white,120,2);}
        if(age<.4f&&s.flash)snow(2500);break;}
    case Night:live();break;
    case Won:mid(morning[min(6,int(age*4))],139,27);if(age>1)for(int k=0;k<75;k++)fill(k*43%238,(k*79+int(age*55))%135,2,2,k&1?green:white);break;
    case Arcade:drawArcade();break;
    case Follow:drawFollow();break;
    case Scare:drawScare();break;
    case Lost:
        snow(age<1&&s.flash?12000:510);mid(156,139,39);
        stripe(116,tr("ENTER ПОВТОР    ESC МЕНЮ","ENTER RETRY    ESC MENU"));break;
    case Rare:backdrop(menu==0?225:menu==1?228:252);break;
    case Ending:backdrop(s.secrets&32?172:346);
        if(!s.en)stripe(31,s.secrets&32?"КОНЕЦ":"ПЛОХАЯ КОНЦОВКА");break;
    }
    if(toast>0)stripe(111,note,gold);
    if(badSave)stripe(1,tr("ОШИБКА СОХРАНЕНИЯ","SAVE ERROR"),scarlet);
}
