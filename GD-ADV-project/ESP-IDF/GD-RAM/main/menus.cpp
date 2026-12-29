#include "game.h"
#include <string.h>

namespace gd {
const uint8_t brushes[Brushes]={0,1,8,39,35,36,140,141,13,12};
const char* const hubNames[15]={"CREATE","SAVED","SCORES","QUESTS","VERSUS","THE MAP","DAILY",
    "WEEKLY","EVENT","GAUNTLETS","FEATURED","LISTS","PATHS","MAP PACKS","SEARCH"};
const char* const toggleNames[10]={"PROGRESS BAR","PERCENTAGE","ATTEMPTS","AUTO RETRY","AUTO CHECKPOINT",
    "PARTICLES","BACKGROUND","PORTAL FLASH","TRAIL","GLOW"};
const int mainX[MainCount]={69,120,171,224,75,105,135,165,218,11,17,9,20,31,42,53,23};
const int mainY[MainCount]={63,63,63,64,114,114,114,114,113,11,73,122,122,122,122,122,107};
const char* const pathNames[10]={"FIRE","ICE","POISON","SHADOW","LAVA","EARTH","BLOOD","METAL","LIGHT","SOUL"};
const int optX[10]={84,156,84,156,72,120,168,77,163,120};
const int optY[10]={43,43,61,61,79,79,79,106,106,120};

namespace {
int wrap(int v,int n) { return (v%n+n)%n; }
int clamp(int n,int a,int b) { return n<a?a:n>b?b:n; }
int diff(int v) { return v<0?-v:v; }
constexpr unsigned Yes=Jump|Accept;
int moveGrid(int pos,int dx,int dy,int width,int count) {
    if (dx) return wrap(pos+dx,count);
    if (dy) {
        int col=pos%width, dst=pos+width*dy;
        if (dst<0) return col+(count-1-col)/width*width;
        return dst<count ? dst:col;
    }
    return pos;
}
}

// Positions are a function of simulated time, independent of SD latency and
// the display frame rate. A skin is picked only once per crossing.
MenuActor actor(int clock,int lane) {
    static constexpr uint8_t flyers[]={ui::ShipArt,ui::Wave,ui::UFO,ui::Swing,ui::Wave,ui::Jetpack,ui::ShipArt};
    static constexpr uint8_t runners[]={ui::CubeArt,ui::BallArt,ui::Robot,ui::Spider};
    int step=lane?3:2, tick=clock/step+(lane?57:195), turn=tick/300;
    int x=tick%300-26,form=lane?runners[turn%4]:flyers[turn%7];
    int phase=turn*23+lane*37, size=lane?13:form==ui::ShipArt?22:17;
    int y=96-size/2,angle=0;
    if (lane) {
        int hop=wrap(x+phase,117),dur=form==ui::Robot?84:57;
        if (form==ui::BallArt) angle=x*8;
        if (form==ui::Spider) y-=hop<42?38:0;
        else if (hop<dur) {
            y-=hop*(dur-hop)/45;
            if (form==ui::CubeArt) angle=hop*180/dur;
        }
    } else {
        int a=wrap(x+phase,144),h=a<72?a:144-a;
        y=85-h*(72-h)/29;
        angle=(a<72?1:-1)*(h-36);
        if (form==ui::Wave) {
            int saw=wrap(x+phase,88);
            y=87-(saw<44?saw:88-saw);angle=saw<44?-45:45;
        } else if (form==ui::UFO) angle=0;
    }
    int skin=(turn*31+form*33+lane*47+39)%ui::sizes[form];
    return {form,skin,x,y,size,angle,(turn*5+lane*3+10)%12,(turn*7+lane*4+3)%13,phase};
}

unsigned Profile::quest(int i) const {
    unsigned n=i==0?unsigned(stars()):i==1?unsigned(coinsFound()):orbs;
    return n>claimed[i]?n-claimed[i]:0;
}
unsigned Profile::needed(int i) const { return i==0?5:i==1?3:100; }

int Profile::stars() const {
    int total=0;
    for (int i=0;i<Count;++i) if (best[i]==100) total+=levels[i].stars;
    return total;
}
int Profile::beaten() const {
    int n=0;
    for (int v:best) n+=v==100;
    return n;
}
int Profile::coinsFound() const {
    int n=0;
    for (int bits:coins) n+=(bits&1)+((bits>>1)&1)+((bits>>2)&1);
    return n;
}

void Game::open(Page which,Screen origin) {
    parent=origin;
    page=which;
    row=0;
    jukebox=-1;
    prize=0;
    if (page==Vault) memset(code,0,sizeof code);
    if (page==Paths) row=profile.path;
    if (page==Shop) { group=profile.body;cursor=row=profile.chosen[group]; }
    if (page==RateGame) row=profile.rating ? profile.rating-1:4;
    if (page==Songs) row=profile.selected+1;
    setScreen(Panel);
}
void Game::website(int index, Screen origin) {
    link=index;
    open(Website,origin);
}

void Game::equip() {
    profile.chosen[group]=cursor;
    if (group<ui::Trail) profile.body=group;
    if (group==ui::Trail) profile.settings|=Trace;
    if (group==ui::Explosion) profile.settings|=Particles;
    ++profile.sequence;
    hint=160;
}
void Game::shuffle() {
    uint32_t seed=uint32_t(clock)+profile.sequence;
    auto pick=[&](uint32_t n) {
        seed=1664525u*seed+1013904223u;
        return (seed>>8)%n;
    };
    for (int i=0;i<ui::Categories;++i) profile.chosen[i]=pick(ui::sizes[i]);
    profile.fire=pick(6);
    profile.colors[0]=pick(ui::Paints);
    do { profile.colors[1]=pick(ui::Paints); } while (profile.colors[0]==profile.colors[1]);
    profile.colors[2]=pick(ui::Paints);
    cursor=profile.chosen[group];
    ++profile.sequence;
}
void Game::playMap(bool preview) {
    built=levels[profile.selected];
    built.name=preview?"Test Run":"My Level";
    built.objects=blocks;
    built.size=0;
    built.finish=(GridW+10)*30;
    for (int x=0;x<GridW;++x) for (int y=0;y<GridH;++y) {
        uint8_t id=brushes[profile.map[x*GridH+y]];
        if (preview) {
            id=0;
            if (y==0 && (x%16)==8) id=8;
            if (y==3 && (x%16)==7) id=36;
            if (y==0 && (x%32)==21) id=35;
        }
        if (!id) continue;
        int height=isPad(id)?3:isPortal(id)?90:15;
        blocks[built.size++]={int16_t(165+x*30),int16_t(y*30+height),id,0};
    }
    custom=true;
    testing=preview;
    start();
}

// These collections use local progress and the installed levels. No network or clock required.
int Game::dailyPick(int i) const {
    if (i==6) return (profile.clears+1)%5;
    if (i==7) return 5+(profile.clears/5+2)%5;
    return (3+profile.beaten()*3)%Count;
}
int Game::listCount() const {
    if (tile>=6 && tile<=8) return 1;
    if (tile==1) {
        int n=0;
        for (int i=0;i<Count;++i) n+=(profile.favorites>>i)&1;
        return n;
    }
    if (tile==9 || tile==10 || tile==13) return 5;
    return Count;
}
int Game::listLevel(int idx) const {
    if (tile==1) {
        for (int i=0;i<Count;++i) if ((profile.favorites>>i)&1 && idx--==0) return i;
        return profile.selected;
    }
    if (tile>=6 && tile<=8) return dailyPick(tile);
    if (tile==9) return idx+5;
    if (tile==10) return (idx*3+1)%Count;
    if (tile==13) return idx+list*5;
    if (tile==14) {
        static constexpr int alphabetical[]={1,4,5,8,3,6,2,0,7,9};
        return alphabetical[idx];
    }
    if (tile==11 && list) return Count-1-idx;
    return idx;
}
void Game::launchTile() {
    list=0;
#ifdef GD_DECK
    if (tile==1) { showCommunity(Hub);return; }
    if (tile==14) { showSearch();return; }
    if (tile==2 || (tile>=6 && tile<=11) || tile==13) { open(Catalog,Hub);return; }
#endif
    switch (tile) {
    case 0: setScreen(Editor); break;
    case 2: open(Scores,Hub); break;
    case 3: open(Quests,Hub); break;
    case 4: open(Duel,Hub); break;
    case 5: open(WorldMap,Hub); break;
    case 12: open(Paths,Hub); break;
    default: open(Browser,Hub); break;
    }
}

void Game::navigate(unsigned keys) {
    if (screen==Panel && page==News && (keys&(Accept|Jump))) { communityKeys(keys);return; }
    if (screen==Panel && (page==Community || page==Search || page==Catalog)) { communityKeys(keys);return; }
    if ((screen==Main||screen==Select||screen==Hub)&&(keys&Internet)) {showCommunity(screen);return;}
    const int dx=!!(keys&Right)-!!(keys&Left),dy=!!(keys&Down)-!!(keys&Up);
    const int change=!!(keys&Next)-!!(keys&Prev),skip=!!(keys&Undo)-!!(keys&Mark);
    const bool ok=keys&Yes;
    auto levelChange=[&](int n) {
        profile.selected=wrap(n,Count);
        ++profile.sequence;
        age=0;
    };
    if (keys&(Yes|Back|Config|Style|Paint|Favorite|Guide)) sound(Click);
    if (keys&Back) {
        switch (screen) {
        case Main: open(ExitGame,Main); break;
        case Garage: setScreen(garageOrigin); break;
        case Palette: setScreen(Garage); break;
        case Settings: setScreen(settingsOrigin); break;
        case Panel: versus=0; jukebox=-1; setScreen(parent); break;
        case Editor: setScreen(Hub); break;
        default: setScreen(Main); break;
        }
        return;
    }
    if (screen!=Panel && (keys&Guide)) {
        open(screen==Garage || screen==Palette ? GarageHelp:Help,screen);
        return;
    }
    if ((screen==Main || screen==Select || screen==Hub || screen==Editor) && (keys&Style)) {
        garageOrigin=screen;
        group=profile.body;
        cursor=profile.chosen[group];
        setScreen(Garage);
        return;
    }
    if ((screen==Main || screen==Select || screen==Hub || screen==Garage) && (keys&Config)) {
        settingsOrigin=screen;
        settingFocus=0;
        setScreen(Settings);
        return;
    }
    if ((screen==Main || screen==Select) && (keys&(Train|Demo))) {
        start((keys&Train) && !(keys&Demo),keys&Demo);
        return;
    }
    if (screen==Main) {
        if (dx) {
            if (mainFocus==16) mainFocus=dx>0?4:8;
            else if (mainFocus>=11) {
                mainFocus+=dx;
                if (mainFocus==10) mainFocus=8;
                if (mainFocus==16) mainFocus=4;
            }
            else if (mainFocus==9) mainFocus=10;
            else if (mainFocus==10) mainFocus=dx>0?0:3;
            else if (mainFocus<4) {
                mainFocus+=dx;
                if (mainFocus<0 || mainFocus>3) mainFocus=10;
            }
            else if (mainFocus==4 && dx<0) mainFocus=15;
            else if (mainFocus==8 && dx>0) mainFocus=11;
            else mainFocus+=dx;
        }
        if (dy) {
            static constexpr uint8_t down[]={4,5,7,8,0,1,1,2,3,10,16,10,10,10,10,0,12};
            static constexpr uint8_t up[]={10,9,9,9,0,1,1,2,3,1,9,16,16,16,16,16,10};
            mainFocus=dy>0?down[mainFocus]:up[mainFocus];
        }
        if (!ok) return;
        switch (mainFocus) {
        case 0: navigate(Style); break;
        case 1: setScreen(Select); break;
        case 2: setScreen(Hub); break;
        case 3: open(Chest,Main); break;
        case 4: open(Trophy,Main); break;
        case 5: navigate(Config); break;
        case 6: open(Stats,Main); break;
        case 7: website(6,Main); break;
        case 8: open(News,Main); break;
        case 9: open(ExitGame,Main); break;
        case 10: open(Account,Main); break;
        default: website(mainFocus-11,Main); break;
        }
    } else if (screen==Select) {
        if (dx || change) { levelChange(profile.selected+dx+change); sound(Click); }
        if (keys&Favorite) { profile.favorites^=1u<<profile.selected; ++profile.sequence; hint=180; }
        if (ok) start();
    } else if (screen==Hub) {
        if (change) hubButton=wrap(hubButton+change,3);
        if (hubButton && (dx||dy)) hubButton=0;
        if (hubButton) {
            if (ok) {
                int button=hubButton;hubButton=0;
                if (button==1) open(Vault,Hub); else setScreen(Main);
            }
            return;
        }
        if (dx) tile=tile/5*5+wrap(tile%5+dx,5);
        if (dy) tile=wrap(tile+dy*5,15);
        if (ok) launchTile();
    } else if (screen==Garage) {
        if (keys&Train) { open(Shop,Garage); return; }
        if (keys&Paint) {
            tone=profile.colors[channel];
            setScreen(Palette);
            return;
        }
        if (change) {
            group=wrap(group+change,ui::Categories);
            cursor=profile.chosen[group];
            hint=0;
        }
        if (skip) {
            int base=wrap(cursor/ui::PerPage+skip,ui::pages(group))*ui::PerPage;
            cursor=clamp(base+cursor%ui::PerPage,base,ui::sizes[group]-1);
        }
        if (dx || dy) cursor=moveGrid(cursor,dx,dy,12,ui::sizes[group]);
        if (keys&Retry) shuffle();
        if (keys&Favorite) {
            profile.fire=(profile.fire+1)%6;
            ++profile.sequence;
            hint=200;
        }
        if (ok || (keys&Demo)) equip();
        if (keys&Demo) playMap(true);
    } else if (screen==Palette) {
        if (keys&Paint) { setScreen(Garage); return; }
        if (keys&(Favorite|Style)) { profile.settings^=Glow; ++profile.sequence; }
        if (change) {
            channel=wrap(channel+change,3);
            tone=profile.colors[channel];
        }
        tone=moveGrid(tone,dx,dy,12,ui::Paints);
        if (ok) {
            profile.colors[channel]=tone;
            if (channel==2) profile.settings|=Glow;
            ++profile.sequence;
        }
    } else if (screen==Settings) {
        if (keys&Config) { setScreen(settingsOrigin); return; }
        if (dy) {
            static constexpr int up[]={9,9,0,1,2,2,3,4,6,7};
            static constexpr int down[]={2,3,4,6,7,7,8,9,9,0};
            settingFocus=dy>0?down[settingFocus]:up[settingFocus];
        }
        if (dx) {
            if (settingFocus<4) settingFocus^=1;
            else if (settingFocus<7) settingFocus=4+wrap(settingFocus-4+dx,3);
            else if (settingFocus<9) {
                uint8_t& vol=settingFocus==7?profile.musicVol:profile.fxVol;
                vol=clamp(vol+dx,0,10);
                ++profile.sequence;
                sound(Click);
            } else settingFocus=dx<0?7:8;
        }
        if (change) settingFocus=wrap(settingFocus+change,10);
        if (ok) {
            if (settingFocus<7) open(Page(settingFocus),Settings);
            else if (settingFocus<9) settingFocus=15-settingFocus;
            else { profile.settings^=MenuSong; ++profile.sequence; }
        }
    } else if (screen==Editor) {
        editX=clamp(editX+dx+skip*16,0,GridW-1);
        editY=clamp(editY-dy,0,GridH-1);
        brush=wrap(brush+change,Brushes);
        if (keys&Paint) { profile.body=(profile.body+1)%ui::Trail; ++profile.sequence; }
        if (keys&Favorite) levelChange(profile.selected+1);
        if (keys&(Jump|Retry)) {
            uint8_t& cell=profile.map[editX*GridH+editY];
            cell=(keys&Retry) || cell==brush ? 0:brush;
            ++profile.sequence;
        }
        if (keys&(Accept|Demo)) playMap();
    } else if (screen==Panel) {
        int step=dx+dy+change;
        switch (page) {
        case Options: case Graphics:
            row=wrap(row+dy+change,5);
            if (ok || dx) {
                profile.settings^=1u<<(row+(page==Graphics?5:0));
                ++profile.sequence;
            }
            break;
        case Account:
            if (keys&Guide) { website(9,parent);break; }
            row=wrap(row+dx,10);
            if (dy || change) {
                static constexpr char choices[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
                int n=strlen(profile.name);
                for (int i=n;i<10;++i) profile.name[i]=' ';
                auto where=strchr(choices,profile.name[row]);
                profile.name[row]=choices[wrap((where?int(where-choices):0)-dy+change,37)];
                for (int i=9;i>0 && profile.name[i]==' ';--i) profile.name[i]=0;
                ++profile.sequence;
            }
            if (ok) setScreen(parent);
            break;
        case Songs:
            if (step) { row=wrap(row+step,Count+1); jukebox=-1; }
            if (ok) { jukebox=jukebox==row?-1:row; songTick=0; }
            break;
        case RateGame:
            row=wrap(row+step,5);
            if (ok) { profile.rating=row+1; ++profile.sequence; website(8,parent); }
            break;
        case Help:
            if (ok) website(parent==Editor?11:10,parent);
            break;
        case News:
            if (keys&Guide) website(7,parent);
#ifndef GD_DECK
            else if (ok) website(7,parent);
#endif
            break;
        case Chest: {
            if (step) {row^=1;prize=0;}
            if (ok && !profile.cooldown(row)) {
                prize=(row?100:20)+clock%20;
                profile.orbs+=prize;profile.diamonds+=row?10:3;
                profile.chestAt[row]=profile.elapsed+(row?86400u:14400u);
                ++profile.sequence;
                sound(Pickup);
            }
            break;
        }
        case Quests:
            if (step) { row=wrap(row+step,3);prize=0; }
            if (ok && profile.quest(row)>=profile.needed(row)) {
                profile.claimed[row]+=profile.needed(row);
                prize=5+row*5;profile.diamonds+=prize;
                ++profile.sequence;sound(Pickup);
            }
            break;
        case Paths:
            row=moveGrid(row,dx+change,dy,5,10);
            if (ok) {profile.path=row;++profile.sequence;sound(Pickup);}
            break;
        case Vault: {
            static constexpr char choices[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
            if (keys&(Typed|Undo)) {
                int n=strlen(code);
                char ch=(keys>>24)&127;
                if (keys&Undo) {
                    if (!n) {setScreen(parent);break;}
                    code[n-1]=0;
                } else if (ch && strchr(choices,ch) && n<19) code[n]=ch;
                row=clamp(strlen(code),0,18);prize=0;
                break;
            }
            row=wrap(row+dx,19);
            if (dy||change) {
                const char* c=strchr(choices,code[row]?code[row]:' ');
                code[row]=choices[wrap(int(c-choices)-dy+change,37)];
                prize=0;
            }
            if (keys&Retry) {memset(code,0,sizeof code);row=prize=0;}
            if (ok) {
                static const char* const passwords[]={"OCTOCUBE","BRAIN POWER","SEVEN","GIMMIETHECOLOR","THECHICKENISONFIRE","GLUBFUB"};
                prize=-1;
                for (int i=0;i<6;++i) if (!strcmp(code,passwords[i])) {
                    if (profile.vaultCodes&(1<<i)) prize=-2;
                    else {
                        profile.vaultCodes|=1<<i;
                        profile.diamonds+=5;prize=5;++profile.sequence;sound(Pickup);
                    }
                }
            }
            break;
        }
        case Shop:
            if (change) {group=wrap(group+change,ui::Trail);row=profile.chosen[group];}
            row=wrap(row+dx+dy,ui::sizes[group]);
            cursor=row;
            if (ok) {equip();setScreen(Garage);}
            break;
        case ExitGame:
            if (step) row^=1;
            if (ok) { if (row) quit=true; else setScreen(Main); }
            break;
        case Duel:
            if (step) levelChange(profile.selected+step);
            if (ok) { versus=1; first=second=0; start(); }
            break;
        case DuelScore:
            if (ok) {
                if (versus==1) { versus=2; start(); }
                else { versus=0; setScreen(Hub); }
            }
            break;
        case Browser: case Scores: {
            if (change && page==Browser && (tile==11 || tile==13)) { list^=1; row=0; }
            int n=page==Scores ? Count:listCount();
            if (n) {
                row=wrap(row+dx+dy,n);
                int idx=page==Scores?row:listLevel(row);
                if (keys&Favorite) {
                    profile.favorites^=1u<<idx;
                    ++profile.sequence;
                    if (page==Browser && row>=listCount()) row=0;
                }
                if (ok) { levelChange(idx); setScreen(Select); }
            } else if (ok) setScreen(Select);
            break;
        }
        default: if (ok) setScreen(parent); break;
        }
    }
}

unsigned Game::point(int x,int y) {
    auto at=[&](int cx,int cy,int w,int h) { return diff(x-cx)<=w && diff(y-cy)<=h; };
    if (screen==Playing) return at(231,9,9,10)?Accept:Jump;
    if (screen==Pause) return x<87?Back:x>153 && !versus?Retry:Accept;
    if (screen==Victory || screen==Broken) return x<120?Jump:Accept;
    if (screen==Main) {
        for (int i=0;i<MainCount;++i) {
            int r=i==1?23:i<=2?17:i==8?16:i==16?17:i>=11?5:12;
            if (at(mainX[i],mainY[i],r,i==16?6:r)) { mainFocus=i; return Accept; }
        }
        if (at(222,15,12,10) && !profile.enabled) return Mute;
    } else if (screen==Settings) {
        if (x<31 || x>209 || at(35,21,10,9)) return Back;
        for (int i=0;i<10;++i) if (at(optX[i],optY[i],i<4?33:i<7?23:34,7)) {
            settingFocus=i;
            if (i!=7 && i!=8) return Accept;
            (i==7?profile.musicVol:profile.fxVol)=clamp((x-optX[i]+33)/6,0,10);
            ++profile.sequence;
            sound(Click);
            return 0;
        }
    } else if (screen==Panel) {
        if (x<24 || x>215 || at(29,17,11,10)) return Back;
        if (page==Search && !communityView().confirm) {
            row=y<45?0:1+clamp((y-53)/18,0,3)*2+(x>119);return Accept;
        }
        if (page==Options || page==Graphics) {
            if (y<34 || y>108) return 0;
            row=(y-34)/15;
        } else if (page==ExitGame || page==Chest) row=x>119;
        else if (page==Quests) row=clamp((y-35)/19,0,2);
        else if (page==Paths) row=clamp((x-40)/32,0,4)+5*(y>=62);
        else if (page==Vault && at(120,60,80,12)) {row=clamp((x-44)/8,0,18);return Up;}
        else if (page==Shop && (x<85||x>155)) return x<120?Left:Right;
        else if (page==RateGame) row=clamp((x-55)/26,0,4);
        else if (page==Account && at(120,58,75,14)) {
            row=clamp((x-50)/14,0,9); return Up;
        } else if ((page==Browser || page==Scores || page==Duel || page==Songs) && (x<60 || x>180))
            return x<120?Left:Right;
        return Accept;
    } else if (at(11,12,11,11)) return Back;
    else if (screen==Select) {
        if (x<25 || x>=215) return x<25 ? Left:Right;
        if (y>111) return x<85?Demo:x>155?Train:Favorite;
        return Accept;
    } else if (screen==Hub) {
        if (x>215 && y<35) { hubButton=1;return Accept; }
        hubButton=0;
        if (x>=25 && x<215 && y>=11 && y<122) {
            tile=(x-25)/38+5*((y-11)/37); return Accept;
        }
    } else if (screen==Garage) {
        if (x>213 && y<56) return y<33?Train:Paint;
        if (x<25 && y<55) return Guide;
        if (y<34 && x>=30 && x<210) { group=(x-30)/20; cursor=profile.chosen[group]; return 0; }
        if (y>=34 && y<52 && x>=32 && x<208) { group=(x-32)/16; cursor=profile.chosen[group]; return 0; }
        if (y>=56 && y<107) {
            if (x<24 || x>=216) return x<24 ? Mark:Undo;
            int idx=cursor/ui::PerPage*ui::PerPage+(x-24)/16+12*((y-56)/17);
            if (idx<ui::sizes[group]) { cursor=idx; return Accept; }
        }
        if (y>=110) {
            if (x<65) return Favorite;
            if (x>=175) return Demo;
            int pages=ui::pages(group);
            int pageNo=clamp((x-120+pages*8/2)/8,0,pages-1);
            cursor=clamp(pageNo*ui::PerPage+cursor%ui::PerPage,0,ui::sizes[group]-1);
        }
    } else if (screen==Palette) {
        if (y<27) {
            if (x>=201) return Favorite;
            channel=clamp((x-48)/50,0,2);
            tone=profile.colors[channel];
        } else if (x>=36 && x<204 && y<117) {
            int idx=(x-36)/14+(y-27)/10*12;
            if (idx<ui::Paints) { tone=idx; return Accept; }
        } else return Back;
    } else if (screen==Editor) {
        if (y>110) { brush=clamp((x-20)/20,0,Brushes-1); return 0; }
        if (y<30) return x>180?Accept:Paint;
        if (x<21 || x>=219) return x<21?Mark:Undo;
        int start=clamp(editX-8,0,GridW-18);
        editX=start+(x-21)/11; editY=clamp((101-y)/11,0,GridH-1);
        return Jump;
    }
    return 0;
}
}
