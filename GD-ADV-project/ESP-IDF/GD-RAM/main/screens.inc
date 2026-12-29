// The front end shares the gameplay RGB565 surface and the same packed icon palette.
#include "links.inc"
void Canvas::menuBackground(const Game& g,uint32_t scene,int ground) {
    int t=g.clock;
    if (g.profile.settings&Background) sky(scene,t/12,0);
    else box(0,0,W,H,mix(ink,color(scene),20));
    if (g.profile.settings&Particles) for (int k=0;k<23;++k) {
        int x=mod(177*k-t/6,248)-4, y=mod(k*83-t/13,ground);
        int w=1+k%3;
        box(x,y,w,w,white,2+bounce(t/7+k*7,8));
    }
    if (ground<H) floor(ground,t/3,scene);
}

void Canvas::mainMenu(const Game& g) {
    constexpr uint32_t hues[]={0x006cff,0x1d28ff,0x9b19ef,0xfc1b8c,0xee2424,0xff9020,0x69da06,0x04cc81,0x00addf};
    int t=g.clock, phase=t/1280%9, fade=hi(0,(t%1280-768)/2);
    uint32_t a=hues[phase],b=hues[(phase+1)%9];
    uint32_t bg=0;
    for (int bit=0;bit<=16;bit+=8) bg|=colorChannel(a,b,fade,bit)<<bit;
    menuBackground(g,bg,96);
    for (int lane=0;lane<2;lane++) {
        MenuActor v=actor(t,lane);
        if (v.x<-16 || v.x>W+41) continue;
        setPaint(ui::paint[v.paint],ui::paint[v.accent],ui::paint[v.accent]);
        if ((g.profile.settings&Trace) && v.form==ui::Wave) {
            for (int d=0;d<43;d++) {
                int y=87-bounce(v.x+v.phase-d,44);
                box(v.x-d,y-2,1,5,bodyColor,(43-d)*2/3);
                box(v.x-d,y-1,1,3,white,(43-d)*2/3);
            }
        } else if (g.profile.settings&Particles) {
            for (int i=0;i<10;i++) {
                int d=mod(t/2+i*11,27);
                int y=v.y+(lane?4:0)+mod(i*31+t/4,6)-3;
                box(v.x-6-d,y,2,2,i&1?bodyColor:detailColor,27-d);
            }
            if (v.form==ui::ShipArt || v.form==ui::Jetpack)
                spin(ui::flames[6+(v.skin%5)*6+(t/12)%6],v.x-12,v.y+3-v.angle/6,v.angle);
        }
        if (g.profile.settings&Glow) halo(v.x,v.y,v.size,glowColor,20);
        avatar(g.profile,v.form,v.skin,v.x,v.y,v.size,v.angle);
    }
    const auto& c=g.profile.colors;
    setPaint(ui::paint[c[0]],ui::paint[c[1]],ui::paint[c[2]]);
    image(logo,120,23+bounce(t/60,1));
    for (int i=0;i<MainCount;++i) {
        int x=mainX[i],y=mainY[i];
        const Sprite& s=i>=11?ui::social[i-11]:i==10?ui::profileBtn:ui::mainIcons[i];
        if (i==g.mainFocus && g.screen==Main) {
            halo(x,y,i==1?34:i<=2?25:19,gold,19+bounce(t/9,6));
            if (g.last || g.mainFocus!=1 || g.age<80) cursor(x,y,s.w+4,s.h+4);
        }
        image(s,x,y-(i==3?bounce(t/38,2):0));
    }
    if (strlen(g.profile.name)>8) text(g.profile.name,4,38,gold,false);
    else text(g.profile.name,4,52,gold,false);
    if (g.mainFocus>=11 && g.screen==Main) text(linkTitles[g.mainFocus-11],5,87,gold,false);
    if (!g.profile.enabled) image(soundOff,222,15);
}

