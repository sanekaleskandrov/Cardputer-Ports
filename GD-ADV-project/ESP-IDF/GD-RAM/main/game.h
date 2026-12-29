#pragma once
#include "physics.h"
#include "gallery.h"

namespace gd {
enum Buttons : unsigned {
    Jump=1, Accept=2, Back=4, Left=8, Right=16, Up=32, Down=64, Retry=128,
    Train=256, Mark=512, Undo=1024, Mute=2048, Demo=4096, Quieter=8192, Louder=16384,
    Prev=32768, Next=65536, Paint=1<<17, Style=1<<18, Config=1<<19, Favorite=1<<20, Guide=1<<21, Internet=1<<22, Digit=1<<23,
    Typed=1u<<31
};
enum Screen { Main, Garage, Palette, Settings, Hub, Panel, Editor, Select, Playing, Pause, Broken, Victory };
enum Page { Account, HowTo, Options, Graphics, RateGame, Songs, Help, Trophy, Stats, News, Chest,
            ExitGame, Scores, Quests, Duel, DuelScore, Paths, GarageHelp, Browser,
            Website, WorldMap, Vault, Shop, Community, Search, Catalog };
enum Flags { Bar=1, Percent=2, Attempts=4, AutoRetry=8, AutoMark=16, Particles=32, Background=64,
             PortalFlash=128, Trace=256, Glow=512, MenuSong=1024 };
constexpr int GridW=80,GridH=6,Brushes=10;
extern const uint8_t brushes[Brushes];
extern const char* const hubNames[15];
extern const char* const toggleNames[10];
constexpr int MainCount=17;
extern const int mainX[MainCount],mainY[MainCount];
extern const char* const pathNames[10];
struct MenuActor {
    int form,skin,x,y,size,angle,paint,accent,phase;
};
MenuActor actor(int clock,int lane);
extern const int optX[10],optY[10];

struct Profile {
    uint32_t version=0x47444133, sequence=0;
    uint8_t best[Count]={}, coins[Count]={};
    uint8_t selected=0, volume=2, enabled=1, body=0;
    uint16_t chosen[ui::Categories]={};
    uint8_t colors[3]={0,3,12}, fire=0, musicVol=9, fxVol=8;
    uint16_t settings=Bar|Percent|Attempts|AutoRetry|Particles|Background|PortalFlash|Trace|MenuSong;
    uint8_t practiced[Count]={};
    uint16_t favorites=0;
    char name[11]="PLAYER";
    uint8_t rating=0;
    uint32_t visits=0, deaths=0, jumps=0, clears=0;
    uint8_t map[GridW*GridH]={};
    // Keep the entire V2 prefix intact. The old checksum occupied the first
    // word here, and is verified before migration.
    uint32_t orbs=0,diamonds=0,elapsed=0,chestAt[2]={},claimed[3]={};
    uint8_t path=0,pathStars[10]={},vaultCodes=0;
    struct OnlineBest { uint32_t id=0;uint8_t normal=0,practice=0,coins=0,reserved=0; };
    OnlineBest online[32]={};
    uint32_t check=0;
    int stars() const;
    int coinsFound() const;
    int beaten() const;
    unsigned quest(int i) const;
    unsigned needed(int i) const;
    unsigned cooldown(int i) const { return chestAt[i]>elapsed?chestAt[i]-elapsed:0; }
};
struct AudioState {
    int track=-1, tick=0, volume=0, effectNo=0, musicVol=10, fxVol=10;
    Effect effect=Silent;
};
struct WebView {
    const char *name,*idField,*error;
    unsigned id,count,skipped;
    int index,total,slot;
    bool confirm,erase;
};
WebView communityView();
struct Game {
    bool onlineMap=false;
    int webTrack=0;
    void showSearch();
    void onlineResult(bool won);
    void showCommunity(Screen origin);
    void resumeDownload();
    void communityKeys(unsigned keys);
    Profile profile;
    Screen screen=Main, parent=Main;
    Page page=News;
    int mainFocus=1, settingFocus=0, tile=0, row=0, group=0, cursor=0, channel=0, tone=0;
    int hint=0, repeat=0, jukebox=-1, songTick=0, list=0, versus=0, first=0, second=0;
    int editX=0, editY=0, brush=1, trailCount=0, trailIndex=0;
    int link=0,hubButton=0,subsecond=0,prize=0;
    char code[20]={};
    float trailY[25]={};
    bool custom=false, testing=false, quit=false, missingCatalog=false;
    Screen garageOrigin=Main, settingsOrigin=Main;
    Level built{};
    Object blocks[GridW*GridH];
    Player player;
    Player marks[12];
    bool training=false, demo=false, sd=false, music=false, saveOK=true;
    int markCount=0, tries=0, clock=0, age=0, menuTick=0, flash=0, fade=0;
    int effectNo=0, demoPos=0, volumeHint=0, markerHint=0;
    float camera=-78;
    Effect effect=Silent;
    unsigned last=0;
    const Level& level() const { return custom ? built:levels[profile.selected]; }
    int listLevel(int idx) const;
    int listCount() const;
    int dailyPick(int i) const;
    bool front() const { return screen<=Select; }
    void start(bool practiceMode=false, bool autoPlay=false);
    void reset(bool fromMark);
    void advance(int ticks, unsigned input);
    AudioState audio() const;
    void draw(uint16_t* output) const;
    unsigned point(int x,int y);
private:
    void navigate(unsigned press);
    void open(Page which, Screen origin);
    void website(int index, Screen origin);
    void launchTile();
    void equip();
    void shuffle();
    void playMap(bool preview=false);
    void addMark();
    void collision(Result r);
    void sound(Effect fx) { effect=fx; ++effectNo; }
    void setScreen(Screen s) { screen=s; age=0; }
    void select();
    void follow();
};
}
