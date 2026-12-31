enum Trick {Check,Double,Cool,Bless,Bell,Break,Doping,Toss,Kiss,ResetShot,LiverCard,CurseCard=14};
int you,fam,limit,goal,turn,opponent,first,known,held,cards[16],glassID[3],power[3],weak,strong,strongCount;
int rulesNow[2],proposal[2],price,ruleCounter,restricted,forbidden,forced,lastTrick,bonus,drank,earned;
int expires[16],rerolls,extraDrink,experience,oldLevel,tableRank;
bool victory,disarm,devil,transfer,halfGain,kissed;
float pickedAt;
int drinkPose,cheersPose;
bool sipPlayed;
int table(){return challenge()?challengeTable[min(98,int(p.round))]:p.zone;}
int handLimit(){return min(12,players[p.level][3]+p.handBonus);}
int baseLimit(){return players[p.level][2]+p.maxBonus;}
bool rule(int n){return rulesNow[0]==n||rulesNow[1]==n;}
int mult(){return rule(2)?3:rule(1)?2:1;}
int rankOf(int id){
    if(id>=LiverCard)return (id-LiverCard)%4;
    auto a=tricks[id];
    int test=you+p.nextReq-(rule(9)?20:0);
    for(int r=p.rank[id];r>=0;r--)if(test>=a[6+r]+(id==Kiss?limit:0))return r;
    return -1;
}
void gain(int id){if(held<16){expires[held]=turn+2;cards[held++]=id;}}
void removeCard(int i){
    for(int j=i+1;j<held;j++){cards[j-1]=cards[j];expires[j-1]=expires[j];}
    held--;
}
int passive(){
    int total=0;
    for(int i=0;i<held;i++)if(cards[i]>=LiverCard)total+=(cards[i]<CurseCard?-1:1)*(1+rankOf(cards[i]));
    return total;
}
void spend(int cost){p.coins-=cost;if(cost&&!p.coins)trophy(35);}
int randomCard(){
    int pool[10]={0,1,2},n=3;
    for(int i=4;i<11;i++)if(p.openDrinks&(1<<i))pool[n++]=bottles[i][2]-1;
    return pool[randomN(n)];
}
void drawCard(int drink){
    int sp=bottles[drink][2],roll=randomN(100);
    gain(sp?sp-1:roll<70?Check:roll<90?Double:Cool);
}
int strength(int i){return (i==11?max(1,fam):bottles[i][1])*mult();}
int special(int fallback){
    int pool[14],n=0;
    for(int j=4;j<11;j++)if((p.openDrinks&(1<<j))&&bottles[j][1]==bottles[fallback][1]){
        pool[n++]=j;if(p.boost&(1<<j))pool[n++]=j;
    }
    return n&&randomN(100)<(rule(5)?60:30)?pool[randomN(n)]:fallback;
}
void deal(){
    weak=special(0);strong=special(1);
    if(rule(3)||rule(11))weak=2;
    if(rule(4)||rule(11))strong=3;
    if(rule(6)||((p.openDrinks&2048)&&randomN(10)==0))strong=11;
    if(rule(8)){weak=special(1);strong=3;}
    int roll=randomN(100);strongCount=roll<45?1:roll<90?2:roll<95?0:3;
    for(int i=0;i<3;i++){glassID[i]=i<strongCount?strong:weak;std::swap(glassID[i],glassID[randomN(i+1)]);}
    for(int i=0;i<3;i++)power[i]=strength(glassID[i]);
    bonus=10+(strongCount==0||strongCount==3?10:0)+((weak>=4||strong>=4)?10:0);
    first=forced=-1;known=extraDrink=0;transfer=halfGain=disarm=devil=false;
    selection=0;enter(Deal);
}
void duel(){
    voice={};p.room=0;p.retry=0;you=fam=p.drink;limit=baseLimit()+p.nextMax;
    goal=challenge()?challengeHP[p.round]:levels[p.zone][min(2,int(p.round))];
    if(p.hard)goal=goal*3/2;
    turn=1;held=earned=drank=experience=ruleCounter=0;
    rulesNow[0]=rulesNow[1]=0;kissed=false;
    rerolls=p.freeChanges+p.nextFree;restricted=forbidden=-1;oldLevel=p.level;
    seed^=u32(10000*timeNow);if(!seed)seed=1;
    for(int j=0;j<players[p.level][4];j++)drawCard(0);
    for(int j=0;j<p.nextCards;j++)gain(randomN(3));
    deal();react(CS_Battle_Bottle_Wait_Select);
}
bool available(int n){
    if(!n)return true;
    auto s=famSkill[n-1];int unlocked=0;
    for(int j=4;j<11;j++)unlocked+=bool(p.openDrinks&(1<<j));
    return s[2]&&unlocked>=s[3]&&100*fam>=goal*s[4];
}
void propose(){
    int lv=table();bool pair=randomN(100)<comboChance[lv];
    auto pool=pair?combos[lv]:skills[lv];
    int sum=0;
    for(int i=0;i<16;i++)if(available(pool[i][0])&&available(pool[i][1]))sum+=pool[i][2];
    int roll=randomN(sum);proposal[0]=1;proposal[1]=0;price=100;
    for(int i=0;i<16;i++){
        auto s=pool[i];if(!available(s[0])||!available(s[1]))continue;
        if((roll-=s[2])>=0)continue;
        proposal[0]=s[0];proposal[1]=s[1];price=s[3];break;
    }
    if(!proposal[0]){
        int ids[16],n=0;
        for(auto& row:skills[lv])if(row[0]&&available(row[0]))ids[n++]=row[0];
        if(n){int i=randomN(n);proposal[0]=ids[i];proposal[1]=n>1?ids[(i+1)%n]:0;price=210;}
        else proposal[0]=1;
    }
    enter(Rule);effect(Snd::femmetrick_rule);react(CS_Battle_FamRule_Suggest);
}
void acceptRule(){
    for(int i=0;i<2;i++)rulesNow[i]=proposal[i];
    if(rule(6))fam/=2;
    if(rule(7))for(int j=0;j<held;j++)if(cards[j]<LiverCard)cards[j]=randomCard();
    if(rule(15)&&held){int j=randomN(held);cards[j]=CurseCard+min(3,table());expires[j]=turn+2;trophy(25);}
    if(rule(16))for(int j=0;j<held;j++){
        int k=randomN(held);std::swap(cards[j],cards[k]);std::swap(expires[j],expires[k]);
    }
    restricted=rule(12)&&held?cards[randomN(held)]:-1;
    forbidden=rule(18)&&held?randomN(held):-1;
    deal();
}
void signedNum(int x,int y,int v,u16 col=bright){
    text(x,y,v<0?"-":"+",col);num(x+6,y,unsigned(v<0?-v:v),col);
}
int tax(){return rule(19)?20*mult():0;}
bool usable(int i){
    int id=cards[i],r=rankOf(id);
    return id<LiverCard&&r>=0&&p.coins>=unsigned(tax())&&(restricted<0||id==restricted)&&i!=forbidden&&
        !(id==Check&&(known&(1<<selection)))&&!(id==Cool&&limit+tricks[id][14+r]<1);
}
void useCard(){
    if(!usable(menu)){effect(Snd::error);flash(SYS_05BTN_ING_022);return;}
    int id=cards[menu],r=rankOf(id),v=tricks[id][10+r],ex=tricks[id][14+r];
    spend(tax());removeCard(menu);lastTrick=id;trophy(3);
    if(forbidden>menu)forbidden--;
    switch(id){
    case Check:known|=1<<selection;if(randomN(100)<v)known|=1<<((selection+1+randomN(2))%3);break;
    case Double:forced=id;halfGain=randomN(100)<v;break;
    case Cool:you=max(0,you+v);limit+=ex;break;
    case Bless:power[selection]=clamp(power[selection]*v,-999,999);break;
    case Bell:forced=id;devil=randomN(100)<v;break;
    case Break:forced=id;disarm=true;if(randomN(100)<v)for(int j=0;j<ex;j++)gain(Check);break;
    case Doping:for(int j=0;j<drank&&held<16;j++)gain(LiverCard+r);break;
    case Toss:tableRank=r;break;
    case Kiss:forced=id;transfer=kissed=true;extraDrink=ex;trophy(26);break;
    case ResetShot:for(int j=0;j<held;j++)cards[j]=randomCard();if(randomN(100)<v)gain(Check);break;
    }
    constexpr int effects[]={Snd::trick_lighter,Snd::trick_twohand,Snd::trick_icepick,Snd::trick_demonblessing,
        Snd::trick_bell,Snd::trick_hammer,Snd::trick_doping,Snd::cointoss,Snd::kiss,Snd::trick_resetshot};
    constexpr int replies[]={CS_Trick_Check_Reaction,CS_Trick_TwoHand_Reaction,CS_Trick_CoolDown_Reaction,
        CS_Trick_DemonBlessing_Reaction,CS_Trick_MadnessBell_Reaction,CS_Trick_Breakthrough_Reaction,
        CS_Trick_Doping_Reaction,CS_Trick_HeavenHell_Reaction,CS_Trick_PukeyKiss_Reaction,CS_Trick_ResetShot_Reaction};
    effect(effects[id]);react(replies[id],r);enter(TrickMovie);
}
void drink(){
    if(forced==Double&&first<0){first=selection;selection=(selection+1)%3;effect(Snd::selectglass);return;}
    opponent=first<0?(selection+1+randomN(2))%3:3-first-selection;
    int phase=fam*3<goal?0:fam*3<goal*2?1:2;
    constexpr int toasts[]={Img::movie_t_fam_cheers_a_typea,Img::movie_t_fam_cheers_a_typeb,Img::movie_t_fam_cheers_a_typec_01};
    constexpr int drinks[]={Img::movie_t_fam_drink_a_typea_01,Img::movie_t_fam_drink_b_typea_01,Img::movie_t_fam_drink_a_typec_01};
    cheersPose=toasts[phase];drinkPose=drinks[phase]+(power[opponent]>=5);sipPlayed=false;
    int player=0,enemy=power[opponent],taken=0;
    for(int i=0;i<3;i++)if((i==selection||i==first)&&!disarm){
        constexpr int unlock[]={0,0,4,22,15,21,17,20,16,18,19,23};
        trophy(unlock[glassID[i]]);player+=power[i];taken++;drawCard(glassID[i]);
    }
    if(devil)enemy+=power[3-selection-opponent];
    if(halfGain)player/=2;
    if(player>0)player=max(0,player+passive()*taken);
    if(transfer){enemy+=player;player=held=0;for(int j=0;j<extraDrink;j++)gain(Check);}
    if(rule(17)&&player<=enemy)limit=max(1,limit-10);
    if(rule(13))enemy=-enemy;
    if(rule(14)&&fam+enemy>=goal&&fam+enemy<goal+10)enemy=goal-6-fam;
    you=max(0,you+player);fam=max(0,fam+enemy);drank+=taken;experience+=max(0,player);
    ruleCounter+=(devil?2:1)*mult();int pay=bonus*mult()*max(1,int(p.coinMult));
    p.coins+=pay;earned+=pay;
    for(int j=held-1;j>=0;j--)if(cards[j]>=LiverCard&&expires[j]<=turn+1)removeCard(j);
    effect(Snd::selectglass);react(enemy>=5?CS_Battle_Drink_High:CS_Battle_Drink_Low);enter(Reveal);
}
void settle(){
    if(you>=limit||fam>=goal){
        victory=you<limit;
        p.overkill=victory&&fam>=goal+10;p.spent=0;
        if(victory){
            p.wins++;p.round=min(challenge()?99:3,p.round+1);int award=p.overkill?200:100;p.coins+=award;earned+=award;
            trophy(2);if(fam>=99)trophy(28);
        }else p.losses++;
        p.xp+=experience;p.drink=p.nextMax=p.nextCards=p.nextReq=p.nextFree=0;p.boost=0;p.coinMult=1;
        while(p.level<19&&p.xp>=unsigned(players[p.level+1][p.hard])){
            p.xp-=players[p.level+1][p.hard];p.level++;p.lives+=players[p.level][5]-players[p.level-1][5];
        }
        if(oldLevel!=p.level)effect(Snd::levelup);
        enter(Finish);return;
    }
    if(held>handLimit()){enter(Discard);return;}
    turn++;restricted=forbidden=-1;rerolls=p.freeChanges+p.nextFree;
    if(rule(13)||rule(17))rulesNow[0]=rulesNow[1]=0;
    if(ruleCounter>=3){ruleCounter=0;propose();}else deal();
}
int coinFace(){constexpr float speeds[]={16,8,4,1.6f};return int(age*speeds[tableRank])&1;}
void battleInput(unsigned tap,int d,bool ok){
    if(state==Deal){
        int cost=rerolls?0:rerollPrice[p.zone]*mult();
        if(tap&Reload){
            if(p.coins<unsigned(cost)){effect(Snd::error);return;}
            if(rerolls)rerolls--;spend(cost);deal();effect(Snd::bottlechange);react(CS_Battle_Bottle_Cancel);
        }else if(ok){enter(Pick);selection=1;pickedAt=timeNow;effect(Snd::putglass);react(CS_Battle_Bottle_Confirm);}
    }else if(state==Cards||state==Discard){
        if(state==Cards&&(tap&(Pause|Map))){enter(Pick);return;}
        menu=(menu+d+held)%held;
        if(ok&&state==Cards)useCard();
        else if(ok){removeCard(menu);if(held<=handLimit())settle();else menu=0;}
    }else if(state==TrickMovie){
        int id=tricks[lastTrick][1]-1;
        if(ok||id<0||age*art[id].fps>=art[id].frames||age>3)enter(lastTrick==Toss?Coin:Pick);
    }else if(state==Coin&&ok){
        int i=coinFace();glassID[selection]=2+i;power[selection]=strength(2+i);known|=1<<selection;
        effect(Snd::cointoss_decided);enter(Pick);
    }else if(state==Pick){
        if((tap&Map)&&held&&forced<0){enter(Cards);react(CS_Battle_Trick_Wait_Select);return;}
        selection=(selection+d+3)%3;
        if(selection==first)selection=(selection+d+3)%3;
        if(d){pickedAt=timeNow;effect(Snd::focusglass);}
        if(ok)drink();
    }else if(state==Reveal){
        if(!sipPlayed&&age>1.3f&&!disarm){effect(Snd::drinking);sipPlayed=true;}
        if(ok)settle();
    }
    else if(state==Rule){
        if(d&&proposal[1])menu^=1;
        if(tap&Reload){if(p.coins>=unsigned(price)){spend(price);propose();}else effect(Snd::error);}
        else if(ok)acceptRule();
    }else if(state==Finish&&ok)result();
}
void numberAt(int x,int y,int n,u16 c){
    num(x-(n>=1000?12:n>=100?9:n>=10?6:3),y,n,c);
}
void scoreBoard(int down=0){
    blit(boardPixels,203,52-down,60,72);
    for(int i=0;i<2;i++){
        int x=192+i*21,y=35-down,v=i?you:fam,top=i?limit:goal;
        u16 c=i?mint:rose;
        int h=43*clamp(v,0,top)/top;
        fill(178+i*49,42-down,2,43,ink);fill(178+i*49,85-down-h,2,h,c);
        center(y,i?tr("ВЫ","YOU"):tr("ОНА","HER"),c,x);
        numberAt(x,y+12,v,bright);fill(x-8,y+22,16,1,dim);
        numberAt(x,y+26,top,bright);
    }
}
int idlePose(){
    return fam*3<goal?Img::movie_t_fam_standby_a_typea_02:fam*3<goal*2?Img::movie_t_fam_standby_a_typeb:Img::movie_t_fam_standby_a_typec_01;
}
void counterHands(){
    int f=int(timeNow*6)%4;
    prop(Stage::wait,20,118,f);
    prop(Stage::wait,220,118,f,true);
}
void shots(int down=0){
    for(int i=0;i<3;i++){
        int x=120+Stage::glasses[i],y=108-down;
        bool on=i==selection;
        if(!down&&age<.43f)prop(Stage::start,x,y+4,int(age*24));
        else shot(x,y,on,timeNow-pickedAt);
        if(i==first)center(y-24,tr("ВЫ","YOU"),mint,x);
        else if(known&(1<<i))signedNum(x-7,y-23,power[i],bright);
        else center(y-23,"?",on?rose:bright,x);
    }
}
void ruleRibbon(int n){
    prop(Stage::obi_pink,51,9);
    label(word(famSkill[n-1][0]),6,51,15,0xffff);
}
void money(int x,int y){sprite(Img::coinbar,x,y);num(x-24,y-3,p.coins,bright);}
void paintBattle(){
    if(state==TrickMovie){bar(idlePose());scoreBoard();shots();int id=tricks[lastTrick][1]-1;if(id>=0)film(id,age,false);if(remark)say(remark);return;}
    if(state==Coin){bar();sprite(Img::coin+coinFace(),120,58);center(90,word(bottles[2+coinFace()][0]));center(117,"ENTER / STOP",rose);return;}
    if(state==Rule){
        bar(Img::movie_t_fam_suggest_a_typea);money(34,11);
        if(age<1.75f){
            int a=Stage::cutins[proposal[0]-1],id=Stage::Bottle+a;
            if(proposal[1]){
                int b=Stage::cutins[proposal[1]-1];
                constexpr int pair[][3]={{0,1,2},{1,3,4},{2,4,5}};
                id=Stage::BottleBottle+pair[a][b];
            }
            prop(id,120,40,int(age*12));
        }
        counterHands();prop(Stage::Panel,120,89);
        prop(Stage::obi_pink,120,72);
        label(word(famSkill[proposal[menu]-1][0]),69,120,25,0xffff);
        if(proposal[1])text(34,69,"<>",rose);
        rolling(famSkill[proposal[menu]-1][1],82,3,29);
        prop(Stage::hand_l,45,122);prop(Stage::hand_r_on,195,122);
        text(24,118,"R -",bright);num(45,118,price,rose);center(118,"ENTER",bright,195);return;
    }
    if(state==Cards||state==Discard){
        int down=36+int(21*min(1.f,age*5));
        bar(idlePose(),timeNow,down);scoreBoard(down);shots(down);
        prop(Stage::obi_pink,51,10);label(word(state==Cards?SYS_05BTN_ING_020:SYS_05BTN_ING_080),7,51,16,0xffff);
        int id=cards[menu],r=max(0,rankOf(id));bool blind=rule(16)&&state==Cards;
        int start=clamp(menu-2,0,max(0,held-5));
        for(int j=start;j<min(held,start+5);j++){
            int x=27+(j-start)*37,y=j==menu?66:76;
            if(!blind&&cards[j]>=LiverCard)prop(cards[j]<CurseCard?Stage::Demonliver:Stage::Baddrunk,x,y);
            else sprite(blind?Img::cardback:Img::card1_0+cards[j]*4+max(0,rankOf(cards[j])),x,y);
            if(j==menu)border(x-17,y-29,35,59,bright);
        }
        prop(Stage::wait,217,96,int(age*6));prop(Stage::Panel,120,111);
        prop(Stage::obi_green,104,94);
        if(id>=LiverCard){
            int title=(id<CurseCard?SYS_00TRK_101_00_01:SYS_00TRK_201_00_01)+r;
            label(blind?"???":word(title),91,120,29,bright);
            if(state==Discard)center(111,tr("ENTER / СБРОСИТЬ","ENTER / DISCARD"));
            else if(!blind)rolling(title+4,102,3,29);
            return;
        }
        label(blind?"???":word(tricks[id][0]),91,104,22,ink);
        if(!blind){numberAt(168,91,max(0,tricks[id][6+r]+(id==Kiss?limit:0)),rose);text(183,91,"LV");num(198,91,r+1);}
        if(state==Discard)center(111,tr("ENTER / СБРОСИТЬ","ENTER / DISCARD"));
        else if(!usable(menu))center(111,word(SYS_05BTN_ING_022),rose);
        else if(!blind)rolling(tricks[id][2+r],102,3,29);
        return;
    }
    if(state==Reveal)bar(age<1.1f?cheersPose:drinkPose,age<1.1f?age:age-1.1f);
    else bar(idlePose(),timeNow);
    scoreBoard();
    if(state==Deal){
        money(34,37);counterHands();
        if(rulesNow[0])ruleRibbon(rulesNow[rulesNow[1]?int(age/2)%2:0]);
        prop(Stage::banner,190,9);center(6,tr("РАУНД","ROUND"),ink,183);num(205,6,p.round+1,ink);
        text(176,17,tr("ХОД","TURN"),bright);num(204,17,turn);
        for(int i=0;i<3;i++){
            int x=94+i*26,id=i<3-strongCount?weak:strong;
            auto a=art[Img::drink10+id];
            if(a.w*a.h>4100||!readAt(gallery,a.start,scratch,a.w*a.h*2)){fault=true;return;}
            int w=a.w*40/a.h;
            for(int y=0;y<40;y++)for(int j=0;j<w;j++){
                auto c=scratch[(y*a.h/40)*a.w+j*a.w/w];
                if(c)screen[58+y][x+j-w/2]=c;
            }
            shade(x-12,80,24,11);shade(x-12,80,24,11);signedNum(x-7,82,strength(id),bright);
        }
        shade(65,97,110,38);shade(65,97,110,38);
        label(word(bottles[strongCount==3?strong:weak][0]),99,120,18);
        if(strongCount&&strongCount<3)label(word(bottles[strong][0]),110,120,18);
        center(123,tr("БОНУС","BONUS"),rose,108);signedNum(128,123,bonus*mult(),gold);
        prop(Stage::hand_l,31,111);prop(Stage::hand_r_on,209,111);
        text(9,108,"R /",bright);num(33,108,rerolls?0:rerollPrice[p.zone]*mult(),rose);
        center(108,"ENTER",bright,209);return;
    }
    if(state==Finish){
        box(21,29,198,75);center(36,victory?tr("ПОБЕДА","VICTORY"):tr("ПОРАЖЕНИЕ","DEFEAT"),rose,120,2);
        text(39,59,"XP");signedNum(58,59,experience);text(122,59,"LV");num(141,59,p.level+1);
        text(39,73,tr("МОНЕТЫ","COINS"));signedNum(84,73,earned,gold);
        if(p.overkill)center(88,word(SYS_05BTN_ING_070),rose);
        center(118,tr("ENTER / ДАЛЬШЕ","ENTER / NEXT"));return;
    }
    if(rulesNow[0])ruleRibbon(rulesNow[rulesNow[1]?int(age/2)%2:0]);
    if(state==Reveal){
        if(!disarm&&age<2.35f)playerHand(age<1.1f?Stage::cheer:Stage::drink,age<1.1f?age:age-1.1f);
        if(age>=2.35f){
            shade(48,94,144,31);shade(48,94,144,31);
            for(int i=0;i<3;i++){
                int x=120+Stage::glasses[i];
                bool mine=(i==selection||i==first)&&!disarm;
                center(98,mine?tr("ВЫ","YOU"):i==opponent||devil?tr("ОНА","HER"):"-",mine?mint:rose,x);
                signedNum(x-7,111,power[i]);
            }
        }
        if(age>=2.35f)center(125,"ENTER  >",bright);return;
    }
    shots();
    if(held&&forced<0){prop(Stage::hand_l,30,116);text(10,113,"TAB",rose);num(36,113,held,bright);}
    center(125,forced==Double?
        (first<0?tr("ПЕРВАЯ РЮМКА","FIRST GLASS"):tr("ВТОРАЯ РЮМКА","SECOND GLASS")):
        tr("A/D / ВЫБОР   ENTER / ПИТЬ","A/D / SELECT   ENTER / DRINK"),rose);
}