void Canvas::selectLevel(const Game& g) {
    int i=g.profile.selected, t=g.clock;
    const Level& level=levels[i];
    const uint32_t bg[]={0x096cff,0xe11a9b,0x04bf76,0xea334e,0x1f87ff,
                        0xbd20e5,0x722afa,0x74c515,0x9032d5,0x02a6c5};
    menuBackground(g,bg[i],115);
    image(ui::back,11,12);
    roundBox(29,13,182,46,ink,13);
    roundBox(29,11,182,46,ink,19);
    box(32,11,176,1,white,7);
    image(faces[level.difficulty-1],51,34);
    image(names[i],139,27);
    medals(g.profile.coins[i],179,47);
    image(star,94,47);
    digits(level.stars,level.stars<10?78:70,47);
    if (g.profile.best[i]==100) image(ui::checkYes,126,47);
    if (g.profile.favorites&(1u<<i)) image(star,227,11);
    int wiggle=bounce(t/34,2);
    image(arrow,11+wiggle,62);
    image(arrow,229-wiggle,62,4);
    for (int mode=0;mode<2;++mode) {
        int y=64+25*mode, progress=mode?g.profile.practiced[i]:g.profile.best[i];
        image(mode?ui::practiceMode:ui::normal,120,y);
        roundBox(41,y+5,158,12,ink,28);
        roundBox(43,y+7,154,8,white,6);
        if (progress) {
            int width=154*progress/100;
            box(43,y+7,width,8,mode?aqua:lime);
            box(43,y+7,width,3,white,10);
        }
        char percent[8]; snprintf(percent,sizeof percent,"%d%%",progress);
        text(percent,120,y+7,white);
    }
    for (int j=0;j<Count;++j) image(j==i?ui::navOn:ui::navOff,84+8*j,110);
    text("T DEMO",32,122,white);
    text((g.profile.favorites&(1u<<i))?"F SAVED":"F SAVE",120,122,gold);
    text("P PRACTICE",201,122,white);
}

void Canvas::garage(const Game& g) {
    const Profile& pr=g.profile;
    const int group=g.group, page=g.cursor/ui::PerPage, start=page*ui::PerPage;
    menuBackground(g,0x006aff,H);
    image(ui::back,11,12);
    image(ui::shop,225,17);
    text("P",232,24,gold);
    image(ui::info,13,41);
    image(ui::brush,226,43);
    for (int i=0;i<ui::Trail;++i) {
        int x=40+20*i;
        if (i==group) halo(x,19,19,aqua,20);
        avatar(pr,i,group==i?g.cursor:pr.chosen[i],x,19,
               i==ui::ShipArt || i==ui::UFO?20:16,0,false,true);
    }
    for (int i=0;i<ui::Categories;++i)
        image(ui::tabs[2*i+(group==i)],40+16*i,43);
    roundBox(21,53,198,56,ink,21);
    box(24,53,192,1,ink,11);
    for (int i=0;i<ui::PerPage && i+start<ui::sizes[group];++i) {
        int idx=start+i,x=32+i%12*16,y=65+i/12*17;
        if (idx==pr.chosen[group]) {
            roundBox(x-8,y-8,16,16,aqua,12);
            image(ui::selectIcon,x,y);
        }
        if (idx==g.cursor) {
            halo(x,y,11,gold,14+bounce(g.clock/8,9));
            cursor(x,y,16,16,gold);
        }
        avatar(pr,group,idx,x,y,group==ui::ShipArt || group==ui::UFO?14:12);
    }
    int pages=ui::pages(group);
    if (pages>1) {
        int wiggle=bounce(g.clock/32,2);
        image(ui::nextPage,9+wiggle,81);
        image(ui::nextPage,231-wiggle,81,4);
        for (int i=0;i<pages;++i)
            image(page==i?ui::navOn:ui::navOff,120-(pages-1)*4+i*8,116);
    } else {
        if (group==ui::Explosion && g.cursor>0) {
            int k=g.clock/20%8;
            if (k<6) mask(ui::bursts[g.cursor-1][k],120,97,18+k);
        }
        if (group==ui::Trail) {
            image(ui::streaks[g.cursor],119,91,1);
            avatar(pr,0,pr.chosen[0],143,91,12);
        }
        image(ui::unlocked,11,81);
        text("ALL UNLOCKED",120,113,lime);
    }
    if (group==ui::ShipArt || group==ui::Jetpack || group==ui::Trail) {
        image(ui::fire[pr.fire],10,120);
        text("F FIRE",38,117,gold);
    } else {
        image(ui::resources[0],8,119);
        digits(pr.stars(),14,119);
        image(ui::resources[2],39,119);
        digits(pr.coinsFound(),45,119);
    }
    int id=g.cursor+1;
    if ((group==ui::CubeArt || group==ui::BallArt) && id==ui::sizes[group]) id=0;
    image(ui::titles[group],205,116);
    char msg[16];
    snprintf(msg,sizeof msg,"%d/%d",g.cursor+1,ui::sizes[group]);
    text(msg,205,126,white);
    text("Q/E TYPE",31,127,aqua);
    if (g.hint>0 && pr.chosen[group]==g.cursor) {
        snprintf(msg,sizeof msg,"EQUIPPED %d",id);
        text(msg,120,126,lime);
    } else text("Z/X PAGE   C COLOR",120,126,white);
}

