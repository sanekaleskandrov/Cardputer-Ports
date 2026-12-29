#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include "media.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <cstddef>
#include <initializer_list>
using namespace gd;
namespace replay {
#include "generated/routes.inc"
}

static void capture(const Game& g,const char* file) {
    static uint16_t rgb[Width*Height+2];
    rgb[0]=rgb[Width*Height+1]=0x1234;
    g.draw(rgb+1);
    assert(rgb[0]==0x1234 && rgb[Width*Height+1]==0x1234);
    char path[80];
    snprintf(path,sizeof path,"tests/%s.rgb",file);
    FILE* f=fopen(path,"wb");
    assert(f);
    fwrite(rgb+1,2,Width*Height,f);
    fclose(f);
}

static void saves() {
    // Only run inside a fresh sandbox created by the test script.
    Profile tmp;
    assert(!restore(tmp));
    uint8_t v1[36]={0x31,0x41,0x44,0x47,22};
    v1[8]=100; v1[18]=7; v1[28]=9; v1[29]=5; v1[30]=4; v1[31]=1;
    uint32_t hash=0;
    for (int i=0;i<32;++i) hash=hash*31+v1[i];
    memcpy(v1+32,&hash,sizeof hash);
    FILE* old=fopen("SD/GDADV/SAVE1.BIN","wb");
    assert(old && fwrite(v1,1,36,old)==36 && fclose(old)==0);
    assert(restore(tmp) && tmp.best[0]==100 && tmp.coins[0]==7 && tmp.selected==9 &&
           tmp.chosen[0]==5 && tmp.volume==4 && tmp.sequence==22);
    tmp.best[0]=58; tmp.sequence=23; tmp.coins[0]=0;
    for (int i=0;i<ui::Categories;++i) tmp.chosen[i]=ui::sizes[i]-1;
    tmp.colors[2]=106; tmp.body=8; tmp.map[479]=8; tmp.fire=5;
    tmp.fxVol=0; tmp.musicVol=10; tmp.practiced[2]=100;
    assert(persist(tmp));
    tmp.best[0]=100; tmp.coins[0]=7; tmp.sequence=25;
    assert(persist(tmp));
    Profile loaded;
    assert(restore(loaded) && loaded.best[0]==100 && loaded.coins[0]==7);
    FILE* broken=fopen("SD/GDADV/SAVE1.BIN","wb");
    assert(broken);
    fputc(0,broken);
    fclose(broken);
    assert(restore(loaded) && loaded.best[0]==58 && loaded.coins[0]==0);
    for (int i=0;i<ui::Categories;++i) assert(loaded.chosen[i]==ui::sizes[i]-1);
    assert(loaded.colors[2]==106 && loaded.body==8 && loaded.map[479]==8 && loaded.fire==5);
    assert(!loaded.fxVol && loaded.musicVol==10 && loaded.practiced[2]==100);
    const size_t prefix=offsetof(Profile,orbs);
    auto* raw=reinterpret_cast<unsigned char*>(&tmp);
    tmp.version=0x47444132;
    tmp.orbs=0;
    for (size_t i=0;i<prefix;i++) tmp.orbs=tmp.orbs*31+raw[i];
    FILE* v2=fopen("SD/GDADV/SAVE1.BIN","wb");
    assert(v2 && fwrite(raw,1,prefix+4,v2)==prefix+4 && !fclose(v2));
    assert(restore(loaded) && loaded.sequence==25 && loaded.version==0x47444133);
    assert(!loaded.orbs && loaded.map[479]==8 && loaded.chosen[0]==485);
    loaded.online[2].id=128;loaded.online[2].normal=25;loaded.diamonds=42;loaded.path=4;
    ++loaded.sequence;
    assert(persist(loaded) && restore(tmp) && tmp.online[2].id==128 && tmp.online[2].normal==25);
    assert(tmp.diamonds==42 && tmp.path==4);
    puts("PASS v1/v2 profile migration, v3 progress, editor, recovery after partial write");
}

static void tap(Game& g,unsigned key) {
    g.advance(4,key);
    g.advance(4,0);
}
static void click(Game& g,int x,int y) { tap(g,g.point(x,y)); }

