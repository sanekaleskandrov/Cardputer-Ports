constexpr int goods[]={Torches,Ropes,Heal,Ammo,Bomb,Recall,Forge,GrassSeed};
constexpr int costs[]={50,20,300,7,300,400,5000,10};
constexpr u16 supplies[][8]={
    {97,95,98,324,278,1432,1179,771},{166,168,167,580,1347},{62,27,63,66,67,1828},
    {509,510,530,538,539,583,513,529},{398,128,161,407,486},{487,500,496,507,508,531},
    {748,1263,1344,2203},{928,929,3828,3816},{986,1430,1158,1159,1160,1161,1162},{194,756,787,1551}
};
int shopCount(){
    if(npc==1)return 8;
    if(npc<4)return 1;
    int n=0;while(n<8&&supplies[npc-4][n])n++;
    return n;
}
int shopKey(int n){return npc==1?sourceID(goods[n]):supplies[npc-4][n];}
int shopCost(int n){
    if(npc==1)return costs[n];
    int price=definition(shopKey(n)).price;return price?price:10000;
}
void leaveWorld(){
    if(!saveGame())return;
    inWorld=false;scanSaves();enter(Title);backgroundAudio(s6);
}
void chooseWorld(){
    slot=menu;worldSeed=0;buildStyle=0;enter(Create);
}
void grid(unsigned tap,int columns,int count){
    if(!count){menu=0;return;}
    int step=!!(tap&Right)-!!(tap&Left)+columns*(!!(tap&Brake)-!!(tap&Gas));
    if(step){menu=wrap(menu+step,count);play(sMenu_Tick);}
}
void handle(unsigned tap,unsigned keys,float dt){
    bool esc=tap&Pause,yes=ok(tap);
    if(yes)play(sMenu_Open);if(esc)play(sMenu_Close);
    int d=!!(tap&Right)-!!(tap&Left);
    switch(page){
    case Book:case Workshop:case Details:case Bestiary:browseItems(tap,dt);break;
    case Title:
        nav(tap,4);
        if(yes){
            back=Title;
            if(!menu)enter(Slots);
            else if(menu==1)enter(Options);
            else if(menu==2)enter(Help);
            else enter(Quit);
        }
        break;
    case Slots:
        nav(tap,3);
        if(esc)enter(Title);
        else if(yes||tap&Reload){
            if(saves[menu].seq){
                if(tap&Reload)enter(Confirm,menu);
                else beginWorld(menu,false);
            }else chooseWorld();
        }
        break;
    case Confirm:
        if(esc)enter(Slots,menu);
        else if(tap&Start)chooseWorld();
        break;
    case Create:
        if(esc){enter(Slots,slot);break;}
        if(tap&(Gas|Brake))menu=1-menu;
        if(!menu){
            if(d)worldSeed=worldSeed?0:1+roll(999999);
            if(number>=0)worldSeed=(worldSeed*10+number)%1000000;
            if(tap&Reload)worldSeed=0;
        }else buildStyle=wrap(buildStyle+d,3);
        if(yes)beginWorld(slot,true);
        break;
    case Paused:
        nav(tap,6);
        if(esc){enter(Play);break;}
        if(yes){
            back=Paused;
            if(menu==5)leaveWorld();
            else if(menu==4){if(saveGame())say(tr("Сохранено","SAVED"));}
            else enter(menu==0?Play:menu==1?Journal:menu==2?Options:Help);
        }
        break;
    case Pack:
        grid(tap,10,countItems);
        if(esc||tap&Map){enter(Play);break;}
        if(tap&Collect){enter(Craft);listRecipes();break;}
        if(!countItems)break;
        chosen=inventory[menu];
        if(tap&LibraryKey){catalogue(sourceID(chosen));break;}
        if(tap&Reload&&chosen>=ItemCount&&!equipped(chosen)){consume(chosen);listItems();break;}
        if(number>=0){bind(chosen,wrap(number-1,10));say(label(chosen));}
        if(yes||tap&Use){
            if(gearSlot(chosen)>=0)equip(chosen);
            else if(useItem(chosen)){listItems();enter(Play);}
            else if(!(tap&Use)){bind(chosen,s.slot);enter(Play);}
        }
        break;
    case Craft:
        if(tap&Use){workshop(0);break;}
        if(tap&LibraryKey){catalogue(recipes[order[menu]].result.id);break;}
        if(esc||tap&Collect){enter(Play);break;}
        if(tap&Map){enter(Pack);listItems();break;}
        grid(tap,6,recipeTotal);
        if(tap&(NextWeapon|PrevWeapon))menu=wrap(menu+(tap&NextWeapon?18:-18),recipeTotal);
        if(yes)make();
        break;
    case Stash:
        if(esc||tap&Use){enter(Play);break;}
        if(tap&Map){phase^=1;menu=0;listItems();}
        grid(tap,phase?6:10,phase?12:countItems);
        if(yes){transfer(phase||!countItems?0:inventory[menu]);if(phase)listItems();}
        break;
    case Shop:{
        if(esc||tap&Use){enter(Play);break;}
        nav(tap,shopCount());
        int cost=npc!=2?shopCost(menu):max(1,(s.maxhp-s.hp)*10);
        if(yes){
            if(s.coins<u32(cost)){say(tr("Мало монет","NOT ENOUGH COINS"));break;}
            if(npc!=2){if(!give(shopKey(menu)))break;}
            else{s.hp=s.maxhp;s.potion=0;}
            s.coins-=cost;play(sCoins);
        }
        break;
    }
    case Atlas:
        if(esc||tap&Duck)enter(Play);
        else if(yes)menu^=1;
        if(menu){
            mapX=clamp(mapX+14*d,0,MW-1);
            mapY=clamp(mapY+8*(!!(tap&Brake)-!!(tap&Gas)),0,MH-1);
            if(tap&Reload){mapX=tx();mapY=ty();}
        }
        break;
    case Journal:
        nav(tap,BossCount-1);
        if(yes||esc||tap&CameraKey)enter(Play);
        break;
    case Dead:
        deathTime-=dt;
        if(deathTime<=0){clearFight();respawn(true);enter(Play);saveGame();}
        break;
    case Ending:case Victory:if(yes||esc)enter(Play);break;
    case Help:nav(tap,3);if(yes||esc)enter(back);break;
    case Options:
        if(tap&(Gas|Brake))nav(tap,4);
        if(d||yes){
            if(menu==0)s.en^=1;
            if(menu==1)s.music=wrap(s.music+(yes?1:d),6);
            if(menu==2)s.volume=wrap(s.volume+(yes?1:d),6);
            if(menu==3)s.hints^=1;
            volume();play(sMenu_Tick);
        }
        if(esc)enter(back);
        break;
    case Quit:
        if(esc)enter(Title);
        if(yes){
#ifdef __XTENSA__
            software_reset();
#endif
        }
        break;
    case Failure:
        if(esc){fault=inWorld=false;resetCache();scanSaves();enter(Title);backgroundAudio(s6);}
        break;
    default:break;
    }
}