void Canvas::paints(const Game& g) {
    const auto& pr=g.profile;
    menuBackground(g,0x6a25ea,H);
    image(ui::back,11,12);
    frame(30,24,180,96,1);
    uint32_t colors[3];
    for (int i=0;i<3;++i) {
        int x=73+i*50;
        colors[i]=ui::paint[i==g.channel?g.tone:pr.colors[i]];
        roundBox(x-23,5,46,16,i==g.channel?white:ink);
        roundBox(x-22,6,44,14,color(colors[i]));
        int lum=(colors[i]>>16)*3+((colors[i]>>8)&255)*6+(colors[i]&255);
        if (lum>1500) roundBox(x-18,8,36,11,ink,18);
        text(i==0?"COL 1":i==1?"COL 2":"GLOW",x,9,white);
    }
    setPaint(colors[0],colors[1],colors[2]);
    image(pr.settings&Glow?ui::checkYes:ui::checkNo,218,13);
    for (int i=0;i<ui::Paints;++i) {
        int x=43+i%12*14,y=32+i/12*10;
        box(x-6,y-4,12,9,ink);
        box(x-5,y-3,10,7,color(ui::paint[i]));
        box(x-5,y-3,10,1,white,7);
        if (i==pr.colors[g.channel]) {
            dot(x-1,y,white); dot(x,y+1,white); dot(x+1,y,white); dot(x+2,y-1,white);
        }
        if (i==g.tone) cursor(x,y,12,8,white);
    }
    for (int i=0;i<3;++i) {
        int form=(pr.body+i)%ui::Trail;
        avatar(pr,form,pr.chosen[form],15,44+i*29,18,0,false,true);
        form=(pr.body+i+3)%ui::Trail;
        avatar(pr,form,pr.chosen[form],225,44+i*29,18,0,false,true);
    }
    text("Q/E CHANNEL   ENTER APPLY   F GLOW",120,124,white);
}

void Canvas::hub(const Game& g) {
    menuBackground(g,0x084bdf,H);
    image(ui::back,11,12);
    image(ui::door,227,12);
    image(ui::corner,12,123);
    image(ui::corner,228,123,4);
    image(ui::tabLine,120,2);
    image(ui::tabLine,120,133,8);
    if (g.hubButton) cursor(g.hubButton==1?227:11,12,20,20,gold);
    for (int i=0;i<15;++i) {
        int x=44+(i%5)*38,y=29+(i/5)*37;
        if (!g.hubButton && g.tile==i) halo(x,y,25,gold,25);
        image(ui::tiles[i],x,y);
        if (!g.hubButton && g.tile==i) cursor(x,y,36,36,gold);
    }
}

void Canvas::settings(const Game& g) {
    box(0,0,W,H,ink,21);
    for (int x=65;x<180;x+=110) {
        image(ui::chain,x,4);
        image(ui::chain,x,18);
    }
    roundBox(32,17,178,116,ink,17);
    frame(32,14,176,116);
    for (int i=0;i<5;++i) {
        image(ui::side,35,25+23*i);
        image(ui::side,205,25+23*i,4);
    }
    image(ui::top,120,15);
    image(ui::foot,120,129);
    image(ui::settings,120,26);
    image(ui::mainIcons[9],35,20);
    for (int i=0;i<7;++i) {
        int x=optX[i],y=optY[i];
        const auto& btn=i<4?ui::button:ui::smallButton;
        image(btn,x,y);
        image(ui::settingsText[i],x,y);
        if (g.settingFocus==i) cursor(x,y,btn.w+2,btn.h+1);
    }
    for (int i=7;i<=8;++i) {
        int x=optX[i],y=optY[i];
        int val=i==7?g.profile.musicVol:g.profile.fxVol;
        image(i==7?ui::music:ui::sfx,x,94);
        box(x-31,y-2,63,5,ink);
        box(x-30,y-1,61,3,dim,11);
        box(x-30,y-1,val*6,3,aqua);
        image(ui::slider,x-30+val*6,y);
        if (g.settingFocus==i) cursor(x,y,68,12);
    }
    image(ui::menu,111,119);
    image(g.profile.settings&MenuSong?ui::checkYes:ui::checkNo,134,119);
    if (g.settingFocus==9) cursor(119,119,46,12);
}