static void catalog() {
    Game g;
    static uint16_t surface[Width*Height+2];
    surface[0]=surface[Width*Height+1]=0x1234;
    tap(g,Style);
    assert(g.screen==Garage && g.group==0 && g.cursor==0);
    capture(g,"garage");
    int total=0;
    for (int k=0;k<ui::Categories;++k) {
        assert(g.group==k);
        for (int i=0;i<ui::sizes[k];++i) {
            assert(g.cursor==i);
            tap(g,Accept);
            const auto& pic=ui::pictures[ui::starts[k]+i];
            assert(pic.w && pic.h && pic.w<=24 && pic.h<=24);
            assert(g.profile.chosen[k]==i);
            bool visible=false;
            const auto* data=ui::readMask(pic);
            assert(data);
            for (int j=0;j<pic.w*pic.h;++j)
                visible|=(ui::masks[data[j]]&255)>128;
            assert(visible);
            g.draw(surface+1);
            if (i==105 && !k) capture(g,"cubes");
            if (i==63 && k==ui::ShipArt) capture(g,"ships");
            if (i==17 && k==ui::Explosion) capture(g,"effects");
            if (k<ui::Trail) ++total;
            tap(g,Right);
        }
        assert(g.cursor==0);
        if (k<ui::Trail) {
            tap(g,Left);
            tap(g,Demo);
            assert(g.screen==Playing && g.testing && g.player.mode==k);
            for (int i=0;i<300;++i) {
                g.advance(4,i%35<15 ? Jump:0);
                if (!(i%13)) g.draw(surface+1);
            }
            tap(g,Back);
            assert(!g.custom && g.screen==Garage && !g.profile.best[0]);
        }
        tap(g,Next);
    }
    assert(total==1207 && g.group==0);
    tap(g,Undo);
    assert(g.cursor==17);
    tap(g,Mark);
    assert(g.cursor==485);
    tap(g,Paint);
    assert(g.screen==Palette);
    capture(g,"colors");
    for (int c=0;c<3;++c) {
        for (int i=0;i<ui::Paints;++i) {
            int idx=g.tone;
            tap(g,Accept);
            assert(g.profile.colors[c]==idx);
            tap(g,Right);
        }
        tap(g,Next);
    }
    tap(g,Back);
    for (int i=1;i<=6;++i) { tap(g,Favorite); assert(g.profile.fire==i%6); }
    assert(surface[0]==0x1234 && surface[Width*Height+1]==0x1234);
    puts("PASS all 1207 icons, 9 test modes, 107 colors x 3 channels, 7 trails, 20 bursts, 6 flames");
}

static void looks() {
    Game g;
    tap(g,Style);
    constexpr int focus[]={231,79,86,147,65,41,38,26,5,1,14};
    constexpr int paints[][2]={{3,7},{11,9},{12,10},{1,3},{7,11},{4,3},{7,3},{9,11},{13,12},{3,11},{10,3}};
    const char* shots[]={"gcube","gship","gball","gufo","gwave","grobot","gspider","gswing",
                         "gjet","gtrail","gburst"};
    for (int i=0;i<ui::Categories;++i) {
        assert(g.group==i);
        g.profile.colors[0]=paints[i][0];
        g.profile.colors[1]=paints[i][1];
        g.profile.fire=3;
        g.cursor=focus[i];
        tap(g,Accept);
        capture(g,shots[i]);
        tap(g,Next);
    }
    tap(g,Paint);
    tap(g,Next);
    tap(g,Next);
    tap(g,Accept);
    capture(g,"glow");
    tap(g,Back);
    tap(g,Back);
    tap(g,Demo);
    g.advance(1100,0);
    assert(g.screen==Playing && g.player.mode==Cube);
    capture(g,"customcube");
    g.advance(6250,0);
    assert(g.screen==Playing && g.player.mode==Ship);
    capture(g,"customship");
}

