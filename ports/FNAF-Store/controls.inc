bool available(int i){return (i!=2||user.stars>=1)&&(i!=3||user.stars>=2);}
void newGame(){
    user.night=1;save();stop();enter(Ad);
}
void waitFor(int n){stop();b.night=n;enter(Waiting);}
void controls(unsigned keys){
    if(!keys)return;
    int x=!!(keys&Right)-!!(keys&Left),y=!!(keys&Down)-!!(keys&Up),d=y?y:x;
    bool back=keys&Pause,ok=keys&Go,change=ok||(keys&Flip);
    if(keys&Sound){user.mute=!user.mute;save();}
    if((keys&Help)&&(page==Title||page==Office||page==Paused)){
        previous=page==Title?Title:Paused;pausedSel=page==Paused?sel:0;enter(Guide);return;
    }
    if(page!=Office&&page!=Scare&&(d||change))play(11,Fx,71);
    switch(page){
    case Warning:if(change||back)home();break;
    case Title:
        if(d){
            if(x)menu=menu<4?(menu>=2?5:4):(menu==4?0:1);
            else do{menu=(menu+y+6)%6;}while(!available(menu));
        }
        if(back)enter(Quit);
        else if(change){
            if(menu==0){if(user.night>1)enter(Confirm);else newGame();}
            if(menu==1)waitFor(user.night);
            if(menu==2)waitFor(6);
            if(menu==3)enter(Custom);
            if(menu==4)enter(Options);
            if(menu==5)enter(Unlocks);
        }break;
    case Confirm:case Quit:
        if(d)sel^=1;
        if(back||(change&&!sel))enter(Title);
        else if(change){if(page==Quit)exitRequested=true;else newGame();}
        break;
    case Ad:if(change)intro(1);else if(back)home();break;
    case Intro:case Waiting:if(change)beginShift(b.night);else if(back)home();break;
    case Options:
        if(back||(change&&sel==6)){save();enter(Title);break;}
        if(y)sel=(sel+7+y)%7;
        if(x)sel=sel==6?0:(sel+3)%6;
        if(change||keys&(LD|RD)){
            switch(sel){
            case 0:user.full=!user.full;break;
            case 1:user.perspective=!user.perspective;break;
            case 2:user.shake=!user.shake;b.shake=user.shake?180:0;break;
            case 3:user.language=(user.language+((keys&LD)?10:1))%11;break;
            case 4:user.subs=!user.subs;break;
            case 5:user.forced=!user.forced;break;
            }
        }break;
    case Unlocks:
        if(back||(change&&sel==8)){save();enter(Title);break;}
        if(keys&Season){user.halloween=!user.halloween;play(11);}
        if(x)sel=sel<5?(sel+5+x)%5:5+(sel-5+4+x)%4;
        if(y)sel=sel<5?5+min(sel,3):sel-5;
        if(change){
            play(47);
            if(sel==0)user.unlimited=user.fast=user.radar=!(user.unlimited&&user.fast&&user.radar);
            else if(sel<5)user.toys[sel-1]=!user.toys[sel-1];
            else if(sel==5)user.unlimited=!user.unlimited;
            else if(sel==6)user.fast=!user.fast;
            else if(sel==7)user.radar=!user.radar;
        }break;
    case Custom:
        if(back||(change&&sel==5)){save();enter(Title);break;}
        if(x)sel=sel<4?(sel+4+x)%4:9-sel;
        if(sel<4){
            int inc=!!(keys&RD)-!!(keys&LD)-y;
            if(inc)user.ai[sel]=clamp(user.ai[sel]+inc,0,20);
            if(change)sel=4;
        }else if(y)sel=0;
        else if(change){
            save();
            if(user.ai[0]==1&&user.ai[1]==9&&user.ai[2]==8&&user.ai[3]==7)attack(5);
            else waitFor(7);
        }break;
    case Office:
        if(back){enter(Paused);break;}
        if(b.black)break;
        if(keys&Mute){b.phone=false;play(-1,Phone);}
        if(keys&Flip){flip();break;}
        if(b.raised){
            if(d)camera((b.camera+11+d)%11);
            for(int i=0;i<11;i++)if(keys&(Num<<i))camera(i);
            if(keys&LD)camera((b.camera+10)%11);
            if(keys&RD)camera((b.camera+1)%11);
            if(ok)flip();
        }else{
            if(x)b.target=x>0?60:0;
            if(y)b.target=30;
            if(keys&(LL|LD))b.target=0;
            if(keys&(RL|RD))b.target=60;
            if(keys&LD)door(0);if(keys&RD)door(1);
            if(keys&LL)setLight(b.light==1?0:1);
            if(keys&RL)setLight(b.light==2?0:2);
            if(ok)play(36);
        }break;
    case Paused:
        if(d)sel=(sel+d+4)%4;
        if(back||(change&&!sel))enter(Office);
        else if(change){
            if(sel==1){previous=Paused;pausedSel=1;enter(Guide);}
            else if(sel==2){user.mute=!user.mute;save();}
            else home();
        }break;
    case Guide:if(back||change||(keys&Help))enter(previous,previous==Paused?pausedSel:0);break;
    case Static:if(change||back){stop();enter(GameOver);}break;
    case GameOver:case End:case Creepy:if(change||back)home();break;
    case Dawn:if(change&&age>=2600)age=6700;break;
    default:break;
    }
}
