// The PC converter resolves labels and nested case lists. Only the instruction
// under the cursor and the small stack of cross-script returns live in RAM.
struct Instruction {u16 op,next,a,b,c,d,e,f;};
struct Event {
    int pc,stack[12],depth,root,last,pic,pose,music,line,choices[6],count,wait,item;
    int hand,frames,zoom,pan,oldZoom,oldPan;
    float moveTime;
    State after;
} ev;
int endingID;
bool replay;
Instruction fetch(int pc){
    Instruction ins{};
    if(!readAt(scripts,pc*sizeof ins,&ins,sizeof ins))fault=true;
    return ins;
}
bool test(const Instruction& n){
    using namespace Test;
    int v=n.c,value=0;bool numeric=false;
    switch(n.b){
    case ResultIndex:value=ev.last;numeric=true;break;
    case GameLevel:value=p.zone+1;numeric=true;break;
    case CurrentPhase:value=fam*3/max(1,goal);numeric=true;break;
    case CurrentTurn:value=turn;numeric=true;break;
    case RemainLife:value=p.lives;numeric=true;break;
    case ChallengeBGMLevel:value=p.atmosphere+1;numeric=true;break;
    case FamTableLevel:value=table()+1;numeric=true;break;
    case FamAlcoholPercent:value=fam*100/max(1,goal);numeric=true;break;
    case ArgInt:value=n.f?p.rank[lastTrick]:proposal[0];numeric=true;break;
    case ChallengeMode:value=challenge();break;
    case ChallengeCanAdvance5:value=p.coins>=400&&p.round+5<99;break;
    case ChallengeCanAdvance10:value=p.coins>=800&&p.round+10<99;break;
    case BarDrinkUsed:value=p.drink;break;
    case EndingAchieved:value=p.endings&(1<<max(0,v-1));break;
    case EndingReachedThisRun:value=p.runEndings&(1<<max(0,v-1));break;
    case HasKey:value=p.keys&(1<<v);break;
    case EverAcquiredKey:value=p.everKeys&(1<<v);break;
    case FamInRoom:case FamRetreatOnWin:value=p.overkill;break;
    case FamOverkill:value=p.overkill;break;
    case FamRoomMorningTalk:value=p.morning;break;
    case TipAcquired:value=p.memos&(1<<v);break;
    case HasEscapeSpecialSoul:value=has(p.found,32);break;
    case OneNightEnding:value=p.nightCount>0;break;
    case LoseSearch:value=p.room==1;break;
    case RabbitHasMemo:value=!(p.memos&4);break;
    case KeyItemsReturnOnWin:value=p.zone==2&&p.round==3;break;
    case KeyItemSpitOnWin:value=p.zone==2&&p.fragment&&!(p.keys&4);break;
    case AdvanceConditionMetOnWin:value=p.round>=(challenge()?99:3);break;
    case LevelAdvanced:value=p.advanced;break;
    case SoulEnduresRecall:value=(p.keys&7)==7;break;
    case SeenFirstPlayHelp:value=p.wins||p.losses;break;
    case AfterRetry:value=p.retry;break;
    case TripDeath:value=p.trip;break;
    case CanResumeSearch:value=p.active;break;
    }
    bool yes=numeric?(n.e==1?value>=v:n.e==2?value<=v:value==v):bool(value);
    return yes!=bool(n.d);
}
void finishStory(int id){
    endingID=id;replay=false;
    p.endings|=1u<<id;p.runEndings|=1u<<id;if(id<10)trophy(id+5);
    if(id==3)trophy(33);
    if(id==9)trophy(24);
    if(id==10)trophy(34);
    if(id==10||id==9||id==8||id==0)p.active=0;
    persist();enter(Ending);speak(endingVoices[id]);
}
void endEvent(){
    voice={};
    if(ev.after==Deal){nextBattle();return;}
    if(ev.after==Ending){finishStory(0);return;}
    if(ev.after==Explore){
        if(ev.root==CS_Search_FamRoomDoor&&ev.last==1){run(CS_Serach_ConfirmFinishSearch,Explore);return;}
        explore(p.room,false);return;
    }
    enter(ev.after);
}
void stepEvent(bool fast=false){
    if(ev.frames>1)ev.hand=ev.frames=0;
    ev.oldZoom=ev.zoom;ev.oldPan=ev.pan;
    ev.line=ev.wait=ev.count=ev.item=0;menu=scroll=0;age=0;voice={};
    for(int count=0;count<1500&&!fault;count++){
        if(!ev.pc){
            if(ev.depth){ev.pc=ev.stack[--ev.depth];continue;}
            endEvent();return;
        }
        auto n=fetch(ev.pc);ev.pc=n.next;
        switch(n.op){
        case Op::Call:
            if(ev.depth>=12||n.a>=Script::Count){fault=true;return;}
            ev.stack[ev.depth++]=ev.pc;ev.pc=entryPoint[n.a];break;
        case Op::Jump:break;
        case Op::Branch:if(!test(n))ev.pc=n.a;break;
        case Op::Random:{
            int roll=randomN(n.b);
            for(int j=0;j<n.a;j++){auto alt=fetch(n.next+j);if((roll-=alt.op)<0){ev.pc=alt.next;break;}}
            break;
        }
        case Op::Say:case Op::Item:case Op::Belt:
            if(!fast){ev.line=n.a;ev.item=n.c;speak(n.b);return;}break;
        case Op::Choice:{
            int choices[]={n.a,n.b,n.c,n.d,n.e,n.f};
            for(int i:choices)if(i)ev.choices[ev.count++]=i;
            return;
        }
        case Op::Glass:if(n.a){ev.choices[0]=EVE_240_CHOICE_CLOSE;ev.choices[1]=EVE_240_CHOICE_CONTINUE;ev.count=2;ev.wait=3;return;}
            if(!fast){ev.wait=2;return;}break;
        case Op::Picture:case Op::Film:ev.pic=n.a?int(n.a)-1:-2;break;
        case Op::Pose:if(n.a){ev.pose=n.a-1;if(ev.pic==-2)ev.pic=-1;}break;
        case Op::Hands:
            if(!fast){
                ev.hand=n.a;ev.frames=n.b;
                if(n.b>1){ev.wait=5;return;}
            }break;
        case Op::Camera:
            ev.moveTime=.01f*n.a;ev.zoom=clamp((int(n.b)-512)/3,0,40);
            ev.pan=clamp((int(n.c)-512)/4,-16,16);break;
        case Op::Clear:ev.pic=-1;break;
        case Op::Music:ev.music=n.a;break;
        case Op::FX:if(!fast)effect(n.a-1);break;
        case Op::Stairs:case Op::WaitFilm:if(!fast){ev.wait=4;return;}break;
        case Op::Pause:if(!fast){ev.wait=1;return;}break;
        case Op::Final:finishStory(n.a);return;
        case Op::Drink:p.drink=1;break;
        case Op::Duel:nextBattle();return;
        case Op::Room:p.overkill=n.a;break;
        case Op::Achievement:trophy(n.a);break;
        case Op::Memo:p.memos|=1u<<n.a;break;
        case Op::Painting:p.paintings=max(int(p.paintings),int(n.a));break;
        case Op::Documents:p.memos|=1u<<12;break;
        case Op::Morning:p.morning=0;break;
        case Op::EnterRoom:
            p.room=n.a?2:0;
            if(n.a){
                p.nightCount++;p.morning=p.nightSeen=1;p.memos|=0xe000;trophy(27);
                if(p.rabbit!=255)p.rabbit=6;
            }else if(p.rabbit==6)p.rabbit=7;
            break;
        case Op::Rabbit:p.memos|=4;if(!fast){ev.line=SYS_MEMO_020_TEXT;return;}break;
        case Op::Roll:if(!fast){inCredits=true;enter(Credits);return;}break;
        case Op::Atmosphere:p.atmosphere=clamp(int(n.a)-1,0,4);break;
        case Op::Advance:
            if(!n.a)p.advanced=1;
            else if(challenge()&&p.coins>=80u*n.a&&p.round+n.a<99){p.coins-=80*n.a;p.round+=n.a;}
            break;
        default:fault=true;return;
        }
    }
    fault=true;
}
void run(int id,State after){
    enter(Chapter);ev={};ev.root=id;ev.after=after;ev.pc=entryPoint[id];ev.pic=-1;
    ev.pose=Img::movie_t_fam_standby_a_typea_02;ev.music=musicTable[p.zone][0];
    if(id==CS_EVENT_000_00){ev.line=SYS_NEWGAME_000;ev.pic=-2;speak(Snd::sys_newgame_000+1);}
    else stepEvent();
}
void eventInput(int d,bool ok,bool skip){
    if(ev.count){
        menu=(menu+d+ev.count)%ev.count;
        if(!ok)return;
        ev.last=ev.wait==3?30+10*menu:menu+1;
        if(ev.choices[menu]==SYS_05BTN_CHO_020)p.drink=1;
        stepEvent();return;
    }
    if(skip&&ev.root==CS_EVENT_000_00){trophy(1);nextBattle();return;}
    if(ok&&ev.line){
        if(p.opt.speed<3&&age*(20<<p.opt.speed)<strlen(word(ev.line))){age=30;return;}
        if(wrap(word(ev.line),0,0)>scroll+7){scroll+=7;return;}
    }
    if(ev.wait==4&&ev.pic>=0&&age*art[ev.pic].fps>=art[ev.pic].frames)ok=true;
    if(ev.wait==5&&age*24>=ev.frames)ok=true;
    if(ok||skip){if(ev.wait==4)ev.pic=-1;stepEvent(skip);}
}
void paintEvent(){
    if(ev.pic==-1){
        float t=ev.moveTime>0?min(1.f,age/ev.moveTime):1;
        t=t*t*(3-2*t);
        bar(ev.pose,age,0,ev.wait==2||ev.wait==3?0:int(ev.oldZoom+t*(ev.zoom-ev.oldZoom)),int(ev.oldPan+t*(ev.pan-ev.oldPan)));
        if(ev.hand)playerHand(ev.hand==1?Stage::cheer:Stage::drink,ev.frames==1?0:age);
    }
    else{fill(0,0,W,H,night);if(ev.pic>=0)film(ev.pic,age,ev.wait!=4);}
    if(ev.count){
        if(ev.wait==3){
            for(int i=0;i<2;i++){
                int x=78+i*84;shot(x,108,i==menu,age);
                auto s=word(ev.choices[i]);int cx=i?183:57;
                center(84,s,ink,cx+1);center(83,s,i==menu?rose:bright,cx);
            }
        }else for(int i=0;i<ev.count;i++)button(120,123-(ev.count-1-i)*15,220,word(ev.choices[i]),i==menu);
    }else if(ev.item){
        box(7,19,226,98);sprite(Img::key_silver+(ev.line-SYS_00KEY_01_00)/2,120,37);
        label(word(ev.line),55,120,35,rose);wrap(word(ev.item),73,4);
    }else if(ev.line)say(ev.line);
    else if(ev.wait==2){shot(120,108,true,age);center(125,tr("ENTER / ВЗЯТЬ РЮМКУ","ENTER / TAKE GLASS"),rose);}
    else if(ev.wait==5)return;
    else{box(175,117,60,15);text(181,121,"ENTER  >",rose);}
}