static void navigationStress() {
    Game g;
    static uint16_t screen[Width*Height+2];
    screen[0]=screen[Width*Height+1]=0x1234;
    uint32_t seed=123456;
    auto next=[&]() { seed=1664525u*seed+1013904223u; return seed>>8; };
    for (int frame=0;frame<16000;++frame) {
        unsigned action=next()%6;
        if (action==0) {
            int x=next()%Width,y=next()%Height;
            click(g,x,y);
        } else if (action==1) tap(g,Back);
        else if (action==2) tap(g,Accept);
        else if (action==3) tap(g,1u<<(next()%22));
        else if (action==4) tap(g,1u<<(3+next()%4));
        else g.advance(23,0);
        if (g.quit) g.quit=false;
        assert(g.group>=0 && g.group<ui::Categories && g.cursor>=0 && g.cursor<ui::sizes[g.group]);
        assert(g.profile.selected<Count && g.tone>=0 && g.tone<ui::Paints && g.tile>=0 && g.tile<15);
        if (frame%3==0) g.draw(screen+1);
        assert(screen[0]==0x1234 && screen[Width*Height+1]==0x1234);
    }
    puts("PASS 16000 mixed navigation events");
}
static void buttons() {
    Game g;
    bool seen[MainCount]={};
    seen[1]=true;
    for (int pass=0;pass<MainCount;pass++)
        for (int i=0;i<MainCount;i++) if (seen[i]) for (auto k:{Left,Right,Up,Down}) {
            g.mainFocus=i;tap(g,k);
            assert(g.mainFocus>=0 && g.mainFocus<MainCount);
            seen[g.mainFocus]=true;
        }
    for (int i=0;i<MainCount;i++) {
        assert(seen[i]);
        click(g,mainX[i],mainY[i]);
        assert(g.screen!=Main && g.mainFocus==i);
        if (i==8) {assert(g.page==News);tap(g,Guide);}
        if (i>=11 || i==7 || i==8) {
            assert(g.page==Website && g.link==(i>=11?i-11:i-1));
            char file[24];snprintf(file,sizeof file,"qr%d",g.link);capture(g,file);
        }
        if (i==3) {
            tap(g,Accept);unsigned claimed=g.profile.orbs;assert(claimed && g.profile.cooldown(0));
            tap(g,Accept);assert(g.profile.orbs==claimed);tap(g,Right);tap(g,Accept);
            assert(g.profile.orbs>claimed);capture(g,"rewards");
        }
        tap(g,Back);assert(g.screen==Main);
    }
    click(g,171,63);tap(g,Next);tap(g,Accept);assert(g.page==Vault);
    for (char ch:"OCTOCUBEX") if(ch)tap(g,Typed|(unsigned(ch)<<24));
    tap(g,Undo);assert(!strcmp(g.code,"OCTOCUBE"));
    tap(g,Accept);assert(g.prize==5);tap(g,Accept);assert(g.prize==-2);
    tap(g,Back);click(g,158,29);assert(g.page==Quests);
    tap(g,Up);tap(g,Accept);assert(g.prize==15);capture(g,"quests");tap(g,Back);
    click(g,120,103);assert(g.page==Paths);
    tap(g,Right);tap(g,Accept);assert(g.profile.path==1);capture(g,"paths");tap(g,Back);
    tap(g,Back);tap(g,Style);tap(g,Train);assert(g.page==Shop);tap(g,Right);tap(g,Accept);
    assert(g.screen==Garage && g.profile.chosen[0]==1);
    tap(g,Back);
    bool seenForms[9]={};int first[9],varied=0;
    for(int& v:first)v=-1;
    const Profile saved=g.profile;
    static uint16_t screen[Width*Height];
    for(int t=0;t<27000;t+=31){
        for(int lane=0;lane<2;lane++){
            MenuActor a=actor(t,lane);
            assert(a.form>=0&&a.form<9&&a.skin>=0&&a.skin<ui::sizes[a.form]);
            assert(a.y>0&&a.y<=96&&a.x>=-26&&a.x<274);
            if(!seenForms[a.form])first[a.form]=a.skin;
            if(first[a.form]!=a.skin)varied|=1<<a.form;
            seenForms[a.form]=true;
        }
        g.clock=t;g.draw(screen);
    }
    assert(varied==511 && !memcmp(&saved,&g.profile,sizeof saved));
    puts("PASS 17 reachable main buttons, rewards, vault, quests, paths, shop and all 9 animated forms");
}