void Canvas::panel(const Game& g) {
    const Profile& pr=g.profile;
    box(0,0,W,H,ink,21);
    frame(26,12,188,112,g.page==Scores || g.page==Browser);
    image(ui::mainIcons[9],29,17);
    auto label=[&](const char* title) { goldLabel(title,120,26); };
    auto nav=[&]() { image(arrow,43,65); image(arrow,197,65,4); };
    auto line=[&](const char* msg,int i,Pixel c=white) { text(msg,120,41+i*14,c); };
    auto field=[&](const char* title,int y,unsigned n) {
        char msg[16]; snprintf(msg,sizeof msg,"%u",n);
        text(title,47,y,white,false);
        text(msg,194-6*int(strlen(msg)),y,gold,false);
    };
    auto goal=[&](const char* title,int i,int count,int target) {
        char msg[48]; snprintf(msg,sizeof msg,"%s  %d/%d",title,lo(count,target),target);
        text(msg,48,41+i*18,count>=target?lime:white,false);
        image(count>=target?ui::checkYes:ui::checkNo,187,45+i*18);
    };
    const int row=g.row;
    char msg[48];
    switch (g.page) {
    case Website:
        goldLabel(linkTitles[g.link],120,25);
        box(79,34,82,82,white);
        for (int j=0;j<1089;++j)
            if (links[g.link][j>>3]&(1<<(j&7))) box(87+(j%33)*2,42+(j/33)*2,2,2,0);
        text("SCAN",54,64,gold);text("QR",54,77,white);
        text("BACK",185,70,aqua);
        break;
    case WorldMap:
        label("THE MAP");
        image(ui::tiles[5],120,58);
        line("COMING SOON",3,gold);
        line("GD 2.2.145",4,aqua);
        line("ENTER BACK",5);
        break;
    case Vault:
        label("VAULT OF SECRETS");
        image(ui::door,120,42);
        roundBox(39,53,162,16,ink,23);
        for (int i=0;i<19;++i) {
            char single[]={g.code[i]?g.code[i]:'-',0};
            text(single,48+i*8,57,white);
        }
        cursor(48+row*8,61,8,12,gold);
        line(g.prize>0?"5 DIAMONDS":g.prize==-2?"ALREADY CLAIMED":g.prize?"WRONG CODE":"ENTER A CODE",3,gold);
#ifdef ESP_PLATFORM
        line("TYPE CODE   BACK ERASE",4);
        line("ENTER CHECK",5,lime);
#else
        line("A/D MOVE   W/S LETTER",4);
        line("ENTER CHECK   R CLEAR",5,lime);
#endif
        break;
    case Shop:
        label("THE SHOP");nav();
        image(ui::titles[g.group],120,40);
        for (int j=-1;j<=1;++j) {
            int idx=mod(row+j,ui::sizes[g.group]);
            avatar(pr,g.group,idx,120+j*43,63,j?18:28,0,false,true);
        }
        snprintf(msg,sizeof msg,"ICON %d   OWNED",row+1);
        line(msg,3,gold);
        line("Q/E TYPE   A/D ICON",4);line("ENTER EQUIP",5,lime);
        break;
#include "search.inc"
    case Options: case Graphics:
        image(ui::normalText[g.page==Options?4:5],120,26);
        for (int i=0;i<5;++i) {
            int k=i+(g.page==Options?0:5), y=41+i*15;
            if (i==row) roundBox(42,y-6,156,13,ink,15);
            text(toggleNames[k],53,y-3,i==row?gold:white,false);
            image(pr.settings&(1<<k)?ui::checkYes:ui::checkNo,185,y);
        }
        text("ENTER TO TOGGLE",120,110,aqua);
        break;
    case Account:
        image(ui::profileTitle,120,25);
        text("LOCAL PLAYER",120,37,aqua);
        roundBox(45,48,150,20,ink,16);
        for (int i=0;i<10;++i) {
            char single[]={pr.name[i],0};
            goldLabel(single,57+i*14,58);
        }
        cursor(57+row*14,58,14,14);
        for (int i=0;i<9;++i) avatar(pr,i,pr.chosen[i],52+i*17,82,15,0,false,true);
        line("A/D MOVE   W/S LETTER",4);
        line("ENTER SAVE   H ACCOUNT",5,lime);
        break;
    case Songs:
        image(ui::normalText[7],120,26);
        nav();
        if (row) image(names[row-1],120,52); else image(ui::menu,120,52);
        if (g.jukebox>=0) {
            box(114,68,4,14,lime); box(122,68,4,14,lime);
        } else image(resume,120,75);
        line(g.music?"A/D TRACK    ENTER PLAY":"ADD MUSIC ON SD",4,g.music?white:gold);
        line(g.jukebox>=0?"PLAYING":"MENU MUSIC",5,aqua);
        break;
    case Stats:
        image(ui::normalText[1],120,25);
        field("ATTEMPTS",38,pr.visits); field("JUMPS",51,pr.jumps);
        field("DEATHS",64,pr.deaths); field("CLEARS",77,pr.clears);
        field("STARS",90,pr.stars()); field("COINS",103,pr.coinsFound());
        break;
    case Trophy:
        image(ui::normalText[2],120,25);
        goal("FIRST CLEAR",0,pr.beaten(),1); goal("HALFWAY",1,pr.beaten(),5);
        goal("ALL STARS",2,pr.stars(),55); goal("ALL COINS",3,pr.coinsFound(),30);
        line("ALL ICONS UNLOCKED",5,aqua);
        break;
    case Quests:
        label("QUESTS");
        for (int i=0;i<3;i++) {
            if (i==row) roundBox(40,37+18*i,160,16,ink,15);
            goal(i==0?"STARS":i==1?"COINS":"ORBS",i,pr.quest(i),pr.needed(i));
        }
        snprintf(msg,sizeof msg,"DIAMONDS %u",pr.diamonds);line(msg,4,aqua);
        if (g.prize) snprintf(msg,sizeof msg,"CLAIMED +%d",g.prize);
        else snprintf(msg,sizeof msg,"ENTER CLAIM +%d",5+row*5);
        line(msg,5,lime);
        break;
    case Paths: {
        label("PATHS");
        for (int i=0;i<Count;++i) {
            int x=56+i%5*32,y=47+i/5*26;
            if (pr.path==i) halo(x,y,16,gold,32);
            badge(i,x,y);
            if (pr.path==i) image(ui::checkYes,x+8,y+7);
            if (row==i) cursor(x,y,23,23,gold);
        }
        snprintf(msg,sizeof msg,"%s  %d/100  RANK %d",pathNames[row],pr.pathStars[row],pr.pathStars[row]/10);
        text(msg,120,88,white);
        bar(48,99,144,5,pr.pathStars[row],lime);
        line(pr.pathStars[row]>=100?"PATH COMPLETE":row==pr.path?"ACTIVE  +5 GEMS PER RANK":"ENTER ACTIVATE",5,gold);
        break;
    }
    case Browser: case Scores: case Duel: {
        bool browser=g.page==Browser,duel=g.page==Duel;
        label(duel?"VERSUS":browser?hubNames[g.tile]:"SCORES");
        int n=browser?g.listCount():Count;
        if (!n) {
            line("NO SAVED LEVELS",1,gold); line("PRESS F IN LEVEL SELECT",3);
            line("ENTER TO BROWSE",5,lime);
            break;
        }
        int i=duel?pr.selected:browser?g.listLevel(row):row;
        if (n>1) nav();
        image(names[i],120,46);
        if (pr.favorites&(1<<i)) image(star,196,26);
        if (duel) {
            line("TWO PLAYERS   ONE DEVICE",2,aqua);
            line("ONE ATTEMPT EACH",3); line("ENTER  PLAYER 1",5,lime);
        } else {
            medals(pr.coins[i],93,66);
            digits(pr.best[i],134,66,true);
            bar(55,78,130,6,pr.best[i],lime);
            if (browser && (g.tile==13 || g.tile==11)) {
                snprintf(msg,sizeof msg,"Q/E GROUP %d    %d/%d",g.list+1,row+1,n);
            } else snprintf(msg,sizeof msg,"OFFLINE   %d/%d",row+1,n);
            line(msg,4,aqua);
            line("ENTER SELECT   F SAVE",5,white);
        }
        break;
    }
    case DuelScore:
        label("VERSUS");
        snprintf(msg,sizeof msg,"PLAYER 1    %d%%",g.first); line(msg,0,lime);
        if (g.versus==1) {
            line("PASS TO PLAYER 2",2);
            line("ENTER TO START",4,gold);
        } else {
            snprintf(msg,sizeof msg,"PLAYER 2    %d%%",g.second); line(msg,1,aqua);
            line(g.first==g.second?"DRAW":g.first>g.second?"PLAYER 1 WINS":"PLAYER 2 WINS",3,gold);
            line("ENTER TO FINISH",5);
        }
        break;
    case RateGame:
        label("RATE");
        line("YOUR LOCAL RATING",0);
        for (int k=0;k<5;++k) image(k<=row?star:emptyCoin,68+26*k,68);
        line("A/D SELECT",4); line("ENTER GOOGLE PLAY",5,lime);
        break;
    case Chest: {
        label("DAILY REWARDS");
        for (int j=0;j<2;++j) {
            int x=81+j*78;
            roundBox(x-36,36,72,41,ink,14);
            badge(10+3*j+(g.prize&&row==j?2:pr.cooldown(j)?0:1),x,49);
            if (row==j) cursor(x,56,74,43,gold);
            unsigned left=pr.cooldown(j);
            if (left) snprintf(msg,sizeof msg,"%02u:%02u:%02u",left/3600,left/60%60,left%60);
            text(left?msg:j?"24 HOURS":"4 HOURS",x,64,left?white:lime);
        }
        snprintf(msg,sizeof msg,"%u ORBS   %u GEMS",pr.orbs,pr.diamonds);
        text(msg,120,86,aqua);
        if (g.prize) snprintf(msg,sizeof msg,"+%d ORBS   +%d GEMS",g.prize,row?10:3);
        line(g.prize?msg:pr.cooldown(row)?"PLAY TIME TO REFILL":"ENTER OPEN",5,gold);
        break;
    }
    case News:
        label("NEWS");
        image(ui::mainIcons[8],120,52);
#ifdef GD_DECK
        line("OFFICIAL FEED / WI-FI",2,gold);
        line("RESTART IN DECKDUO",3,white);
        line(communityView().error?"CANNOT SAVE REQUEST":"ENTER NEWS   H WEBSITE",5,lime);
#else
        line("GEOMETRY DASH  2.2.145",3,gold);
        line("ENTER WEBSITE",5,lime);
#endif
        break;
    case ExitGame:
#ifdef ESP_PLATFORM
        label("RESTART"); line("RESTART CARDPUTER",1);
#else
        label("QUIT"); line("LEAVE THE GAME",1);
#endif
        image(ui::button,83,85); image(ui::button,157,85);
        goldLabel("NO",83,85); goldLabel("YES",157,85);
        cursor(83+row*74,85,66,17);
        break;
    case HowTo:
        image(ui::normalText[8],120,25);
        line("SPACE  JUMP OR FLY",0,lime); line("TAP AGAIN ON ORBS",1);
        line("BALL  FLIP GRAVITY",2); line("P PRACTICE   Z/X MARKS",3);
        line("R RETRY    ENTER PAUSE",4); line("BACKSPACE  RETURN",5,aqua);
        break;
    case GarageHelp:
        image(ui::garageTitle,120,25);
        line("1207 ICONS ALL UNLOCKED",0,lime);
        line("WASD MOVE   ENTER EQUIP",1); line("Q/E TYPE    Z/X PAGE",2);
        line("C PALETTE   F SHIP FIRE",3);
        line("R RANDOM    T TEST",4); line("BACKSPACE  RETURN",5,aqua);
        break;
    case Help:
        image(ui::normalText[6],120,25);
        if (g.parent==Editor) {
            line("WASD MOVE    Q/E TOOL",0);
            line("SPACE PLACE    R REMOVE",1); line("Z/X SCROLL   C FORM",2);
            line("F MUSIC   G GARAGE",3); line("ENTER PLAYTEST",4,lime);
        } else {
            line("WASD MOVE   ENTER SELECT",0); line("G GARAGE   O SETTINGS",1);
            line("T DEMO   P PRACTICE",2); line("SPACE JUMP   R RETRY",3);
            line("M MUTE   -/+ VOLUME",4);
        }
        line(g.parent==Editor?"ENTER EDITOR GUIDE":"ENTER FAQ   BACK RETURN",5,aqua);
        break;
    }
}

