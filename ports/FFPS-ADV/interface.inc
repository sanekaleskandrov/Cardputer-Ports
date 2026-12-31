constexpr const char* ends[]={"BANKRUPTCY","BLACKLISTED","COMPLETION","INSANITY","MEDIOCRITY","BAD ENDING","LOREKEEPER"};
constexpr int cert[]={1552,1563,1567,1565,1906,0,1340};
constexpr int first[]={134,141,146,150,154,158};
constexpr int finale[]={2007,1435,2282,1934,2283,2159,2284,2281,1435,1349,1350,1351,1349,1351,1350,1348};
void cut(int id){
    ending=id;enter(Ending);r.day=0;
    if(id<5)s.certs|=1<<id;
    save();music(-1);
    slide=id==2?235:id==3?191:first[id];speak(id==5?234:slide);
}
void movie(unsigned t){
    if(page==Intro){
        if((t&ok)||(!channels[1].size&&voice==29)){enter(Film);slide=55;speak(55);music(54);}
        else if(!channels[1].size)speak(29);
    }else if(page==Film){
        if(t&ok||(!channels[1].size&&slide==83)){goDay();return;}
        if(!channels[1].size)speak(++slide);
    }else if(page==Ending){
        if(!(t&ok)&&channels[1].size)return;
        if(!(t&ok)){
            if(slide==191){slide=150;speak(slide);return;}
            if(slide>=235){
                if(++slide==237){music(237);slide++;}
                if(slide>251){slide=146;music(-1);}
                speak(slide);return;
            }
            if(ending<5&&++slide<first[ending+1]){speak(slide);return;}
        }
        speak(-1);music(102);enter(Certificate);
    }else if(page==Certificate){
        if(t&ok){if(ending==2){enter(Credits);music(187);}else title();}
    }else if(t&ok||age>93)title();
}
void resumeRun(){
    item=cell=0;
    if(!r.day){error("START A NEW GAME");return;}
    switch(r.phase){
        case 0:shop();break;
        case 1:beginNight();break;
        case 2:music(4);enter(Report);break;
        case 3:beginSalvage();break;
        case 4:enter(Result);music(28);break;
    }
}
void fresh(){
    r={};r.cash=100;item=cell=0;
    if(!s.seen)pizza();else goDay();
}
void handle(unsigned t,unsigned keys,float dt){
    int x=dx(t),y=dy(t);
    switch(page){
        case Warning:if(t&ok||age>3)title();break;
        case Title:
            if(t&Pause)enter(Quit,1);
            else if(t&ok){mainMenu();play(18);}
            break;
        case MainMenu:
            if(y||x){menu=wrap(menu+y+x,4);play(253);}
            if(t&Pause){enter(Quit,1);return;}
            if(t&ok){
                play(18);
                if(!menu)resumeRun();
                else if(menu==1){if(r.day)enter(Replace,1);else fresh();}
                else enter(menu==2?Options:Gallery);
            }break;
        case Quit:case Replace:
            if(y||x)menu^=1;
            if(t&Pause||((t&ok)&&menu)){mainMenu();break;}
            if(t&ok){
                if(page==Replace)fresh();
                else{
#ifdef __XTENSA__
                    software_reset();
#else
                    title();
#endif
                }
            }break;
        case Options:{
            menu=wrap(menu+2*y,8)^bool(x);
            if(t&Pause||((t&ok)&&menu==7)){save();mainMenu(2);break;}
            if(t&ok){
                if(menu==1)s.en^=1;
                else if(menu==3)s.subs^=1;
                else if(menu==6)s.controls=(s.controls+1)%4;
                else s.settings^=1<<(menu==5?3:menu/2);
                play(253);
            }break;
        }
        case Gallery:
            menu=wrap(menu+x+y,4);
            if(t&Pause||((t&ok)&&menu==3)){save();mainMenu(3);break;}
            if(t&ok){
                if(!menu)s.rich^=1;
                else if(menu==1)s.settings^=16;
                else s.fast^=1;
                play(253);
            }break;
        case Retro:case Recipe:case Design:case Feed:feeding(t,keys,dt);break;
        case Film:case Intro:case Ending:case Certificate:case Credits:movie(t);break;
        case Day:case Plan:case Offer:case Parts:case Ready:case Shop:
            manage(t);if(page==Plan||page==Parts)follow(dt);break;
        case Arcade:case Score:case Secret:arcade(t,keys,dt);break;
        case Office:night(t,keys,dt);break;
        case Report:
            if(t&ok){if(r.claim){slide=0;enter(Court);music(12);}else afterCourt();}break;
        case Court:
            if(slide>=10){if(t&ok)afterCourt();break;}
            if(x||y)menu^=1;
            if(t&ok){
                bool lost=menu&&roll(100)<min(80,stats().risk*4);
                debit(menu?r.claim/4+(lost?r.claim*2:0):r.claim);
                slide=!menu?10:lost?11:12;play(15);
            }break;
        case Alley:case Tape:case Result:salvage(t,dt);break;
        case Scare:
            if(age>1.45f){
                if(r.phase==3)finishSalvage(false);
                else{enter(Lost);speak(killer<0?-1:killer==0?171+roll(5):killer==1?205+roll(7):killer==2?182+roll(5):263);}
            }break;
        case Lost:if(t&ok)beginNight();break;
    }
}
void drawTitle(){
    if(page==MainMenu){
        backdrop(2801);
        if(!r.day)shade(101,42,37,12);
        cursor(96,48+14*menu);return;
    }
    if(page!=Title){
        backdrop(2899);cursor(105,48+14*menu);
        if(page==Quit){fill(0,22,240,16,0);center(28,"EXIT GAME?",white);}
        return;
    }
    backdrop(2800);
    for(int i=0;i<58;i++){
        constexpr u16 colors[]={rose,0x045f,gold,0x0765,0xf802};
        int f=int(age*32)+i*33;
        fill((i*73+tri(f/3,10))%240,f%135,1+tri(f/2,2),3,colors[i%5]);
    }
    float z=max(0.f,1.f-age*.92f);
    image(2889,85-int(125*z*z),28);
    image(2892,58,33+int(94*z*z*z));
    image(2890,71,10-int(63*z*z*z*z));
    image(2891,95,1-int(63*z*z*z*z));
    for(int i=0;i<8;i++){
        constexpr int xs[]={64,72,79,130,137,162,97,145},ys[]={48,54,84,78,83,61,6,13};
        int w=12-tri(int(age*26)+9*i,26);
        if(w>1)mid(986,w,w,xs[i],ys[i]);
    }
    constexpr int award[]={2,4,3,1,0,5};
    for(int i=0;i<6;i++)if(s.certs>>award[i]&1)mid(cert[award[i]==5?6:award[i]],50,35,i<3?30:210,24+41*(i%3));
    for(int j=0;j<4;j++)if(s.badges>>j&1)fit(badges[j],36,34,j%2?164:76,j<2?24:100);
    if(age>1&&int(age*2)%3!=0)sprite(2949,120,128);
}
void drawOptions(){
    if(page==Options){
        backdrop(2802);
        int val[]={s.settings&1?2916:2915,s.en?2911:2910,s.settings&2?2913:2912,s.subs?2912:2913,
            s.settings&4?2912:2913,s.settings&8?2912:2913,2917+s.controls,2914};
        for(int j=0;j<8;j++){
            int x=j==7?208:64+112*(j%2),y=34+28*(j/2);
            sprite(val[j],x,y);
            if(j==menu)cursor(x-pics[val[j]].w/2-6,y);
        }
    }else{
        backdrop(2803);
        bool value[]={bool(s.rich),bool(s.settings&16),bool(s.fast)};
        for(int i=0;i<3;i++)sprite(value[i]?2912:2913,32+44*i,118);
        cursor(menu==3?192:18+44*menu,118);
    }
}
void drawFilm(){
    if(page==Intro){
        int ms=(clips[27].size-channels[1].size)/8;
        int p=0;for(int t:{53400,69200,98000})if(ms>=t&&ms<t+2300)p=(ms-t)*28/2300;
        backdrop(voice==29?703:baby[p]);if(p>=10&&p<=18)image(2888,18,0);
        if(age<3)image(2946,220,4);
    }else if(page==Film)backdrop(slides[slide-55]);
    else if(page==Ending){
        if(slide==191)fit(451,176,132);
        else if(slide>=235){fit(finale[slide-235-(slide>237)],233,129);}
        else if(ending==5)backdrop(1496);
        else backdrop(slides[29+slide-134]);
    }else if(page==Certificate){
        if(cert[ending])fit(cert[ending],180,124);
        else backdrop(1496);
    }else{
        if(age>86){
            if(s.certs&32)backdrop(1348);
            else center(61,"THE END",dim);
            return;
        }
        int y=130-int(age*10);
        for(int id=3001;id<=3025;id++){
            if(pics[id].off&&y<135&&y+pics[id].h>0)image(id,0,y);
            y+=pics[id].h+18;
        }
    }
}
void draw(){
    fill(0,0,W,H,0);
    switch(page){
        case Warning:
            backdrop(2905);
            if(age>1)image(1527,153,67,11,3);
            if(age>1.4f)image(1528,82,73,7,3);
            if(age>1.7f)image(1529,90,73,4,3);
            if(age>2)image(1540,88,76,8,4);
            break;
        case Title:case MainMenu:case Quit:case Replace:drawTitle();break;
        case Options:case Gallery:drawOptions();break;
        case Retro:case Recipe:case Design:case Feed:drawFeed();break;
        case Film:case Intro:case Ending:case Certificate:case Credits:drawFilm();break;
        case Day:case Report:{
            if(page==Day){
                backdrop(2807+r.day);helpy(195,86);
                if(age<3){
                    if(balance()>999)num(108,69,balance(),white);
                    else for(int j=0,v=r.cash;j<3;j++,v/=10){
                        char digit[]={char(48+v%10),0};text(133-j*12,66,digit,white,2);
                        if(v<10)break;
                    }
                }
                else{fill(78,61,90,26,0x2a92);sprite(2957,120,72);}
            }else{
                backdrop(r.claim?2815:2814);helpy(164,127);
                int bonus=r.visitors*stats().bonus/3;
                int values[]={r.visitors,0,0,r.visitors,r.profit-bonus,bonus,0,r.profit,int(r.claim!=0)};
                for(int j=0;j<9&&age>j*.15f;j++)smallNum(118,j<8?24+11*j:119,values[j]);
            }
            break;
        }
        case Court:
            backdrop(2816);image(slide==10||slide==12?3027:slide==11?3028:3026,47,16);
            smallNum(112,9,r.claim);smallNum(112,23,r.claim/4);
            smallNum(42,122,balance());tiny(138,124,"1/1");
            if(slide>=10){mid(slide==10?644:slide==11?643:645,70,20,176,55);cursor(180,125);}
            else cursor(23,11+14*menu);
            break;
        case Shop:drawShop();break;
        case Plan:case Parts:case Offer:case Ready:drawPlan();break;
        case Office:drawOffice();break;
        case Scare:if(killer>=0)backdrop(attack[killer][min(15,int(age*19))]);else fit(2004,172,46);break;
        case Lost:mid(killer<0?2004:1999,42,6,120,63);break;
        case Alley:case Tape:case Result:drawSalvage();break;
        case Arcade:case Score:case Secret:drawArcade();break;
    }
    if(page==Arcade&&(a.id==18||a.id==19)&&!(s.settings&2)){
        // Vertical CRT curvature; sample away from the centre to work in place.
        for(int x=0;x<W;x++){
            int skew=(x-120)*(x-120)/2800;
            for(int y=66;y>=0;y--){
                int src=y-(67-y)*skew/67;
                screen[y][x]=src<0?0:screen[src][x];
                screen[134-y][x]=src<0?0:screen[134-src][x];
            }
        }
    }
    if((s.settings&4)&&(page==Scare||(page==Tape&&rec.charge>3.5f))){
        int d=int(age*38)%2?2:-2;
        for(auto& row:screen)memmove(row+max(0,d),row+max(0,-d),238*sizeof(u16));
    }
    if(age<.16f&&page!=Scare&&page!=Office&&page!=Plan&&page!=Parts&&page!=Offer){
        shade(0,0,W,H);if(age<.08f)shade(0,0,W,H);
    }
    subtitles();
    if(toast>0)stripe(14,note,gold);
    if(badSave)stripe(2,"SAVE ERROR",scarlet);
    if(paused){
        shade(0,0,W,H);fill(50,14,140,106,0);border(50,14,140,106,white);
        const char* labels[]={"RESUME","MAIN MENU","EXIT TO BINDECK","SOUND","MUSIC","NO OVERHEATING"};
        for(int j=0;j<6;j++)text(70,23+j*16,labels[j],white);
        num(166,71,s.vol);num(166,87,s.music);text(161,103,s.assist?"ON":"OFF");
        cursor(61,26+pausesel*16);
    }
}