static void menus() {
    Game g;
    static uint16_t pixels[Width*Height];
    tap(g,Config);
    assert(g.screen==Settings);
    capture(g,"settings");
    for (int i=0;i<7;++i) {
        click(g,optX[i],optY[i]);
        assert(g.screen==Panel && g.page==i);
        g.draw(pixels);
        if (i==Options) {
            tap(g,Accept);
            assert(!(g.profile.settings&Bar));
            capture(g,"options");
        }
        if (i==Songs) { tap(g,Accept); assert(g.audio().track==1); }
        tap(g,Back);
    }
    click(g,optX[7]-30,optY[7]); assert(g.profile.musicVol==0);
    tap(g,Right); assert(g.audio().musicVol==1);
    click(g,optX[8]+30,optY[8]); assert(g.audio().fxVol==10);
    click(g,optX[9],optY[9]); assert(g.audio().track==-1);
    tap(g,Back);
    click(g,171,63);
    assert(g.screen==Hub);
    capture(g,"hub");
    for (int i=0;i<15;++i) {
        click(g,44+i%5*38,29+i/5*37);
        assert(g.tile==i && (g.screen==Panel || g.screen==Editor));
        g.draw(pixels);
        if (i==0) {
            tap(g,Jump); tap(g,Right); tap(g,Next); tap(g,Jump);
            assert(g.profile.map[0]==1 && g.profile.map[6]==2);
            capture(g,"editor");
            tap(g,Accept);
            assert(g.custom && g.built.size==2 && g.level().objects[1].id==8);
            g.advance(240,0);
            assert(!g.profile.best[0] && g.screen==Broken);
            tap(g,Back);
            assert(g.screen==Editor && !g.custom);
        }
        if (i==4) {
            for (int p=1;p<=2;++p) {
                tap(g,Accept);
                assert(g.screen==Playing && g.versus==p);
                g.advance(540,0);
                assert(g.page==DuelScore && g.screen==Panel && !g.profile.best[0]);
            }
        }
        tap(g,Back);
        assert(g.screen==Hub && !g.versus);
    }
    tap(g,Back);
    click(g,69,63); click(g,48,65); assert(g.profile.chosen[0]==1);
    click(g,227,43); click(g,57,32); assert(g.profile.colors[0]==1);
    tap(g,Back); tap(g,Back);
    click(g,120,63); tap(g,Favorite); assert(g.profile.favorites==1);
    tap(g,Back); click(g,171,63); click(g,82,29);
#ifdef GD_DECK
    assert(g.page==Community);
    tap(g,Favorite);
#endif
    assert(g.page==Browser && g.listCount()==1 && g.listLevel(0)==0);
    puts("PASS mouse, main, settings, sound controls, 15 tiles, favorites, level editor, versus");
}