void Canvas::editor(const Game& g) {
    int start=lo(hi(0,g.editX-8),GridW-18);
    menuBackground(g,0x186fe0,102);
    image(ui::back,11,12);
    image(ui::normalText[0],117,12);
    image(resume,224,14);
    int form=g.profile.body;
    avatar(g.profile,form,g.profile.chosen[form],39,13,16,0,false,true);
    image(ui::titles[form],53,28);
    char msg[40];
    snprintf(msg,sizeof msg,"X %d/%d  F SONG %d",g.editX+1,GridW,g.profile.selected+1);
    text(msg,159,24,aqua);
    for (int u=0;u<=18;++u) box(21+11*u,35,1,67,white,10);
    for (int v=0;v<=6;++v) box(21,35+11*v,199,1,white,10);
    for (int u=0;u<18;++u) for (int v=0;v<GridH;++v) {
        int x=27+u*11,y=96-v*11;
        int id=brushes[g.profile.map[(start+u)*GridH+v]];
        if (id) image(scenery[id],x,y+(isPad(id)?4:0));
        if (start+u==g.editX && v==g.editY) {
            box(x-5,y-5,10,10,lime,9);
            cursor(x,y,12,12,gold);
        }
    }
    image(ui::nextPage,10,67);
    image(ui::nextPage,230,67,4);
    bar(21,104,199,4,(g.editX+1)*100/GridW,aqua);
    roundBox(15,110,210,24,ink,23);
    for (int i=0;i<Brushes;++i) {
        int x=30+i*20;
        if (!i) text("X",x,118,white);
        else if (isPortal(brushes[i])) text(brushes[i]==13?"SH":"CU",x,118,aqua);
        else image(scenery[brushes[i]],x,122);
        if (g.brush==i) cursor(x,122,18,18,lime);
    }
}

