// Short translated overlays follow the point of interaction, leaving the
// table clear between actions. The optional status HUD is separate.
void say(int id,float time,int y=102){
    auto p=label(id);
    int w=p[0],h=p[1];
    y=min(130-h,y);
    if(!paused && time<1.6f && time*105<w && soundAt>=soundEnd)audioStart(41+int(time*12)%4);
    rect(116-w/2,y-3,w+8,h+6,0);
    word(id,120,y,cream,false,int(time*105)+2);
}
void keyHint(int id,int key,int x,int y){
    u8 k=prefs.keys[key];
    char name[]={keymap[k],0};
    text(x,y+1,k==41?"ENTER":name,selected);
    word(id,x+(k==41?34:10),y,white,true);
}
int itemLabel(Item it,bool desc=false){
    if(it==Remote)return desc?ui::REVERSE_TURN_ORDER:ui::REMOTE;
    return it?(desc?ui::HANDSAW_DESC:ui::HANDSAW)+int(it)-1:ui::EMPTY;
}
void overlay(){
    using namespace ui;
    if(paused){
        fade(9);word(PAUSE,120,23,selected);
        word(SOUND,99,49);word(muted?NO:YES,154,49,mint);
        keyHint(CONTINUE,4,71,73);keyHint(MENU,6,92,95);
        return;
    }
    if(state==Heaven || state==Flight){
        if(state==Heaven){
            if(age<2)fade(int(16*age));
            if(age>=10.8f){rect(81,114,78,16,0);keyHint(DOOR,4,85,118);}
        }else if(age>13.5f){
            word(DEAD,120,55,0);
            if(age>15.6f){
                rect(26,84,188,21,0);
                choose(RETRY,75,90,!focus);choose(EXIT,169,90,focus);
            }
        }
        return;
    }
    if(state==Records){
        fade(7);
        if(!cursor){
            word(SCORES,120,13,selected);
            for(int i=0;i<5;i++){num(61,33+i*12,i+1);num(113,33+i*12,profile.scores[i],mint);}
            center(98,profileReady?"SD PROFILE":"RAM PROFILE");
        }else{
            text(59,24,"BADGE");num(104,24,cursor);text(126,24,"/ 16");
            center(46,badge[cursor-1],amber,2);
            center(78,profile.achievements&(1u<<(cursor-1))?"UNLOCKED":"LOCKED",mint);
        }
        word(RETURN,120,116);return;
    }
    if(state==Help){
        fade(6);word(HELP,120,5,selected);
        keyHint(LOOK,0,9,23);keyHint(HEALTH,1,128,23);
        keyHint(TARGET,2,9,40);keyHint(ITEMS,7,128,40);
        keyHint(FIRE,4,9,57);keyHint(PAUSE,5,128,57);
        keyHint(MENU,6,9,74);keyHint(HELP,8,128,74);
        word(SHOTGUN_DESC,120,91,cream);word(RETURN,120,123,selected);
        return;
    }
    if(state==Bath || state==Lobby){
        if(age<5 || prefs.hud){
            rect(0,119,240,16,0);
            if(state==Bath){if(!returning)keyHint(ITEMS,7,4,123);keyHint(TERMINAL,8,86,123);}
            keyHint(DOOR,4,state==Bath?163:82,123);
        }
        if(game.mode==Double)word(DOUBLE_OR_NOTHING,120,5,selected);
        return;
    }
    if(state==CheckPills){
        if(age>1.3f){
            say(game.mode==Double?CLASSIC:CONSUME,age-1.3f,76);
            rect(0,95,240,40,0);
            choose(YES,76,99,!focus);choose(NO,164,99,focus);
            word(IMPAIR,120,113,cream);
        }
        return;
    }
    if(state==CRT){
        if(age>2.65f){
            rect(17,19,206,96,0x0020);
            if(age<5){
                text(28,27,"VOLTA ELECTRONICS - 4859013945",mint);
                if(age>3)text(28,44,"CHECKING PARTITION MATRIX",mint);
                for(int j=0;j<min(5,int((age-3)*4));j++)
                    text(28,59+9*j,j&1?"0 0 0 1 0 0 0 0":"0 1 0 0 0 1 0 0",mint);
            }else if(!focus){
                word(BEST_PAYOUT,120,27,mint);
                for(int i=0;i<5;i++){num(72,46+i*12,i+1);num(104,46+i*12,profile.scores[i],mint);}
            }else{
                auto s=profile.story;
                int values[]={s.shots,s.ejected,s.doors,s.smokes,s.beers*330,s.wins};
                for(int i=0;i<6;i++){word(SHOTS_FIRED+i,26,29+13*i,mint,true);num(179,29+13*i,values[i],mint);}
            }
            if(age>=5){text(24,118,"A/D",mint);word(RETURN,120,118);}
        }
        return;
    }
    if(state==Door && age>=4.15f && game.mode==Classic)say(returning?WELCOME:WAIVER,age-4.15f);
    if(state==Sign){
        if(age<2.1f)say(WAIVER,age+.3f,5);
        else{
            rect(0,121,240,14,0);
            text(4,125,"A-Z",cream);
            text(32,125,"SPACE",selected);
            char glyph[]={keypad[machineKey],0};
            text(68,125,glyph[0]=='<'?"DEL":glyph[0]=='>'?"OK":glyph,cream);
            text(116,125,"ENTER",selected);word(SIGN,151,124,cream,true);
        }
    }
    if(state==BloodForm)word(INVALID_NAME,120,119,red);
    if(state==Revival){
        if(age>=.5f && age<4.5f)say(YOURE_LUCKY,age-.5f);
        if(age>=4.5f && age<8.5f){
            center(88,name,selected);
            say(THE_NIGHT,age-4.5f);
        }
        if(age>8.5f)fade(int(32*curve(motion::darken,age-8.5f)));
    }
    if(state==Deal){
        int blank=game.count-game.live;
        rect(0,113,240,22,0);
        num(6,120,game.live,highContrast?white:red);
        word(game.live==1?LIVEROUND:LIVEROUNDS,20,119,cream,true);
        num(124,120,blank,highContrast?0x9cf3:blue);
        word(blank==1?BLANKROUND:BLANKROUNDS,138,119,cream,true);
        if(game.mode==Classic && !game.stage && !game.batch && age>1.4f)
            say(SHOTGUN_DESC,age-1.4f,5);
    }
    if(state==Loading && game.mode==Classic && game.batch<2)
        say(game.batch?SHELL_INSERT2:SHELL_INSERT1,age,106);
    if(state==Defib && (age<3 || age>=6)){
        float t=age>=6?age-3:age;
        int line=min(2,int(t/1.5f));
        say(FINAL_SHOW1+line,t-line*1.5f,102);
    }
    if(state==Supply){
        if(age<2.8f && game.mode==Classic && game.stage==1)say(game.batch?MORE_ITEMS:MORE_INTERESTING,age,5);
        rect(0,116,240,19,0);
        word(itemLabel(game.p[0].bag[supplySlot]),77,121,selected);keyHint(TAKE,4,159,121);
    }
    if(state==Bag || state==Steal){
        bool steal=state==Steal;
        Item it=game.p[steal?other:actor].bag[slot];
        rect(0,0,240,16,0);
        num(4,4,slot+1);text(12,4,"/8");
        word(itemLabel(it),120,4,selected);
        if(steal)num(221,4,max(0,int(timer)+1),red);
        else {
            char hint[]={keymap[prefs.keys[8]],0};
            text(225-(prefs.keys[8]==41?30:6),4,prefs.keys[8]==41?"ENTER":hint,cream);
            text(230,4,zoomItem?"-":"+",cream);
        }
        if(it)say(itemLabel(it,true),3,104);
        else word(EMPTY,120,120);
        return;
    }
    if(state==ShowItem){
        if(age<1.4f)word(itemLabel(shown),120,5,cream);
        if(shown==Beer || ((shown==Phone||shown==Glass) && !isDealer())){
            if(shown==Phone && game.infoIndex<0)word(NO_SIGNAL,120,119);
            else{
                if(shown==Phone){word(SHELL,53,119);num(92,119,game.infoIndex+1);}
                word(game.infoLive?LIVE:BLANK,shown==Phone?165:120,119,game.infoLive?red:blue);
            }
        }else if(shown==Pills || shown==Smoke)center(119,game.effect<0?"-1":game.effect==0?"0":game.effect==1?"+1":"+2");
    }
    if((prefs.hud || game.mode==Local) && (state==Human || state==Think || state==Pass))bars();
    if(state==Aim){
        rect(0,115,240,20,0);
        if(game.mode==Local){
            center(121,playerName(target),selected);
        }else{
            choose(SELF,59,121,target==actor);
            choose(DEALER,181,121,target!=actor);
        }
    }
    if(state==Human && !inspect && !inspectHealth){
        if(age<3 || prefs.hud){
            rect(0,119,240,16,0);
            keyHint(SHOTGUN,4,13,123);keyHint(ITEMS,7,151,123);
        }
        world::marker({-1.74f,.02f,-.04f},12,cream);
    }
    if(state==Raise && game.mode!=Local)word(target?DEALER:YOU,120,120,intensity(cream,32-int(32*curve(motion::targetOut,.2f-timer))));
    if(state==Result){
        if(liveShot && curve(motion::flash,age)>0)rect(0,0,240,135,target==0?red:paper);
        if(liveShot && target==0){
            int r=int(12*(1-curve(motion::blood,age)));
            rect(0,0,240,r,0x6000);rect(0,0,r,135,0x6000);rect(240-r,0,r,135,0x6000);
        }
        if(age<1.55f)word(cutShot?CUT:liveShot?LIVE:BLANK,120,120,liveShot?red:blue);
    }
    if(state==Think && prefs.hud)word(DEALERS_TURN,120,120);
    if(state==Pass){center(67,playerName(actor),selected,2);word(PASS_DEVICE,120,108);}
    if(state==RoundWon){word(ROUND_WON,120,80,selected);word(NEXT_ROUND,120,110);}
    if(state==LocalWin){center(75,playerName(game.next(0)),mint,2);word(MENU,120,114);}
    if(state==Lose){fade(8);word(NO_CHARGES,120,58);word(game.mode==Classic?RETRY:MENU,120,93,selected);}
    if(state==DoubleOffer){
        word(CASH,36,6);num(77,6,game.money,mint);
        rect(0,110,240,25,0);choose(CASH_OUT,60,117,!cursor);choose(DOUBLE_OR_NOTHING,179,117,cursor);
    }
    if(state==Case){
        if(caseBits!=3){
            center(104,caseBits==1?"     D":caseBits==2?"A     ":"A    D",selected);
            word(UNLOCK,120,118);
        }else keyHint(OPEN,4,82,117);
    }
    if(state==Payout){
        fade(5);word(FINAL_STATEMENT,120,5+int(2*curve(motion::shakeText,age,true)),cream);
        auto s=game.stats;
        int nums[]={s.shots,s.ejected,s.doors,s.smokes,s.beers*330,s.wins,game.money};
        for(int i=0;i<7;i++){
            word(SHOTS_FIRED+i,9,22+i*13,cream,true);
            num(165,22+i*13,nums[i],i==6?selected:white);
        }
        word(MENU,120,121);
    }
}
