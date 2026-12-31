constexpr int menuSize=sizeof modes/sizeof *modes;
int requestedKind,requestedLevel;
int moveGrid(int pos,int x,int y,int w,int count){
    if(x)return (pos+x+count)%count;
    if(y)return (pos+w*y+count)%count;
    return pos;
}
void chooseLevel(int kind,int level){
    if(user.resume){requestedKind=kind;requestedLevel=level;enter(Confirm);}
    else setup(Kind(kind),level);
}
void listMenu(int kind){
    menu=kind;enter(List);option=(kind==Adventure)?min(49,user.cleared):0;
}
void openMenu(){
    sound(s_gravebutton);
    if(menu==0&&user.resume){
        loadField(boardField());enter(Play);soundTrack();return;
    }
    if(menu<7){listMenu(menu);return;}
    if(menu==7){enter(Garden);gardenIndex=0;toolTime=-100;loadField(6);song(s_zengarden);}
    if(menu==8){enter(Shop);loadField(10+(user.cleared/10)%2);sound(s_crazydaveshort1);}
    if(menu==9){enter(Book);bookIndex=0;}
    if(menu==10)enter(Achievements);
    if(menu==11){previousPage=Home;enter(Help);}
    if(menu==12)enter(Quit);
}
void garden(unsigned key,int x,int y){
    gardenIndex=moveGrid(gardenIndex,x,y,8,32);
    auto& p=user.pots[gardenIndex];
    if(key&Go){
        if(!p.type){msg("Купи росток у Дейва");return;}
        if(p.stage>=3){msg("Цветок вырос. X - продать");return;}
        if(p.water){msg("Пока не нужно поливать");return;}
        p.stage++;p.water=2;user.coins+=100;sound(s_watering);
        toolTime=clockUI;toolPot=gardenIndex;toolId=a_zengarden_wateringcan;
        if(p.stage==3){user.grown++;user.coins+=500;award(9);}
        save();
    }
    if((key&Dig)&&p.type&&p.stage==3){p={};user.coins+=2000;sound(s_coin);save();}
    if((key&Next)&&user.coins>=50&&p.type&&p.water){
        toolTime=clockUI;toolPot=gardenIndex;toolId=a_zengarden_fertilizer;
        user.coins-=50;p.water=0;sound(s_fertilizer);save();
    }
}
int shopPrice(int index){
    constexpr int slots[]={750,5000,20000,80000};
    if(!index)return user.slots==10?0:slots[user.slots-6];
    if(index==10)return 500;
    return user.bought&(1u<<(index-1))?0:prices[index-1];
}
void buy(){
    int amount=shopPrice(sel);
    if(!amount||user.coins<amount){msg(amount?"Мало монет":"Уже куплено");sound(s_buzzer);return;}
    if(!sel)user.slots++;
    else if(sel==10){
        auto p=find_if(begin(user.pots),end(user.pots),[](PotPlant p){return !p.type;});
        if(p==end(user.pots)){msg("Сад заполнен");return;}
        *p={1+(user.visits++*7+user.wins)%40,0,0};
    }else user.bought|=1u<<(sel-1);
    user.coins-=amount;sound(s_coin);msg("Куплено!");save();
}
void chooseSeed(){
    if(!available(seedCursor)){msg(seedCursor>=40?"Продаётся у Дейва":"Ещё не открыто");return;}
    if(seedCursor==COPY){
        if(b.cards[b.slot]<0||b.cards[b.slot]>=40){msg("Сначала выбери обычное семя");return;}
        b.copy=b.cards[b.slot];
    }
    auto found=find(b.cards,b.cards+b.slots,seedCursor);
    if(found!=b.cards+b.slots)swap(*found,b.cards[b.slot]);else b.cards[b.slot]=seedCursor;
    b.slot=(b.slot+1)%b.slots;sound(s_seedlift);
}
void controls(unsigned keys){
    if(!keys)return;
    int x=!!(keys&Right)-!!(keys&Left),y=!!(keys&Down)-!!(keys&Up);
    int dir=x?x:y,cycle=!!(keys&Next)-!!(keys&Prev);
    bool ok=keys&Go,back=keys&Pause;
    if(keys&Sound){user.mute=!user.mute;if(page==Home)save();}
    if(keys&Auto){user.automatic=!user.automatic;msg(user.automatic?"Автосбор включён":"Пробел - собрать");}
    if(keys&Fast)user.fast=!user.fast;
    if((keys&HelpKey)&&page!=Help){previousPage=page;sub=sel;enter(Help);return;}
    if((page==Play||page==Seeds)&&b.slots){
        if(cycle)b.slot=(b.slot+cycle+b.slots)%b.slots;
        for(int i=0;i<b.slots;i++)if(keys&(Num<<i))b.slot=i;
    }
    switch(page){
    case Home:
        if(dir||cycle){menu=(menu+dir+cycle+menuSize)%menuSize;sound(s_tap);}
        if(back)enter(Quit);
        else if((keys&Clear)&&user.resume)listMenu(0);
        else if(ok||keys&Grab)openMenu();
        break;
    case Confirm:case Quit:
        if(dir)sel^=1;
        if(back||(ok&&!sel)){if(page==Quit)home();else listMenu(menu);}
        else if(ok){
            if(page==Quit){save();exitRequested=true;}
            else{user.resume=false;setup(Kind(requestedKind),requestedLevel);}
        }
        break;
    case List:{
        int n=maxLevels[menu];if(!menu)n=min(50,user.cleared+1);
        option=(option+dir+cycle*5+n*6)%n;
        if(back)home();else if(ok||keys&Grab)chooseLevel(menu,option+1);
        break;
    }
    case Seeds:
        seedCursor=moveGrid(seedCursor,x,y,7,49);
        if(back){home();return;}
        if(ok)chooseSeed();
        if(keys&Clear)defaultDeck();
        if(keys&Grab){
            bool armed=false;for(int p:b.cards)armed|=p>=0;
            if(armed)start();
        }
        break;
    case Play:{
        if(back){enter(Paused);sound(s_pause);break;}
        if(x)b.col=(b.col+x+9)%9;
        if(y){do{b.row=(b.row+y+b.rows)%b.rows;}while(!lane(b.row));}
        if((keys&Grab)&&b.planning){b.planning=false;b.timer=70;msg("Обороняйся!");}
        else if((keys&Grab)&&b.rule==Slot){
            if(b.sun>=25){
                b.sun-=25;sound(s_slot_machine);burst(1,120,a_slotmachine,18);
                constexpr int p[]={PEA,NUT,SNOW,CHERRY,DOUBLE};
                int n=rnd(5);addCard(p[n]);if(rnd(2)==0)b.sun+=50;
                if(rnd(5)==0)b.sun+=100;
            }
        }else if(keys&Grab)collect();
        if((keys&Dig)&&b.rule!=Brains&&!match()&&b.rule!=Vases){
            auto& t=b.cells[b.row][b.col];
            if(b.cannon>=0)b.cannon=-1;
            else{
                if(t.type==-2&&b.col>0)removePlant(b.cells[b.row][b.col-1]);
                if(t.type==COB&&b.col<8)b.cells[b.row][b.col+1].type=-1;
                if(t.type==-2)t.type=-1;
                smash(t);sound(s_shovel);
            }
        }
        if(ok)interact();
        break;
    }
    case Paused:
        sel=(sel+dir+5)%5;
        if(back||(ok&&!sel))enter(Play);
        else if(ok){
            if(sel==1){user.resume=true;save();if(!saveError){home();menu=0;}}
            else if(sel==2){user.resume=false;setup(b.kind,b.level);}
            else if(sel==3){previousPage=Paused;sub=sel;enter(Help);}
            else{user.resume=false;save();home();}
        }
        break;
    case Win:case Loss:case Letter:
        if(back)home();
        else if(ok){
            if(page==Loss)setup(b.kind,b.level);
            else if(page==Win&&b.kind==Adventure&&(b.level%10==9||b.level==50)){
                enter(Letter);loadField(b.level==50?20:15+b.level/10);sound(s_paper);
            }
            else if(b.level<maxLevels[b.kind])setup(b.kind,b.level+1);
            else home();
        }
        break;
    case Help:
        if(dir||cycle)sel^=1;
        if(ok||back||keys&HelpKey){enter(previousPage);sel=sub;}break;
    case Book:
        bookIndex=moveGrid(bookIndex,x,y,8,75);
        if(cycle)bookIndex=bookIndex<49?49:0;
        if(ok){actor=bookIndex;actionSlot=0;enter(Theater);}
        else if(keys&Grab){article=bookIndex;leafIndex=0;enter(Article);readPage(article*4);}
        else if(keys&Clear)converse(0,talkCount-1,Book);
        else if(back)home();break;
    case Article:{
        bool awardPage=article>=75;
        if(back||ok){enter(awardPage?Achievements:Book);break;}
        if(cycle){
            int count=awardPage?awardCount:75,first=awardPage?75:0;
            article=first+(article-first+cycle+count)%count;leafIndex=0;
            if(!awardPage)bookIndex=article;
        }else leafIndex=clamp(leafIndex+dir,0,max(0,int(copyText.pages)-1));
        readPage(article*4+leafIndex);break;
    }
    case Speaking:
        if(afterTalk==Book&&(dir||cycle)){say((talkIndex+dir+cycle*10+talkCount)%talkCount);break;}
        if(ok&&talkIndex<lastLine)say(talkIndex+1);
        else if(back||ok||keys&Grab){
            if(afterTalk==Digging){
                for(int j=0;j<3;j++)put(b.cells[j+1][2],PEA);
                b.row=1;b.col=2;
            }
            enter(afterTalk);
            if(page==Play)sound(s_readysetplant);
        }
        break;
    case Digging:
        if(x)b.col=(b.col+x+9)%9;
        if(y)b.row=(b.row+y+5)%5;
        if((keys&Dig)&&b.cells[b.row][b.col].type>=0){
            removePlant(b.cells[b.row][b.col]);sound(s_shovel);
            if(b.cells[1][2].type<0&&b.cells[2][2].type<0&&b.cells[3][2].type<0)
                converse(line2410,line2415,Play);
        }
        if(back)home();
        break;
    case Theater:
        if(back){enter(Book);break;}
        if(x||cycle){
            actor=(actor+x+cycle*10+effectEnd)%effectEnd;actionSlot=0;over=0;
        }
        if(ok||y){
            if(!readDirectory(actor))break;
            int step=y?y:1;
            auto old=directory.strip[actionSlot].block;
            for(int j=0;j<32;j++){
                actionSlot=(actionSlot+step+32)%32;
                auto s=directory.strip[actionSlot];
                if(s.count&&s.block!=old)break;
            }
            over=0;
        }
        if(keys&Grab){actionSlot=31;over=0;}
        break;
    case Garden:if(back)home();else garden(keys,x,y);break;
    case Shop:sel=(sel+dir+11)%11;if(back)home();else if(ok)buy();break;
    case Achievements:
        sel=(sel+dir+10)%10;
        if(keys&Grab){article=75;leafIndex=0;enter(Article);readPage(300);}
        else if(back||ok)home();break;
    }
}