void Canvas::trail(const Game& g,int x,int y,int cam) {
    const auto& player=g.player;
    if (player.grounded && freeRun(player.mode)) return;
    int style=g.profile.chosen[ui::Trail];
    const auto* pixels=spritePixels(ui::streaks[style]);
    if (!pixels) return;
    int prev=y,dist=0;
    for (int i=0;i<g.trailCount && dist<42;++i) {
        int tick=(player.tick-1)%4+1+i*4;
        int next=cam-px(g.trailY[(g.trailIndex+24-i)%25]);
        int end=px(baseSpeed*.9f*.25f*tick);
        if (end<=dist) continue;
        int segments=hi(end-dist,hi(prev-next,next-prev));
        for (int j=0;j<segments;++j) {
            int d=dist+(end-dist)*j/segments;
            if (d>=42) break;
            int py=prev+(next-prev)*j/segments;
            int radius=style==0 && player.mode!=Wave?1:style==4?hi(1,4-d/10):2;
            for (int k=-radius;k<=radius;++k) {
                uint16_t src=pixels[(41-d)*9+4+k*4/radius];
                int alpha=(src>>12)*(42-d)/22;
                if (!alpha) continue;
                Pixel c=style==1 || style==6?rgb(((src>>8)&15)*17,((src>>4)&15)*17,(src&15)*17):detailColor;
                dot(x-d,py+k,c,alpha);
            }
        }
        dist=end;
        prev=next;
    }
}