int main(int argc,char** argv) {
    if (argc==2 && !strcmp(argv[1],"--test-save-in-sandbox")) {
        saves();
        return 0;
    }
#ifdef GD_SD_GARAGE
    if (argc==2 && !strcmp(argv[1],"--test-missing-catalog")) {
        assert(!ui::loadGallery());
        Game empty;
        empty.missingCatalog=true;
        tap(empty,Accept); assert(empty.screen==Main && !empty.quit);
        tap(empty,Back); assert(empty.quit);
        return 0;
    }
    assert(ui::loadGallery());
#endif
    Game g;
    g.advance(75,0);
    capture(g,"menu");
    catalog();
    looks();
    buttons();
    navigationStress();
    menus();
    tap(g,Accept);
    assert(g.screen==Select);
    capture(g,"select");
    g.advance(4,Right);
    g.advance(4,0);
    assert(g.profile.selected==1);
    g.advance(4,Left);
    assert(g.profile.selected==0);
    g.advance(4,0);
    g.advance(4,Accept);
    g.advance(120,0);
    capture(g,"start");
    g.advance(4,Accept);
    assert(g.screen==Pause);
    capture(g,"pause");
    g.advance(300,0);
    assert(g.player.tick==120);
    g.advance(4,Accept);
    g.advance(340,0);
    assert(g.screen==Broken && g.player.x>505 && g.player.x<527);
    int record=g.profile.best[0];
    assert(record>=1);
    g.advance(155,0);
    assert(g.tries==2 && g.player.tick==0);
    g.advance(4,Train);
    g.advance(128,0);
    g.advance(4,Mark);
    assert(g.training && g.markCount==1);
    g.advance(410,0);
    assert(g.screen==Broken);
    g.advance(160,0);
    assert(g.player.tick==128);
    g.advance(4,Undo);
    assert(g.player.tick==0 && !g.markCount && g.profile.best[0]==record);
    g.advance(4,Back);
    assert(g.screen==Select);
    puts("PASS controls, collision, restart, pause, practice save/restore");
    Mixer mixer;
    static int16_t pcm[Mixer::Block*2];
    int played=0;
    for (int i=0;i<=Count;++i) {
        AudioState a;
        a.track=i; a.volume=3;
        bool nonzero=false;
        for (int k=0;k<110;++k) {
            a.tick=k*4;
            mixer.render(a,pcm,true);
            for (auto v:pcm) if (v!=0) nonzero=true;
        }
        if (nonzero) ++played;
    }
    printf("Audio: %d PCM streams decoded (including menu)\n",played);
    if (hasMusic(0)) assert(played==Count+1);
    for (int i=0;i<Count;++i) {
        Game test;
        test.profile.selected=i;
        test.advance(4,Demo);
        bool ship=false, ballSeen=false, mirrored=false;
        uint16_t screen[Width*Height];
        for (int f=0;f<5000 && test.screen==Playing;++f) {
            test.advance(3+f%11,0);
            if (f%17==0) test.draw(screen);
            const auto& p=test.player;
            if (i==0 && p.tick>=1100 && p.tick<1110) capture(test,"cube");
            if (i==0 && p.tick>=6200 && p.tick<6212) capture(test,"portal");
            if (i==0 && p.tick>=7350 && p.tick<7360) capture(test,"ship");
            if (i==1 && p.tick>=1830 && p.tick<1844) capture(test,"pink");
            if (i==2 && p.tick>=976 && p.tick<990) capture(test,"green");
            if (i==0 && p.tick>=19620 && p.tick<19634) capture(test,"secret");
            if (i==5 && p.tick>=15000 && p.tick<15014) capture(test,"upside");
            if (i==8 && p.tick>=7700 && p.tick<7714) capture(test,"ball");
            if (i==9 && p.tick>=10100 && p.tick<10114) capture(test,"xstep");
            ship|=p.mode==Ship;
            ballSeen|=p.mode==Ball;
            mirrored|=p.mirrored;
        }
        printf("%2d %-16s %d%%  ship:%d ball:%d mirror:%d  coins mask:%d\n",
               i+1,test.level().name,test.player.percent(test.level()),ship,ballSeen,mirrored,test.player.coins);
        assert(test.screen==Victory && test.demo && test.profile.best[i]==0 && ship);
        assert(test.profile.pathStars[0]==0 && test.profile.diamonds==0);
        if (i==7) assert(mirrored);
        if (i>=8) assert(ballSeen);
        if (i==0) capture(test,"end");
        Game manual;
        manual.profile.selected=i;
        tap(manual,Accept);
        manual.advance(4,Accept);
        unsigned toggle=0, keys=0;
        for (int f=0;f<6000 && manual.screen==Playing;++f) {
            if (f==replay::demos[i][toggle]) { ++toggle; keys^=Jump; }
            manual.advance(4,keys);
        }
        assert(manual.screen==Victory && manual.profile.best[i]==100);
        assert(manual.profile.coins[i]==7 && test.player.coins==7 && manual.profile.sequence!=0);
        assert(manual.profile.pathStars[0]==levels[i].stars);
        if (i==Count-1) {
            auto& profile=manual.profile;
            profile.path=5;
            profile.pathStars[5]=90;
            unsigned gems=profile.diamonds,orbs=profile.orbs;
            for(int run=0;run<3;++run) {
                manual.start(run==0);
                toggle=keys=0;
                for(int f=0;f<6000 && manual.screen==Playing;++f) {
                    if (f==replay::demos[i][toggle]) { ++toggle; keys^=Jump; }
                    manual.advance(4,keys);
                }
                assert(manual.screen==Victory && profile.stars()==levels[i].stars);
                assert(profile.pathStars[0]==levels[i].stars && profile.orbs==orbs);
                assert(profile.pathStars[5]==(run?100:90) && profile.diamonds==gems+(run?5:0));
            }
            puts("PASS active path, repeat clear, capped rank rewards, practice excluded");
        }
    }
    puts("PASS 10 demos with variable render intervals + 10 normal runs with button input");
    return 0;
}
