constexpr u16 purple=0xc39f,edge=0x536b,face=0x1104,white=0xffff;
#include "scene.inc"
void panel(int x,int y,int w,int h,u16 c=edge){
    fill(x,y,w,h,0x0863);border(x,y,w,h,c);
    for(int j=y+2;j<y+h-1;j+=3)fill(x+1,j,w-2,1,0x10a4);
}
void line(int y,const char* s,bool selected,int x=120,int w=210){
    if(selected)fill(x-w/2,y-2,w,11,paper);
    center(y,s,selected?ink:paper,x);
}
void titleScreen(){
    memset(depth,0,sizeof depth);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int dx=x-120,dy=y-52;
        int c=max(0,17000-dx*dx-2*dy*dy)/1800;
        screen[y][x]=flip(((1+c)<<5)|(2+c/2));
    }
    int i=0;
    for(auto p:art.capsules){
        float s=117.f/(250+p.z),a=clockSec*.53f+i*2.7f;
        draw(1,0,120+p.x*s,67-p.y*s+3*sinf(a),73*s,.25f*sinf(a),.58f*cosf(a),14000-15*p.z,.72f,a);i++;
    }
    shade(0,0,W,H);
    dispenseScreen(6);sprite(74,16,logo[0],92,48);
    const char* labels[]={tr("START","НАЧАТЬ"),tr("SETTINGS","НАСТРОЙКИ"),tr("QUIT","ВЫЙТИ")};
    for(int j=0;j<3;j++)line(76+j*14,labels[j],menu==j,120,88);
    pointer(157,76+menu*14);
    text(5,4,tr("WELCOME TEST SUBJECT","ДОБРО ПОЖАЛОВАТЬ, ИСПЫТУЕМЫЙ"),paper);
    text(4,124,tr("TAB / HELP","TAB / ПРАВИЛА"),dim);text(183,124,"ADV 2.0",dim);
    if(saveError)text(167,110,"SAVE ERROR",scarlet);
}
void lineup(int id,int y){
    auto f=rules.defs[id];
    icon(20,y-1,2+id);
    if(id>=3)text(33,y,"II",gold);
    num(52,y,f.count-f.bad-f.good,white);
    text(68,y,f.change>0?"+":"-",purple);num(75,y,abs(f.change),purple);icon(84,y-1,1);
    num(121,y,f.bad,scarlet);text(134,y,"-1",scarlet);icon(149,y-1,0);
    num(184,y,f.good,mint);text(197,y,"+1",mint);icon(212,y-1,0);
}
void inspect(){
    panel(6,5,228,125);
    center(11,tr("ORIGINAL BATCH","ИСХОДНАЯ РАЗДАЧА"),mint);
    text(43,26,tr("PLACEBO","ПЛАЦЕБО"),dim);text(128,26,tr("TOXIC","ЯД"),scarlet);text(185,26,tr("HEAL","ЛЕЧЕНИЕ"),mint);
    for(int i=0;i<min(3,roundNo+1);i++)lineup(formula(i,roundNo),40+14*i);
    fill(15,80,209,1,edge);text(17,87,tr("RIVAL ITEMS","ВЕЩИ ВРАГА"),paper);
    for(int i=0;i<patient[1].count;i++)tool(patient[1].items[i].id,103+26*i,98,22,.35f);
    center(116,tr("TAB / BACK","TAB / НАЗАД"),mint);
}
void selection(){
    bool offerMode=mode==Offer||mode==Retract;
    auto& p=patient[mode==Trade];
    int count=offerMode?options:p.count;
    int selected=offerMode?focus:mode==Trade?target:slot;
    int item=offerMode?offers[selected]:p.items[selected].id;
    if(offerMode){
        room(lens(.05f,6.64f,-1.4f,.7854f,-1.5708f,156));
        for(int i=0;i<2;i++){
            int x=i?275:110;
            draw(25,0,x,96,207,0,.58f,13000,.82f);
            fill(x-74,31,148,18,0x2125);fill(x-73,31,146,2,0x9d13);
            fill(x-30,34,60,13,i?0x5802:0x1ac7);
            border(x-30,34,60,13,0x7bee);
            text(x-21,37,tr("TAKE:","ВЗЯТЬ:"));num(x+16,37,i?1:min(2-picks,5-p.count));
            float slide=i?0:mode==Retract?curve(4,age/1.2f):curve(0,age/.833f);
            draw(21,0,x,76-int(16*slide),136,0,.53f-.35f*slide,22000,1.05f);
            for(int j=0;j<4;j++){
                int xx=x-46+31*j,yy=75-int(16*slide);
                bool sel=!i&&j==offerPlaces[selected]&&mode==Offer;
                int h=13-int(7*slide);
                border(xx-13,yy-h,27,h*2+1,sel?white:0x738d);
                int idx=0;
                if(!i)while(idx<count&&offerPlaces[idx]!=j)idx++;
                if(i?j>=patient[1].count:idx==count)continue;
                int id=i?patient[1].items[j].id:offers[idx];
                shadow(xx,yy+4,10,3);tool(id,xx,yy-(sel?3:0),int((sel?28:23)*(1-.4f*slide)),.4f);
                if(sel)pointer(xx+4,yy+3);
            }
        }
        fill(80,34,60,13,0x1ac7);border(80,34,60,13,0x7bee);
        text(89,37,tr("TAKE:","ВЗЯТЬ:"));num(126,37,min(2-picks,5-p.count));
        vitals(0,110,3,true);
        lamp(166,40,3,mint);lamp(175,40,3,picks?edge:mint);
        float pull=curve(2,1-fabsf(clamp((clockSec-rerollAt)/.68f,0.f,2.f)-1));
        draw(29,0,30,20+14*pull,38,0,.4f,22000,1.2f,-.5f-pull*1.7f);
        lamp(21,6+31*pull,6,0xa880);lamp(19,4+31*pull,2,scarlet);
        lamp(40,26,10,0x0842);lamp(40,26,8,enabled(Reroll)&&p.res>1?0x47c8:0x22e7);
        if(enabled(Reroll)){text(3,44,"R -1",paper);icon(28,43,1);}
    }else{
        room(tableCam);seated(tableCam,1,reaction());seated(tableCam,0,0,true);
        tracker(mode==Trade,120,28);
        holder(mode==Trade,120,65,36,true);
    }
    if(mode==Retract)return;
    shade(0,103,W,32);shade(0,103,W,32);
    center(106,names[item].get(),white);
    center(119,warning>0?tr("NOT AVAILABLE","СЕЙЧАС НЕДОСТУПНО"):tips[item].get(),warning>0?scarlet:paper);
}
void tray(){
    bool active=mode==Choose||mode==Target||mode==Bench;
    table(!active||lookUp,active&&!lookUp);
    if(!active||lookUp)return;
    auto& d=pills[chosen];auto f=rules.defs[d.type];
    int effect=f.change*d.mult*(patient[0].invert?-1:1);
    if(mode==Choose&&age<.35f&&warning<=0)return;
    shade(0,34,63,f.good?57:45);
    if(d.known&1)text(5,39,d.bad?tr("DEATH","СМЕРТЬ"):tr("SAFE","БЕЗОПАСНО"),d.bad?scarlet:mint);
    else text(5,39,tr("1 OF:","ОДНА ИЗ:"),paper);
    num(6,52,f.count-f.bad-f.good);text(13,52,"X");text(26,52,effect>0?"+":"-",purple);
    num(33,52,abs(effect),purple);icon(48,51,1);
    num(6,64,f.bad);text(13,64,"X -1");icon(48,63,0);
    if(f.good){num(6,76,f.good);text(13,76,"X +1");icon(48,75,0);}
    if(mode==Target)text(4,6,names[patient[turn].items[slot].id].get(),mint);
    if(warning>0)center(6,tr("INVENTORY EMPTY","ИНВЕНТАРЬ ПУСТ"),scarlet);
}
void block(const char* label){
    room();panel(6,4,228,127);
    center(11,label,mint);fill(13,23,214,1,edge);
}
void report(bool end){
    if(end){
        if(patient[0].hp){
            room(lens(0,-6,-3.61f,-1.206f+.025f*sinf(age),.06f,130),Theatre,int(age*4));
        }else{
            float t=clamp(age/2.8f,0.f,1.f);
            scroll=fmodf(age*4,150.f);
            room(lens(-4.36f,5.31f+.03f*sinf(age*12),-7.58f,.32f+.165f*t,.18f,171),Corridor,int(age*12));
        }
        if(age<2.8f){
            int lid=int(68*max(0.f,1-age*1.9f));
            fill(0,0,W,lid,0);fill(0,H-lid,W,lid,0);
            return;
        }
        shade(0,77,W,58);shade(0,77,W,58);
        center(67,patient[0].hp?tr("TRIAL STATISTICS","СТАТИСТИКА ИСПЫТАНИЯ"):tr("UNLUCKY CHOICE","НЕУДАЧНЫЙ ВЫБОР"),patient[0].hp?mint:scarlet);
        text(10,82,tr("ROUND","РАУНД"));num(91,82,roundNo+1);
        text(10,94,tr("PILLS","ТАБЛЕТОК"));num(91,94,run.doses);
        if(enabled(Quest)){text(10,106,tr("QUESTS","ЦЕПОЧЕК"));num(91,106,run.quests);}
        text(120,82,tr("SHIELD LOST","ПОТЕРЯ ЩИТА"));num(212,82,run.lost);
        text(120,94,tr("SIDE EFFECTS","ПОБОЧКИ"));num(212,94,run.effects);
        text(120,106,tr("ITEMS","ПРЕДМЕТЫ"));num(212,106,run.uses);
        center(122,saveError?"SAVE ERROR":patient[0].hp&&stats.wins<=4?tr("NEW MODIFIERS / ENTER","НОВЫЕ МОДИФИКАТОРЫ / ENTER"):tr("ENTER / MENU","ENTER / МЕНЮ"),gold);
    }else{
        block(menuText[3].get());
        const char* labels[]={tr("WINS","ПОБЕД"),tr("LOSSES","ПОРАЖЕНИЙ"),tr("BEST ROUND","ЛУЧШИЙ РАУНД"),tr("PILLS TAKEN","ПРИНЯТО ТАБЛЕТОК"),tr("ITEMS USED","ИСПОЛЬЗОВАНО ВЕЩЕЙ")};
        u32 values[]={stats.wins,stats.losses,stats.best,stats.doses,stats.items};
        for(int i=0;i<5;i++){text(25,33+15*i,labels[i]);num(172,33+15*i,values[i],mint);}
        center(115,tr("ESC / BACK","ESC / НАЗАД"),dim);
    }
}
void paint(){
    if(debugView){room();inspect();return;}
    switch(mode){
    case Title:titleScreen();return;
    case Bench:
        chosen=int(bench.seconds*3)%total;tray();
        text(3,110,"TEST",mint);num(33,110,int(bench.seconds));text(41,110,"/10");
        fill(3,123,int(bench.seconds*6),2,mint);return;
    case Measurements:
        block(tr("10 SECOND TEST","ТЕСТ ЗА 10 СЕКУНД"));
        text(22,32,tr("AVERAGE FPS","СРЕДНИЙ FPS"));num(166,32,int(bench.frames/bench.seconds+.5f),mint);
        text(22,46,tr("FRAME MS","КАДР МС"));num(166,46,int(1000*bench.seconds/bench.frames+.5f));
        text(22,60,tr("SLOWEST MS","МАКС. МС"));num(166,60,int(1000*bench.slow+.5f),gold);
        text(22,74,tr("TRIANGLES","ТРЕУГОЛЬНИКОВ"));num(166,74,bench.peak);
        text(22,88,tr("KEYFRAMES KB","АНИМАЦИИ КБ"));num(166,88,bench.bytes/1024);
        center(112,tr("T / RETRY   ENTER / MENU","T / ПОВТОР   ENTER / МЕНЮ"),dim);return;
    case Over:case Records:report(mode==Over);return;
    case Quit:
        titleScreen();panel(27,43,186,52);
        center(52,tr("RETURN TO DECKDUO?","ВЕРНУТЬСЯ В DECKDUO?"),paper);
        center(75,tr("ENTER / YES   ESC / NO","ENTER / ДА   ESC / НЕТ"),mint);return;
    case Options:{
        block(tr("SETTINGS","НАСТРОЙКИ"));
        const char* labels[]={tr("MUSIC","МУЗЫКА"),tr("SFX","ЗВУКИ"),russian?"P / РУССКИЙ":"P / ENGLISH",
            speed?tr("G / FAST","G / БЫСТРО"):tr("G / NORMAL","G / ОБЫЧНО"),menuText[1].get(),menuText[3].get(),tr("T / BENCHMARK","T / ТЕСТ FPS"),tr("BACK","НАЗАД")};
        for(int i=0;i<8;i++){
            int y=30+12*i;
            if(i<2){
                text(37,y,labels[i],option==i?mint:paper);text(86,y,"A",dim);text(196,y,"D",dim);
                for(int j=0;j<5;j++)fill(98+j*19,y,16,7,!quiet&&j<(i?fxVolume:musicVolume)?mint:edge);
                if(i==option)pointer(24,y-1);
            }else line(y,labels[i],i==option,120,167);
        }
        return;}
    case Info:
        block(menuText[2].get());num(211,11,help+1);
        for(int i=0;i<6;i++)center(32+i*13,hints[help][i].get(),i?paper:gold);
        center(115,tr("A/D / PAGE    ESC / BACK","A/D / ЛИСТАТЬ    ESC / НАЗАД"),dim);return;
    case Settings:{
        block(menuText[1].get());int top=clamp(mod-3,0,Mods-7);
        for(int j=0;j<7;j++){
            int i=top+j,y=30+j*12;
            if(i==mod)fill(14,y-2,212,11,0x39c8);
            text(20,y,mods[i].get(),i==mod?gold:paper);
            if(stats.wins<unsigned(requirements[i])){num(165,y,requirements[i],dim);text(178,y,tr("WINS","ПОБЕД"),dim);}
            else text(176,y,enabled(i)?tr("ON","ВКЛ"):tr("OFF","ВЫКЛ"),enabled(i)?mint:scarlet);
        }
        center(117,tr("W/S  ENTER / TOGGLE  ESC / BACK","W/S  ENTER / СМЕНА  ESC / НАЗАД"),dim);return;}
    case Accept:
        ticket();
        if(age<1.6f)return;
        if(age<3){
            center(42,tr("WELCOME","ДОБРО ПОЖАЛОВАТЬ"),mint,113);
            center(59,tr("TEST SUBJECT","ИСПЫТУЕМЫЙ"),mint,113);
        }else{
            center(20,tr("TRIAL MODIFICATIONS","МОДИФИКАТОРЫ"),mint,113);
            for(int i=1;i<=4;i++){
                int y=24+i*12;num(48,y,i,mint);
                fill(61,y+3,111,1,edge);
                if(stats.wins<u32(i))center(y,tr("REDACTED","ЗАСЕКРЕЧЕНО"),dim,114);
                else {
                    int count=0;
                    for(int j=0;j<Mods;j++)if(requirements[j]==i)count++;
                    int index=int(age*.55f)%count;
                    for(int j=0;j<Mods;j++)if(requirements[j]==i&&index--==0){
                        fill(61,y,115,7,0x0863);center(y,mods[j].get(),enabled(j)?paper:dim,117);
                    }
                }
            }
            center(85,tr("TAB / CHANGE","TAB / ИЗМЕНИТЬ"),mint,113);
        }
        pointer(114,116);text(134,114,tr("ACCEPT","ПРИНЯТЬ"),paper);return;
    case Paused:
        room();
        memset(depth,0,sizeof depth);fill(122,0,118,H,ink);
        showMutation=0;draw(0,424,183,300,112,.04f*sinf(clockSec),0,10000);showMutation=-1;
        panel(4,4,126,126);
        center(12,tr("PAUSED","ПАУЗА"),mint,67);
        line(32,tr("ENTER / RESUME","ENTER / ПРОДОЛЖИТЬ"),true,67,118);
        center(50,tr("TAB / HOW TO PLAY","TAB / КАК ИГРАТЬ"),paper,67);
        center(66,quiet?tr("V / MUTED","V / ЗВУК ВЫКЛ"):tr("V / SOUND ON","V / ЗВУК ВКЛ"),paper,67);
        center(82,speed?tr("G / FAST","G / БЫСТРО"):tr("G / NORMAL","G / ОБЫЧНО"),paper,67);
        center(98,"F / FPS",dim,67);
        center(115,tr("ESC / END TRIAL","ESC / ВЫЙТИ В МЕНЮ"),scarlet,67);
        fill(130,117,110,18,ink);text(138,122,tr("SIDE EFFECTS","ПОБОЧКИ"),mint);num(217,122,run.effects);return;
    default:break;
    }
    if(mode==Bag||mode==Trade||mode==Offer||mode==Retract){selection();return;}
    if(mode==Toss){
        table(false,false);
        float t=rolled<0?0:min(1.f,age);
        shadow(120,74,17,5);
        draw(19,0,120,68-34*sinf(3.14f*t),33+16*sinf(3.14f*t),.1f,1.2f+t*(18.85f+(rolled==1?3.14f:0)),32000,1.45f);
        if(rolled<0)pointer(123,71);
        shade(29,114,182,14);
        center(117,rolled<0?tr("ENTER / FLIP COIN","ENTER / БРОСИТЬ МОНЕТУ"):rolled?tr("RIVAL STARTS","ПЕРВЫМ ХОДИТ ВРАГ"):tr("YOU START","ВЫ ХОДИТЕ ПЕРВЫМ"),gold);return;
    }
    if(mode==Dispense){
        table(true,false);
        draw(24,0,120,-44,224,.15f,0,35600,.99f);
        int y=10-int(104*curve(1,age/2.333f));
        fill(46,y-6,148,82,0x2125);border(46,y-6,148,82,0x736b);
        border(54,y-2,132,72,ink);dispenseScreen(formula(dealt,roundNo));
        sprite(56,y,crt[0],128,68);
        lamp(120,103,14,ink);lamp(120,102,12,0x7802);lamp(120,100,11,0xe107);
        pointer(120,102);shade(54,118,132,14);center(121,tr("ENTER / DISPENSE","ENTER / ВЫДАТЬ"),white);
        text(3,4,tr("ROUND","РАУНД"),paper);num(36,4,roundNo+1);
        return;
    }
    if(mode==Drop){
        table(false,false);
        if(dealt==min(roundNo+1,3)&&age<.56f)
            draw(24,0,120,-58-80*curve(5,.25f+age*.9f),215,.15f,0,35600,.99f);
        return;
    }
    if(mode==Choose||mode==Target||mode==Thinking){
        tray();return;
    }
    if(mode==Effect){
        bool close=targetsPill(used)&&used!=Clamp;
        if(close){
            room(lens(0,3.91f,-1.14f,.67f,0,160));shadow(120,98,19,6);
            if(used!=Hammer||age<.55f)draw(pillMesh(pills[chosen].type),0,120,92,28,.1f,0,24000,1.6f,1.1f);
            else for(int i=0;i<9;i++){
                float d=(age-.55f)*100;
                fill(120+int(d*sinf(i*2.7f)),93+int(d*.5f*cosf(i*2.7f)),3,2,i%2?scarlet:paper);
            }
        }else if(used==Spider||used==Clamp||used==Shock||used==Pliers||used==Lobotomy){
            int who=used==Spider&&age<.5f?turn:recipient;
            int first=used==Spider?461:used==Clamp?477:used==Pliers?493:used==Shock?509:376;
            closeUp(who,who?reaction():first+min(15.f,age*15));
        }else table(true,false);
        if(used==Hammer){
            float t=clamp(age/.55f,0.f,1.f);
            draw(10,1+15*age,142,46+41*t,79,-1.47f,.25f,41000,1.5f,-.2f*(1-t));
        }else tool(used,close?120:132,close?65:76,close?77:49,.35f+age,min(1.f,age));
        shade(62,116,116,14);center(119,names[used].get(),paper);
    }else if(mode==Swallow){
        table(true,false);
        float t=min(1.f,age*1.35f);
        if(t<1)draw(pillMesh(pills[chosen].type),0,120,recipient?105-82*t:72+100*t,recipient?26-20*t:18+42*t,.3f+2*t,.15f,31000,1.65f,2*t);
        if(age>1.17f){
            float pulse=fmodf(age-1.17f,1.f);
            if(pulse<.23f){int h=int(11*sinf(13.6f*pulse));shade(0,0,W,h);shade(0,H-h,W,h);}
        }
    }else if(mode==Result){
        table(true,false);
        bool dose=used<0||used==Clamp;
        const char* outcome=completed?tr("CHAIN +1","ЦЕПОЧКА +1"):delta<0?tr("HEART -1","ЖИЗНЬ -1"):delta>0?tr("HEART +1","ЖИЗНЬ +1"):
            healing?tr("HEAL","ЛЕЧЕНИЕ"):dose?tr("PLACEBO","ПЛАЦЕБО"):names[used].get();
        vitals(recipient,42,84,true);
        shade(3,115,118,14);text(8,118,outcome,delta<0?scarlet:mint);
        if(result&&!delta){icon(80,117,1);text(91,118,result<0?"-":"+",purple);num(99,118,abs(result),purple);}
        else if(used==Test&&!turn)text(70,118,pills[chosen].bad?tr("DEATH","СМЕРТЬ"):tr("SAFE","БЕЗОПАСНО"),pills[chosen].bad?scarlet:mint);
    }
}
int wrap(int index,int d,int n){return (index+d+n)%n;}
void input(unsigned tap){
    bool ok=tap&(Start|Hand),esc=tap&Pause;
    int d=(tap&(Right|Brake))?1:(tap&(Left|Gas))?-1:0;
    if(tap&SaveGame){russian=!russian;persist();}
    if(tap&CameraKey){quiet=!quiet;sound.size=0;persist();play(1);}
    if(tap&NextWeapon)speed=!speed;
    if(debugView){if(tap&(Pause|Map|Start))debugView=false;return;}
    if(mode==Choose&&(tap&PrevWeapon)){lookUp=!lookUp;return;}
    if(mode==Choose&&lookUp&&(tap&(Pause|Hand|Start|Gas|Brake))){lookUp=false;return;}
    if(mode==Choose&&lookUp)return;
    if((tap&Map)&&(mode==Choose||mode==Target||mode==Bag)){debugView=true;return;}
    if(esc&&mode>=Toss&&mode<Over&&mode!=Bag&&mode!=Target&&mode!=Trade){
        resume=mode;pausedAge=age;enter(Paused);return;
    }
    if(d)play(0);
    bool skip=ok||speed;
    switch(mode){
    case Title:
        if(tap&TimeKey){benchmark();break;}
        if(tap&Map){back=Title;help=0;enter(Info);break;}
        menu=wrap(menu,d,3);
        if(ok){play(menu?1:15);option=help=0;back=Title;enter(menu==0?Accept:menu==1?Options:Quit);}
        break;
    case Quit:
        if(esc)enter(Title);
        if(ok){
#ifdef __XTENSA__
            software_reset();
#endif
            menu=0;enter(Title);
        }
        break;
    case Options:
        if(tap&(Gas|Brake))option=wrap(option,d,8);
        if(option<2&&tap&(Left|Right)){
            int& v=option?fxVolume:musicVolume;v=clamp(v+d,0,5);quiet=false;persist();play(1);
        }
        if(esc||(ok&&option==7))enter(Title);
        else if((tap&TimeKey)||(ok&&option==6))benchmark();
        else if(ok){
            if(option<2){quiet=!quiet;persist();}
            if(option==2){russian=!russian;persist();}
            if(option==3)speed=!speed;
            if(option==4){back=Options;enter(Settings);}
            if(option==5)enter(Records);
        }
        break;
    case Bench:if(esc)enter(Title);break;
    case Measurements:
        if(tap&TimeKey)benchmark();
        else if(ok||esc)enter(Title);
        break;
    case Records:if(esc||ok)enter(Options);break;
    case Settings:
        mod=wrap(mod,d,Mods);
        if(ok&&stats.wins>=unsigned(requirements[mod])){stats.settings^=4u<<mod;persist();play(1);}
        if(esc){enter(back);if(back==Accept)age=3;}
        break;
    case Info:
        help=wrap(help,d,3);if(esc||ok)enter(back);break;
    case Accept:
        if(esc)enter(Title);
        else if(tap&Map){back=Accept;enter(Settings);}
        else if(ok)start();
        break;
    case Toss:
        if(rolled<0){if(ok){rolled=turn=randomN(2);age=0;play(2);}}
        else if(age>1.55f||skip)newRound();
        break;
    case Offer:
        focus=wrap(focus,d,options);
        if((tap&Reload)&&enabled(Reroll)&&patient[0].res>=2){
            resistance(0,-1);offer(0,offers);options=4;focus=0;rerollAt=clockSec;age=0;play(33);
            for(int i=0;i<4;i++)offerPlaces[i]=i;
        }else if(ok){
            patient[0].add(gear(offers[focus]));picks++;options--;
            for(int i=focus;i<options;i++){offers[i]=offers[i+1];offerPlaces[i]=offerPlaces[i+1];}
            focus=min(focus,options-1);play(4);
            if(picks==2||patient[0].count==5)enter(Retract);
        }
        break;
    case Retract:if(age>1.5f||skip)setup();break;
    case Dispense:if(ok)dispense(true);break;
    case Drop:
        if(age>.85f||skip){
            if(dealt==min(roundNo+1,3))nextChoice();
            else {enter(Dispense);play(34);}
        }
        break;
    case Choose:
        if(tap&(Brake|Gas)){
            if(patient[0].count){slot=0;enter(Bag);}
            else warning=.8f;
        }else if(ok)beginAction(-1,chosen);
        else if(d){chosen=wrap(chosen,d,total);age=0;}
        break;
    case Bag:{
        auto& p=patient[0];
        if(esc||tap&(Gas|Brake)){enter(Choose);break;}
        slot=wrap(slot,d,p.count);
        if(ok){
            int id=p.items[slot].id;
            if(!canUse(id))warning=1;
            else if(targetsPill(id))enter(Target);
            else if(id==Swap){target=0;enter(Trade);}
            else beginAction(slot,chosen);
        }
        break;}
    case Target:
        chosen=wrap(chosen,d,total);
        if(esc)enter(Bag);else if(ok)beginAction(slot,chosen);
        break;
    case Trade:
        target=wrap(target,d,patient[1].count);
        if(esc)enter(Bag);else if(ok){if(canTrade(Swap,target))beginAction(slot,chosen,target);else warning=1;}
        break;
    case Thinking:if(age>(ai.place<0?2.75f:.55f)||skip)botMove();break;
    case Effect:if(age>1||skip)apply();break;
    case Swallow:
        if(age>3.18f||skip)takePill();
        else if(age>.72f&&!swallowed){play(7);swallowed=true;}
        else if(beats<2&&age>1.17f+beats){play(16);beats++;}
        break;
    case Result:if(age>(delta<0&&recipient&&patient[1].hp?3.42f:delta<0?1.4f:1.f)||skip)advance();break;
    case Over:
        if(ok&&age<2.8f)age=2.8f;
        else if(ok||esc){menu=0;enter(Title);}
        break;
    case Paused:
        if(esc){menu=0;enter(Title);}
        else if(tap&Map){back=Paused;help=0;enter(Info);}
        else if(ok){enter(resume);age=pausedAge;}
        break;
    default:break;
    }
}
