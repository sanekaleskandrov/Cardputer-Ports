// Menu-only sprites occupy the depth buffer between visits to the world.
bool loadMenu(){
    if(menuLoaded)return true;
    auto f=fopen(DATA "ART.BIN","rb");
    if(f){
        menuLoaded=!fseek(f,artSize,SEEK_SET) && fread(&scratch.menu,1,menuSize,f)==menuSize;
        fclose(f);
    }
    if(!menuLoaded)error="ART.BIN";
    return menuLoaded;
}
int glyph(char c){
    if(c==' ')return 4;
    int bits=0;for(auto b:art.font[int(c)])bits|=b;
    int w=1;while(bits){w++;bits>>=1;}return w;
}
int width(const char* s){int w=0;while(*s)w+=glyph(*s++);return w-1;}
void text(int x,int y,const char* s,u16 color=white,bool shadow=true){
    if(shadow)text(x+1,y+1,s,blend(0,color,7),false);
    for(;*s;s++){
        auto font=art.font[int(*s)];
        for(int j=0;j<8;j++)for(int i=0;i<8;i++)if(font[j]&(1<<i))dot(x+i,y+j,color);
        x+=glyph(*s);
    }
}
void middle(int x,int y,const char* s,u16 c=white){text(x-width(s)/2,y,s,c);}
void center(int y,const char* s,u16 color=white){middle(120,y,s,color);}
const char* number(unsigned n){
    static char buf[12];char* b=buf+11;*b=0;
    do{*--b='0'+n%10;n/=10;}while(n);return b;
}
void image(int x,int y,const u8* b,int w,int h,int opacity=32){
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int k=*b++;if(!k||unsigned(x+i)>=W||unsigned(y+j)>=H)continue;
        auto& dst=screen[y+j][x+i];
        u16 c=art.palette[k];dst=lcd(opacity==32?c:blend(lcd(dst),c,opacity));
    }
}
void item(int x,int y,int id,bool count=true){
    if(!id)return;
    image(x,y,art.icons[id],16,16);
    if(!p.creative && count && p.items[id])text(x,y-1,number(p.items[id]));
    if(!p.creative && count && id>=WoodPick && id<=GemAxe && p.wear[id-WoodPick]){
        constexpr int lives[]={60,132,251,1562};
        int v=13-13*p.wear[id-WoodPick]/lives[(id-WoodPick)%4];
        rect(x+1,y+14,14,2,black);rect(x+1,y+14,v,1,v>4?green:red);
    }
}
void tint(int x,int y,int w,int h,u16 c,int alpha){
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)
        screen[j][i]=lcd(blend(lcd(screen[j][i]),c,alpha));
}
void background(){
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto b=art.dirt[((y>>1)&15)*16+((x>>1)&15)];
        screen[y][x]=lcd(blend(0x0801,art.palette[b],8));
    }
}
constexpr u16 clay=0x9c50,rim=0xc5d5,shade=0x31a7,ink=0x2104;
void frameBox(int x,int y,int w,int h,u16 color,bool down=false){
    rect(x,y,w,h,down?shade:rim);rect(x+1,y+1,w-1,h-1,down?rim:shade);
    rect(x+1,y+1,w-2,h-2,color);
}
void button(int x,int y,int w,int h,const char* label,bool active){
    auto tile=art.button[active];
    for(int j=0;j<h;j++){
        int v=j==h-1?12:j*12/(h-1);
        for(int i=0;i<w;i++){
            int u=i<2?i:i>=w-2?33-w+i:16;
            dot(x+i,y+j,art.palette[tile[v*33+u]]);
        }
    }
    middle(x+w/2,y+(h-8)/2+(active?1:0),label,active?gold:white);
}
void bar(const char* title,const char* left,const char* right,bool l=false,bool r=false){
    button(0,0,60,19,left,l);frameBox(60,0,120,19,0x52ab,true);
    center(6,title);button(180,0,60,19,right,r);
}
void titleScreen(){
    auto& ui=scratch.menu;
    image(71,3,ui.logo,98,25);center(29,"v0.3.0 alpha",0xce59);
    for(int i=0;i<3;i++){
        int x=17+i*74;
        image(x,47,ui.tile[i],56,56);
        if(focus==i-1)tint(x+2,49,52,52,white,3);
    }
    int x=W-width("Mojang AB")-10;
    text(x+8,126,"Mojang AB");
    const u8 copy[]={62,65,93,69,93,65,62};
    for(int i=0;i<7;i++)for(int j=0;j<7;j++)if(copy[j]&(1<<i))dot(x+i,126+j,white);
}
void hud(){
    if(hurtTime>.34f)for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        if(min(y,H-y)+min(x,W-x)<48)screen[y][x]=lcd(blend(lcd(screen[y][x]),0xe800,10));
    for(int i=-4;i<=4;i++){screen[67][120+i]^=65535;if(i)screen[67+i][120]^=65535;}
    image(227,1,art.pause,12,12,24);
    if(!p.creative){
        for(int i=0;i<10;i++){
            int y=104+((p.hp<=4 && (i+int(clockTime*6))%3==0)?1:0);
            image(30+8*i,y,art.empty,9,9);
            if(p.hp>i*2)image(30+8*i,y,p.hp==i*2+1?art.half:art.heart,9,9);
        }
        if(under)for(int i=0;i<airTime;i++)image(130+i*8,104,art.bubble,9,9);
    }
    for(int i=0;i<9;i++){
        int x=30+i*20;
        image(x,114,art.slot,20,20);
        item(x+2,116,p.belt[i]);
    }
    image(28+p.selected*20,112,art.outline,24,24);
    if(fuse>0)center(10,"TNT!",red);
    if(showStats){
        rect(1,1,88,32,black);text(4,4,number(fps));text(24,4,"FPS",green);
        text(4,14,"Chunk");text(38,14,number(int(p.x)/16));text(58,14,number(int(p.z)/16));
        text(4,24,"Edits");text(38,24,number(p.edits));text(60,24,"/4096");
    }
}
void controls(){
    center(6,"Controls",white);
    const char* left[]={"W A S D","I J K L","Space / X","F / G","R","E / C","1-9  Q Tab","Z / H","P"};
    const char* right[]={"Move","Look around","Jump / sneak","Mine or hit / place","Use block or light TNT","Inventory / crafting","Select slot","Flight / show stats","Pause / back"};
    for(int i=0;i<9;i++){text(18,21+i*11,left[i],0xc65f);text(92,21+i*11,right[i]);}
    center(123,"Enter to go back",grey);
}
void gridMenu(){
    auto& ui=scratch.menu;
    frameBox(0,0,240,18,0x83b0);
    button(0,0,46,18,"Craft",focus<0);
    center(5,"Select blocks");image(225,1,ui.close,14,14);
    frameBox(0,18,240,95,clay);frameBox(5,22,230,87,0x2946,true);
    int first=max(0,focus/7-2)*7;
    for(int i=0;i<21;i++){
        int x=15+(i%7)*30,y=23+(i/7)*28;
        bool active=first+i==focus;
        frameBox(x,y,30,28,active?0x948f:0x528a,true);
        if(active){
            rect(x,y,30,1,white);rect(x,y+27,30,1,white);
            rect(x,y,1,28,white);rect(x+29,y,1,28,white);
        }
        if(first+i<inventoryCount)item(x+7,y+6,inventory[first+i]);
    }
    for(int i=0;i<6;i++)tint(6,23+i,228,1,0,17-3*i);
}
int category(int i){
    int b=recipes[i].result;
    if(b>=WoodPick && b<=GemAxe)return 1;
    if(b==Iron || b==Steak || b==Coal)return 2;
    if(b==Torch || b==Glass || b==DarkBrick || b==GemBlock || b==IronBlock)return 3;
    return 0;
}
const char* description(int b){
    if(b>=WoodPick && b<=GemPick)return "Used to mine stone and ores.";
    if(b>=WoodAxe && b<=GemAxe)return "Cuts wood and planks faster.";
    if(b>=WoodSword && b<=GemSword)return "Deals more damage to mobs.";
    switch(b){
    case Bench:return "Allows you to craft more items and tools.";
    case Furnace:return "Smelts ore and cooks food.";
    case Plank:return "Used to build and craft wooden items.";
    case Stick:return "Used for tools, weapons and torches.";
    case Torch:return "Lights up dark places.";
    case Steak:return "Restores health when eaten.";
    case Iron:return "Used to make stronger tools.";
    case Coal:return "Fuel for the furnace.";
    case Glass:return "A clear block for windows.";
    default:return "A solid block for building.";
    }
}
void wrap(int x,int y,const char* s,int limit){
    while(*s && y<=125){
        char line[24]={};int w=0,i=0,space=-1;
        while(s[i] && i<23 && w+glyph(s[i])<=limit){
            if(s[i]==' ')space=i;
            w+=glyph(s[i++]);
        }
        if(s[i] && s[i]!=' ' && space>0)i=space;
        if(!i)break;
        memcpy(line,s,i);text(x,y,line);s+=i;if(*s==' ')s++;y+=9;
    }
}
void recipeMenu(){
    auto& ui=scratch.menu;int tab=category(focus);
    frameBox(0,0,W,H,clay);image(225,1,ui.close,14,14);
    for(int i=0;i<4;i++){
        frameBox(4,4+i*32,32,31,i==tab?0x736d:clay,i==tab);
        image(8,7+i*32,ui.tabs[i],24,24);
    }
    frameBox(38,4,127,127,0xa4d2,true);
    int ids[recipeCount],n=0,cursor=0;
    for(int i=0;i<recipeCount;i++)if(category(i)==tab){
        if(i==focus)cursor=n;ids[n++]=i;
    }
    int first=clamp(cursor-3,0,max(0,n-7));
    for(int j=0;j<7 && j+first<n;j++){
        int y=5+18*j,i=ids[j+first];auto r=recipes[i];
        bool can=station(r)&&enough(r);
        frameBox(39,y,125,18,i==focus?0x736d:0xad13,i==focus);
        auto name=i==25?"Birch Planks":i==26?"Spruce Planks":names[r.result];
        text(42,y+5,name,i==focus?white:can?ink:0x6b0c,false);
        item(146,y+1,r.result,false);
        if(!can)tint(146,y+1,16,16,clay,12);
        text(135,y+6,number(r.count),white);
    }
    auto r=recipes[focus];
    frameBox(168,16,67,37,clay);
    auto ingredient=[&](int cx,int b,int count){
        item(cx-8,20,b,false);
        auto c=have(b,count)?white:0x62ab;
        if(p.creative)middle(cx,40,number(count),c);
        else{
            auto n=number(p.items[b]);text(cx-2-width(n),40,n,c);
            text(cx-1,40,"/",c);text(cx+5,40,number(count),c);
        }
    };
    ingredient(r.b?185:201,r.a,r.na);
    if(r.b)ingredient(218,r.b,r.nb);
    if(!station(r))wrap(169,58,r.station==Bench?"Place a crafting table nearby.":"Place a furnace nearby.",67);
    else wrap(169,58,description(r.result),67);
}
bool typing,seedEdited;
char originalText[25];
void inputBox(int y,const char* s,bool selected){
    frameBox(34,y,172,17,black,!selected);
    center(y+5,s,selected?gold:white);
    if(selected && typing)rect(121+width(s)/2,y+4,1,9,white);
}
void draw(){
    static State last=Title;
    if(state==Playing||state==Paused||state==Dead){
        render();hud();if(state!=Playing)tint(0,0,W,H,state==Dead?0x6000:0,state==Dead?17:21);
    }else{
        if(state==Inventory){
            if(last!=Inventory){render();hud();}
        }else background();
        if(!loadMenu()){bootError(error);return;}
    }
    last=state;
    switch(state){
    case Title:titleScreen();break;
    case Join:
        bar("Join Game","Back","",true);
        center(60,"Multiplayer unavailable");center(76,"on Cardputer ADV",grey);break;
    case ExitGame:
        center(32,"Quit to BinDeck?");
        button(36,67,80,22,"Cancel",!focus);button(124,67,80,22,"Quit",focus);break;
    case Worlds:
        bar("Select world","Back","Create new",focus==-1,focus==3);
        for(int i=0;i<3;i++){
            int y=23+36*i;const auto& saved=slots[i];
            if(i==focus)rect(5,y,230,32,0xc638);
            rect(6,y+1,228,30,i==focus?0x2945:0x1082);
            image(11,y+5,scratch.menu.world,28,21);
            if(saved.serial){
                text(45,y+6,saved.name[0]?saved.name:"My World");
                text(45,y+18,saved.creative?"Creative":"Survival",grey);
                auto label=saved.seedText[0]?saved.seedText:number(saved.seed);
                if(width(label)>91)label=number(saved.seed);
                text(120,y+18,label,grey);
            }else text(45,y+11,"Create new",i==focus?white:grey);
            text(217,y+11,number(i+1));
        }
        break;
    case Confirm:
        center(24,"Replace saved world?",red);center(41,"Its progress will be lost.");
        button(36,67,80,22,"Cancel",!focus);button(124,67,80,22,"Replace",focus);break;
    case Create:
        bar("World name","Back","Start",focus==4,focus==2);
        inputBox(23,newName,focus==3);
        button(72,46,96,19,creative?"Creative":"Survival",focus==0);
        center(69,creative?"Unlimited resources and flying":"Mobs, health and gather resources",grey);
        center(85,"Seed for the World Generator",white);
        inputBox(97,seedInput,focus==1);
        center(120,typing?"Enter to finish":focus==1?"Enter to edit seed":"Leave blank for a random seed",grey);break;
    case Options:{
        bar("Options","Back","Done",false,focus==6);
        const char* mode[]={"Fast","Normal","Fine"};
        const char* label[]={"Graphics","View distance","Sensitivity","Sound","Show stats","Controls"};
        for(int i=0;i<6;i++){
            int y=22+i*18;
            button(24,y,192,17,"",focus==i);
            text(33,y+5,label[i],focus==i?gold:white);
            text(156,y+5,i==0?mode[quality]:i==1?number(distance):i==2?number(lookRate):
                i==3?muted?"Off":"On":i==4?showStats?"On":"Off":"...",white);
        }
        break;
    }
    case Help:controls();break;
    case Paused:
        image(2,2,art.sound[!muted],18,14);center(18,"Game menu");
        button(42,36,156,22,"Back to game",focus==0);
        button(42,62,156,22,"Quit to title",focus==1);
        button(42,88,156,22,"Options",focus==2);break;
    case Dead:
        center(40,"You died!");
        button(33,67,84,21,"Respawn!",!focus);button(123,67,84,21,"Main menu",focus);break;
    case Inventory:gridMenu();break;
    case Recipes:recipeMenu();break;
    default:break;
    }
    if(noticeTime>0 && notice){
        int w=width(notice);rect(117-w/2,88,w+6,11,0x1082);center(90,notice);
    }
}
float repeatDelay;
void chooseWorld(int index,bool replace){
    noticeTime=0;slot=index;creative=false;newSeed=3030+slot;strcpy(newName,"My World");typing=seedEdited=false;
    strcpy(seedInput,number(newSeed));
    if(!slots[slot].serial)enter(Create);
    else if(replace)enter(Confirm);
    else resumeGame();
}
void update(unsigned keys,unsigned edge,float dt){
    bool ok=edge&Okay,back=edge&Pause;
    if(state==Playing){
        if(back){enter(Paused);noticeTime=0;}
        else if(edge&(Bag|0x80000000u))openBag();
        else if(edge&Craft)crafting();
        else simulate(keys,edge,dt);
        return;
    }
    if(state==Create && typing){
        char* field=focus==1?seedInput:newName;
        int n=strlen(field);
        if(ok){typing=false;if(focus==1){seedEdited=true;focus=2;}}
        else if(back && typed!='p' && typed!='P'){strcpy(field,originalText);typing=false;}
        else if((edge&Erase)&&n)field[n-1]=0;
        else if(typed && n<(focus==1?24:16) && width(field)+glyph(typed)<166){
            field[n]=typed;field[n+1]=0;
        }
        return;
    }
    constexpr unsigned arrows=Up|Down|West|East|LookU|LookD|LookW|LookE;
    if(edge&arrows)repeatDelay=.34f;
    else if((keys&arrows)&&(repeatDelay-=dt)<0){edge|=keys&arrows;repeatDelay=.13f;}
    int y=!!(edge&(Down|LookD))-!!(edge&(Up|LookU));
    int x=!!(edge&(East|LookE))-!!(edge&(West|LookW));
    if(ok||back||x||y)play(s_click,0,53);
    auto menu=[&](int count){focus=(focus+y+count)%count;};
    switch(state){
    case Title:
        focus=clamp(focus+(x?x:y),-1,1);
        if(back)enter(ExitGame);
        else if(ok){
            returnTo=Title;
            if(!focus)enter(Worlds,slot);
            else if(focus>0)enter(Options);
            else enter(Join);
        }
        break;
    case Join:if(back||ok)enter(Title);break;
    case ExitGame:
        if(x||y)focus=!focus;
        if(back||(ok&&!focus))enter(Title);
        else if(ok)exitRequested=true;
        break;
    case Worlds:
        if(x)focus=x<0?-1:3;
        if(y)focus=focus==-1||focus==3?(y>0?0:2):clamp(focus+y,-1,3);
        if(back || (ok && focus==-1))enter(Title);
        else if(ok && focus==3){
            int i=0;while(i<3 && slots[i].serial)i++;
            if(i<3)chooseWorld(i,false);else notify("Full: Backspace to replace");
        }else if((ok||edge&Erase) && unsigned(focus)<3)chooseWorld(focus,edge&Erase);
        break;
    case Confirm:
        if(x||y)focus=!focus;
        if(back||(ok&&!focus))enter(Worlds,slot);else if(ok)enter(Create);break;
    case Create:{
        constexpr int order[]={3,0,1,2,1};
        constexpr int reverse[]={1,2,3,0,3};
        if(y)focus=(y<0?order:reverse)[focus];
        if(back || (focus==4 && ok))enter(Worlds,slot);
        else if(!focus && (ok||x))creative=!creative;
        else if(ok && (focus==1 || focus==3)){
            char* field=focus==1?seedInput:newName;
            strcpy(originalText,field);typing=true;
            if(focus==1?!seedEdited:!strcmp(newName,"My World"))field[0]=0;
        }else if(ok && focus==2){
            if(*seedInput)newSeed=parseSeed(seedInput);
            else{newSeed=scramble(unsigned(clockTime*10000))&0x7fffffffu;strcpy(seedInput,number(newSeed));}
            newGame();
        }
        else if(x && (focus==4||focus==2))focus=x<0?4:2;
        break;
    }
    case Options:
        menu(7);
        if(back || (ok && focus==6))enter(returnTo,returnTo==Title?1:2);
        else if(x||ok){
            if(ok)x=1;
            if(!focus)quality=(quality+3+x)%3;
            if(focus==1)distance=12+(distance-12+16+x*4)%16;
            if(focus==2)lookRate=1+(lookRate-1+x+4)%4;
            if(focus==3)muted=!muted;
            if(focus==4)showStats=!showStats;
            if(focus==5)enter(Help);
        }
        break;
    case Help:if(ok||back)enter(Options,5);break;
    case Paused:
        menu(3);
        if(x)muted=!muted;
        if(back||(ok&&!focus))enter(Playing);
        else if(ok && focus==2){returnTo=Paused;enter(Options);}
        else if(ok && save())enter(Title);
        break;
    case Dead:
        if(x||y)focus=!focus;
        if(ok){if(!focus)respawn();else if(save())enter(Title);}break;
    case Inventory:
        if(y<0 && focus<7)focus=-1;
        else if(focus<0 && y>0)focus=0;
        else if(focus>=0)focus=clamp(focus+x+7*y,0,inventoryCount-1);
        if(back||edge&Bag)enter(Playing);
        else if((edge&Craft)||(ok && focus<0))crafting();
        else if(ok){
            int id=inventory[focus];
            for(auto& b:p.belt)if(b==id)b=0;
            p.belt[p.selected]=id;notify(names[id]);enter(Playing);
        }
        break;
    case Recipes:
        if(x||y){
            noticeTime=0;int tab=(category(focus)+4+x)%4;
            if(x)focus=0;
            else focus=(focus+y+recipeCount)%recipeCount;
            while(category(focus)!=tab)focus=(focus+(x?1:y)+recipeCount)%recipeCount;
        }
        if(back||edge&Craft)enter(Playing);
        else if(edge&Bag)openBag();
        else if(ok)make();
        break;
    default:break;
    }
}
