constexpr int titleKeys[]={SYS_05BTN_TTL_000,SYS_05BTN_TTL_010,SYS_05BTN_TTL_005,SYS_05BTN_TTL_020,
    SYS_05BTN_TTL_061,SYS_05BTN_TTL_070,SYS_05BTN_TTL_030};
constexpr State pausePages[]={Status,Library,Rules,Souls,Drinks,Journal,Help,Awards,Finals,Settings,Title,Exit};
constexpr int pauseCount=sizeof pausePages/sizeof pausePages[0];
constexpr int settingsKeys[]={SYS_05BTN_SET_010,SYS_05BTN_SET_011,SYS_05BTN_SET_012,SYS_05BTN_SET_050,SYS_05BTN_SET_051,SYS_05BTN_SET_052};
constexpr int generalKeys[]={SYS_05BTN_SET_030,SYS_05BTN_SET_034,SYS_05BTN_SET_035,SYS_05BTN_SET_036};
int pauseMenu,pauseCursor,pauseScroll,bookIndex,travel[32],travelCount;
float pauseAge;
bool newChallenge;
Profile checkpoint;
void savePoint(){persist();checkpoint=p;}
void home(){
    voice={};sound={};roomID=-1;inCredits=false;enter(Title,p.active?1:0);
}
void nextBattle(){
    if(challenge()&&p.round>=99){trophy(28);run(CS_EVENT_CHALLENGE_100_00,Ending);return;}
    if(!challenge()&&p.round>=3){
        if(p.zone==3){run(CS_EVENT_230_00,Ending);return;}
        if((p.zone<2&&(p.keys&(1<<p.zone)))||(p.zone==2&&p.advanced)){
            p.zone++;p.round=0;p.atmosphere=p.zone;
            if(p.zone==2)p.keys&=~3;
            p.active=1;p.room=3;p.overkill=p.trip=0;savePoint();
            run(p.zone==1?CS_EVENT_040_01:p.zone==2?CS_EVENT_070_01:CS_EVENT_220_01,Deal);
            return;
        }
    }
    p.active=1;p.room=3;p.overkill=p.trip=0;savePoint();duel();
}
void newRun(int difficulty,bool hell){
    p.active=1;p.hard=difficulty;p.zone=p.atmosphere=hell?4:0;p.round=p.keys=p.drink=p.room=0;
    p.runEndings=p.advanced=p.paintings=p.spent=p.overkill=p.retry=0;p.lives=players[p.level][5];
    p.trip=p.morning=p.nightCount=p.fragment=p.everKeys=p.nextFree=0;p.memos|=1;
    p.nextCards=p.nextMax=p.nextReq=p.handBonus=p.maxBonus=p.freeChanges=p.boost=0;p.coinMult=1;
    p.openDrinks=hell?0x7f0:0;p.found[0]=p.found[1]=0;
    memset(p.rank,0,sizeof p.rank);memset(p.spirits,0,3);roomID=-1;
    p.room=3;savePoint();
    run(hell?CS_EVENT_CHALLENGE_000_00:CS_EVENT_000_00,Deal);
}
void result(){
    roomID=-1;
    if(!victory){
        if(you>=limit+10&&transfer==false&&forced==Double){run(CS_EVENT_END06_00,Ending);return;}
        if(!p.lives){run(CS_EVENT_020_00,Ending);return;}
        p.lives--;p.room=1;p.trip=you>=limit+10;p.memos|=8;spawnSouls();savePoint();run(CS_Search_StartFromLose,Explore);return;
    }
    if(challenge()&&p.round>=99){trophy(28);run(CS_EVENT_CHALLENGE_100_00,Ending);return;}
    if(p.zone==3&&p.round>=3){run(CS_EVENT_230_00,Ending);return;}
    if(p.zone==2&&p.round>=3){
        p.keys|=p.everKeys&3;
        if(kissed)p.fragment=1;
    }
    p.room=0;spawnSouls();savePoint();
    run(p.wins==1&&!p.overkill?CS_EVENT_010_00:CS_Battle_Win,Explore);
}
void continueRun(){
    roomID=-1;checkpoint=p;
    run(CS_Title_Continue,p.room==3?Deal:Explore);
}
void confirm(int key){
    confirmBack=state;oldMenu=menu;confirmKey=key;enter(Confirm,1);
}
void resumeGame(){state=paused;menu=pauseMenu;scroll=pauseScroll;age=pauseAge;voice={};}
void pauseGame(){
    paused=state;pauseAge=age;pauseMenu=menu;pauseScroll=scroll;
    enter(Paused);effect(Snd::openmenu);speak(Snd::sys_pose_000+1+randomN(5));
}
void openSettings(){
    settingsBack=state;before=p.opt;pauseCursor=menu;
    enter(Settings);speak(Snd::sys_settings_000+1+randomN(4));
}
void leaveSettings(bool apply){
    if(!apply)p.opt=before;
    english=p.opt.lang;quiet=p.opt.mute;
    if(apply){
        if(settingsBack==Paused){
            Profile current=p;p=checkpoint;p.opt=current.opt;persist();checkpoint=p;
            current.serial=p.serial;p=current;
        }else persist();
    }
    enter(settingsBack,pauseCursor);
}
void approved(){
    if(confirmKey==SYS_05BTN_TTL_071){
        auto opt=p.opt;auto serial=p.serial;p={};p.opt=opt;p.serial=serial;persist();persist();home();
    }else if(confirmKey==SYS_05BTN_TTL_080||confirmKey==SYS_05BTN_TTL_081)enter(newChallenge?Challenge:Difficulty);
    else if(confirmKey==SYS_05BTN_SET_060)leaveSettings(true);
    else if(confirmKey==SYS_05BTN_MNU_040){
        auto opt=p.opt;p=checkpoint;p.opt=opt;
        home();
    }else{enter(Exit);speak(Snd::sys_exit_000+1+randomN(3));}
}
const char* section(State s){
    switch(s){
    case Status:return tr("СОСТОЯНИЕ","STATUS");
    case Library:return word(SYS_05BTN_MNU_010);
    case Souls:return tr("ДУШИ","SOULS");
    case Drinks:return tr("НАПИТКИ","DRINKS");
    case Rules:return word(SYS_05BTN_ING_060);
    case Journal:return word(SYS_BAR_TIPS);
    case Help:return tr("КАК ИГРАТЬ","HOW TO PLAY");
    case Awards:return tr("ДОСТИЖЕНИЯ","TROPHIES");
    case Finals:return tr("КОНЦОВКИ","ENDINGS");
    case Past:return tr("ПРОШЛОЕ ФАММ","FEMME'S PAST");
    case Settings:return word(SYS_05BTN_MNU_011);
    case Title:return word(SYS_05BTN_MNU_012);
    case Exit:return word(SYS_05BTN_MNU_013);
    default:return "";
    }
}
void book(State s,State from){
    returnPage=from;bookIndex=menu;enter(s);
    if(s==Past)speak(voiceLines[past[0]]);
}
void cycle(int d,int count){
    if(d){menu=(menu+d+count)%count;age=0;scroll=0;effect(Snd::focusbutton);}
}
void titleInput(int d,bool ok,unsigned tap){
    if(d){
        constexpr int order[]={0,1,2,3,6,4,5};
        int i=0;while(order[i]!=menu)i++;
        menu=order[(i+d+7)%7];age=0;effect(Snd::focusbutton);
    }
    if(tap&Map){book(Help,Title);return;}
    if(tap&Pause){confirm(SYS_05BTN_TTL_090);return;}
    if(!ok)return;
    effect(Snd::clickbutton);
    switch(menu){
    case 0:case 2:newChallenge=menu==2;
        if(p.active)confirm(SYS_05BTN_TTL_080);else enter(newChallenge?Challenge:Difficulty);break;
    case 1:if(p.active)continueRun();else effect(Snd::error);break;
    case 3:openSettings();break;
    case 4:enter(Credits);break;
    case 5:confirm(SYS_05BTN_TTL_071);break;
    case 6:confirm(SYS_05BTN_TTL_090);break;
    }
}
void settingsInput(unsigned tap,int d,bool ok){
    if(state==Settings){
        cycle(d,6);
        if(tap&Pause){leaveSettings(false);return;}
        if(!ok)return;
        if(menu<3)enter(State(General+menu),menu==2?int(english):0);
        else if(menu==3){p.opt=defaults;p.opt.lang=english;quiet=false;}
        else if(menu==4)confirm(SYS_05BTN_SET_060);
        else leaveSettings(false);
        return;
    }
    if(tap&Pause){enter(Settings,state-General);return;}
    if(state==Language){
        cycle(d,2);
        if(ok){english=p.opt.lang=menu;enter(Settings,2);}return;
    }
    cycle(tap&Brake?1:tap&Gas?-1:0,4);
    int step=tap&Left?-1:(tap&Right)||ok?1:0;
    if(!step)return;
    u8* fields[]={&p.opt.quality,&p.opt.speed,&p.opt.sensitivity,&p.opt.invert,
        &p.opt.master,&p.opt.music,&p.opt.fx,&p.opt.voice};
    int count=state==Sound?6:menu==0?3:menu==3?2:4;
    auto& value=*fields[menu+(state==Sound?4:0)];
    value=(value+count+step)%count;effect(Snd::clickbutton);
    if(state==Sound&&menu==3)speak(Snd::sys_settings_000+1);
}
void bookInput(unsigned tap,int d,bool ok){
    if(tap&Pause){enter(returnPage,bookIndex);voice={};return;}
    int size=state==Library?10:state==Journal?16:state==Awards?35:state==Finals?11:state==Past?26:state==Help?8:state==Souls?54:state==Rules?19:state==Drinks?12:1;
    if(state==Library&&tap&(Gas|Brake))scroll=(scroll+((tap&Gas)?3:1))%4;
    else if(d||((state==Past||state==Help)&&ok)){
        cycle(d?d:1,size);if(state==Past)speak(voiceLines[past[menu]]);
    }else if(ok&&state==Finals&&(p.endings&(1<<menu))){endingID=menu;replay=true;enter(Ending);speak(endingVoices[endingID]);}
    else if(ok&&state==Journal&&menu==12&&p.nightSeen){enter(Past);speak(voiceLines[past[0]]);}
}
void travelList(){
    travelCount=0;
    for(int j=0;j<30;j++)if(visible(j))travel[travelCount++]=j;
}
void input(unsigned tap,unsigned keys,float dt){
    bool ok=tap&(Start|Hand);
    int d=tap&(Right|Brake)?1:tap&(Left|Gas)?-1:0;
    if(tap&SaveGame)english=p.opt.lang=!english;
    if(tap&CameraKey){quiet=p.opt.mute=!quiet;voice=sound={};}
    if(state==Title){titleInput(d,ok,tap);return;}
    if(state==Opening){
        auto a=art[Img::movie_t_prerender_op_en];
        if(ok||(tap&Pause)||age*a.fps>=a.frames)home();
        return;
    }
    if(state==Exit){
        if(ok||age>3){
#ifdef __XTENSA__
            software_reset();
#else
            home();
#endif
        }return;
    }
    if(state==Confirm){
        if(d)menu^=1;
        if((tap&Pause)||(ok&&menu))enter(confirmBack,oldMenu);
        else if(ok)approved();return;
    }
    if(state==Difficulty||state==Challenge){
        if(tap&Pause){home();return;}
        if(state==Difficulty)cycle(d,2);
        if(ok)newRun(menu,state==Challenge);return;
    }
    if(state>=Settings&&state<=Language){settingsInput(tap,d,ok);return;}
    if(state==Credits){
        if(d)age=max(0.f,age+d*4);
        if((tap&Pause)||ok||age>(creditCount+15)*.65f){
            if(inCredits){inCredits=false;enter(Chapter);stepEvent();}else home();
        }return;
    }
    if(state==Paused){
        if(tap&Pause){resumeGame();return;}
        cycle(d,pauseCount);
        if(ok){
            State next=pausePages[menu];
            if(next==Title)confirm(SYS_05BTN_MNU_040);
            else if(next==Exit)confirm(SYS_05BTN_MNU_041);
            else if(next==Settings)openSettings();else book(next,Paused);
        }return;
    }
    if(state>=Status&&state<=Rules){bookInput(tap,d,ok);return;}
    if(state==Ending){
        if(replay){if(ok||tap&Pause)enter(Finals,endingID);return;}
        cycle(d,p.active?3:2);
        if(ok){
            if(menu==0)home();
            else if(menu==1){
                if(endingID==10)newRun(0,true);
                else{
                    Profile history=p;p=checkpoint;p.serial=history.serial;p.endings=history.endings;
                    p.runEndings=history.runEndings;p.memos=history.memos;
                    p.awards[0]=history.awards[0];p.awards[1]=history.awards[1];
                    p.xp=history.xp;p.level=history.level;p.opt=history.opt;p.losses=history.losses;
                    if(p.room==3)nextBattle();else explore(p.room,false);
                }
            }
            else{p.room=0;explore(0,true);}
        }return;
    }
    if(state==Travel){
        travelList();cycle(d,travelCount);
        if(tap&Pause)enter(Explore);
        else if(ok){spot=travel[menu];enter(Explore);focusSpot(spot);interact();}
        return;
    }
    if(state==Soul){
        if(tap&Pause){enter(Explore);return;}
        cycle(d,2);
        if(ok){
            if(!menu){int id=p.spirits[spirit]-1;absorb(id);p.spirits[spirit]=0;flash(soulData[id][3]);savePoint();}
            enter(Explore);
        }return;
    }
    if(tap&Pause&&state!=Cards){pauseGame();return;}
    if(state==Explore)move(keys,tap,dt,ok);
    else if(state==Chapter)eventInput(d,ok,tap&Map);
    else battleInput(tap,d,ok);
}
void soundtrack(){
    int zone=min(4,int(p.atmosphere));
    if(state==Chapter)bgm(ev.music);
    else if(state==Title||state==Credits||state==Difficulty||state==Challenge)bgm(Snd::bgm010+1);
    else if(state>=Deal)bgm(musicTable[zone][1+(fam>=musicTable[zone][4])+(fam>=musicTable[zone][5])]);
    else if(state==Explore)bgm(musicTable[zone][0]);
    else if(music<0)bgm(Snd::bgm010+1);
}
void paintBook(){
    heading(section(state));box(6,23,228,93);
    if(state==Status){
        const int vals[]={p.level+1,baseLimit(),p.lives,players[p.level][4],handLimit()};
        for(int i=0;i<5;i++){text(13,30+12*i,word(SYS_05BTN_MNU_015+i));num(185,30+12*i,vals[i],rose);}
        for(int i=0;i<3;i++)if(p.keys&(1<<i))sprite(Img::key_silver+i,23+24*i,99);
        money(187,99);text(92,96,"XP");num(111,96,p.xp);
    }else{
        int title=0,desc=0,y=52;
        if(state==Help&&menu==7){
            label(tr("УПРАВЛЕНИЕ ADV","ADV CONTROLS"),30,120,36,rose);
            wrap(tr("W/S A/D - ХОДЬБА И ВЫБОР. Q/E - ЦЕЛЬ. TAB - КАРТА, ТРЮКИ ИЛИ ПРОПУСК СЦЕНЫ. R - ЗАМЕНА. ENTER - ПРИНЯТЬ. BACKSPACE - ПАУЗА. P - ЯЗЫК. V - ЗВУК.",
                "W/S A/D - WALK AND SELECT. Q/E - FOCUS. TAB - MAP, TRICKS OR SKIP SCENE. R - REROLL. ENTER - ACCEPT. BACKSPACE - PAUSE. P - LANGUAGE. V - AUDIO."),48,6);
        }else if(state==Drinks){
            auto a=bottles[menu];title=a[0];sprite(Img::drink10+menu,33,76);
            label(tr("КРЕПОСТЬ","STRENGTH"),49,121,16);signedNum(178,49,a[1],rose);
            if(a[2])label(word(tricks[a[2]-1][0]),69,144,26,rose);
            label(menu<4||p.openDrinks&(1<<menu)?tr("ОТКРЫТО","UNLOCKED"):tr("ЗАКРЫТО","LOCKED"),91,144,26);
        }else if(state==Souls){
            auto a=soulData[menu];title=a[0];desc=a[2];
            sprite(ghostFrames[menu][int(age*8)%8]-1,33,76);
            rolling(desc,51,5,26,143);desc=0;
            if(has(p.found,menu))text(182,102,"OK",mint);
        }else if(state==Rules){
            title=famSkill[menu][0];desc=famSkill[menu][1];
            if(!title)title=SYS_05BTN_MNU_050;
            if(rule(menu+1))text(184,102,"ON",mint);
        }else if(state==Library){
            title=tricks[menu][0];desc=tricks[menu][2+scroll];
            sprite(Img::card1_0+menu*4+scroll,32,69);
            text(61,44,"LV");num(78,44,scroll+1);text(105,44,"MIN");signedNum(128,44,tricks[menu][6+scroll],rose);
            rolling(desc,59,5,26,144);desc=0;
        }else if(state==Past){title=SYS_BAR_FAMROOM_DOCUMENTS;desc=past[menu];}
        else if(state==Finals){title=endingNames[menu];desc=(p.endings&(1<<menu))?title+1:SYS_05BTN_MNU_050;}
        else{
            auto a=state==Help?helpPages[menu]:state==Journal?notes[menu]:trophies[menu];title=a[0];desc=a[1];
            if(state==Awards)center(91,has(p.awards,menu)?tr("ОТКРЫТО","UNLOCKED"):tr("ЗАКРЫТО","LOCKED"),rose);
        }
        if(title)label(word(title),30,120,36,rose);
        if(desc)rolling(desc,y,state==Awards?3:6);
        num(9,122,menu+1,rose);
    }
    center(122,state==Library?tr("A/D / КАРТА  W/S / УРОВЕНЬ","A/D / CARD  W/S / LEVEL"):tr("A/D / ВЫБОР   ESC / НАЗАД","A/D / SELECT   ESC / BACK"));
}
void paint(){
    if(state>=Deal){paintBattle();return;}
    if(state==Explore){paintWorld();return;}
    if(state==Chapter){paintEvent();return;}
    fill(0,0,W,H,night);
    if(state==Title){
        film(Img::movie_t_prerender_title,timeNow);
        loadBackdrop(Stage::Frame);blit(backdrop,120,67,W,H);
        int row=0;
        for(int i:{0,1,2,3,6}){
            int y=69+row++*11;
            button(120,y,116,i==2&&english?"99 DUELS IN HELL":word(titleKeys[i]),menu==i);
            if(i==1&&!p.active)shade(62,y-2,116,11);
        }
        text(20,20,"ADV 0.3.1",dim);
        for(int i:{4,5}){
            int x=i==4?34:196,y=i==4?113:21;
            prop(Stage::btn_line,x,y+3);
            if(menu==i)button(x,y,58,i==4?word(titleKeys[i]):tr("УДАЛИТЬ","DELETE"),true);
            else center(y,i==4?word(titleKeys[i]):tr("УДАЛИТЬ","DELETE"),bright,x);
        }
        text(19,84,"TAB",rose);text(19,94,tr("ПОМОЩЬ","HELP"),bright);
        if(p.active){text(185,113,"LV",rose);num(203,113,p.level+1);}
        return;
    }
    if(state==Ending){
        sprite(endingImages[endingID]-1,120,67);box(5,4,230,18);label(word(endingNames[endingID]),10,120,36,rose);
        if(!replay)for(int i=0;i<(p.active?3:2);i++)button(120,94+15*i,130,word(SYS_05BTN_END_000+i),menu==i);
        else{box(4,97,232,36);wrap(word(endingNames[endingID]+1),103,3);}
        return;
    }
    if(state==Exit){sprite(Img::publisher,120,67);return;}
    if(state==Opening){film(Img::movie_t_prerender_op_en,age,false);return;}
    if(state==Credits){
        int top=135-int(age*20);
        for(int i=0;i<creditCount;i++){int y=top+i*13;if(y>=0&&y<129)label(word(CREDIT_0+i),y);}
        return;
    }
    sprite(Img::panel,120,67);
    if(state==Confirm){
        wrap(word(confirmKey),41,4);
        for(int i=0;i<2;i++)button(69+102*i,96,88,word(SYS_05BTN_SET_061+i),menu==i);
    }else if(state==Difficulty){
        heading(word(SYS_SELECT_DIFFICULTY));
        for(int i=0;i<2;i++)button(120,34+i*18,150,word(SYS_SELECT_DIFFICULTY_01_TITLE+2*i),menu==i);
        wrap(word(SYS_SELECT_DIFFICULTY_01_TEXT+2*menu),77,5);
    }else if(state==Challenge){
        heading(word(SYS_DIALOGUE_99inHELL_TITLE));wrap(word(SYS_DIALOGUE_99inHELL_TEXT),29,8);
        button(120,114,130,word(SYS_05BTN_ING_001),true);
    }else if(state==Settings){
        heading(word(SYS_05BTN_SET_000));
        for(int i=0;i<6;i++)button(120,29+i*17,166,word(settingsKeys[i]),i==menu);
    }else if(state==Language){
        heading(word(SYS_05BTN_SET_012));
        for(int i=0;i<2;i++)button(120,49+i*24,130,word(i?SYS_05BTN_LNG_000:SYS_05BTN_LNG_050),i==menu);
    }else if(state==General||state==Sound){
        heading(word(state==Sound?SYS_05BTN_SET_011:SYS_05BTN_SET_010));
        int val[]={p.opt.master,p.opt.music,p.opt.fx,p.opt.voice};
        for(int i=0;i<4;i++){
            int y=32+i*20;
            if(i==menu)fill(9,y-4,222,15,wine);
            text(13,y,word(state==Sound?SYS_05BTN_SET_040+i:generalKeys[i]));
            if(state==Sound){for(int j=0;j<5;j++)fill(155+j*14,y,12,7,j<val[i]?rose:dim);}
            else if(i==2)num(202,y,p.opt.sensitivity+1,rose);
            else label(word(i==0?SYS_05BTN_SET_075+p.opt.quality:i==1?SYS_05BTN_SET_084+p.opt.speed:p.opt.invert?SYS_05BTN_SET_037:SYS_05BTN_SET_038),y,200,9,rose);
        }
        center(116,tr("A/D / ИЗМЕНИТЬ   ESC / НАЗАД","A/D / CHANGE   ESC / BACK"));
    }else if(state==Paused){
        heading(word(SYS_05BTN_MNU_000));
        int top=clamp(menu-4,0,pauseCount-9);
        for(int i=top;i<top+9;i++){
            int y=23+(i-top)*12;
            if(i==menu)fill(45,y-2,150,11,red);
            center(y,section(pausePages[i]),bright);
        }
        if(top)text(14,24,"<",rose);
        if(top<pauseCount-9)text(218,118,">",rose);
    }else if(state>=Status&&state<=Rules)paintBook();
    else if(state==Travel){
        travelList();heading(tr("ИССЛЕДОВАНИЕ","EXPLORE"));
        int firstRow=clamp(menu-3,0,max(0,travelCount-7));
        for(int j=firstRow;j<min(firstRow+7,travelCount);j++){
            int i=travel[j],y=27+14*(j-firstRow);
            button(120,y,180,place(i),j==menu);if(soulAt(i)>=0)text(17,y,"*",gold);
        }
        num(213,8,menu+1);
    }else if(state==Soul){
        int id=p.spirits[spirit]-1;auto s=soulData[id];
        heading(word(s[0]));sprite(ghostFrames[id][int(age*8)%8]-1,31,53);
        rolling(s[1],28,5,27,142);rolling(s[2],78,3);
        for(int i=0;i<2;i++)button(64+112*i,116,94,word(SYS_05BTN_DRK_SOUL_000+i),menu==i);
    }
}
