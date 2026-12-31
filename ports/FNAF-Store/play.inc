// Ten millisecond simulation clock, independent of SD and display throughput.
enum Room {Stage,Dining,Cove,West,WestCorner,Closet,East,EastCorner,Backstage,Kitchen,Restrooms,
           LeftDoor,RightDoor,LeftIn,RightIn,FreddyIn};
void intro(int n){
    b=Shift{};b.night=n;stop();play(11);enter(Intro);
}
void beginShift(int n){
    stop();enter(Office);b=Shift{};b.night=n;b.power=999;b.pan=b.target=30;
    for(int i=0;i<4;i++)b.ai[i]=n==7?user.ai[i]:levels[n-1][i];
    b.roll=randomN(100);b.phone=n<=5;
    play(2,Bed,55,true);play(0,Ambient,36,true);
    if(b.phone)play(40+n,Phone,144);
}
void attack(int id){
    stop();attacker=id;enter(Scare);play(id==5?46:15,Surprise,141);
}
void win(){
    stop();enter(Dawn);play(32,Bed,145);
    if(b.night<5)user.night=b.night+1;
    else{
        user.night=5;
        if(b.night<7||*min_element(user.ai,user.ai+4)==20)user.stars=max(user.stars,b.night-4);
    }
    save();
}
void setLight(int light){
    if(light&&b.room[light]==LeftIn+light-1){play(4);return;}
    b.light=light;play(light?1:-1,Motor,75,true);
    if(light&&b.room[light]==LeftDoor+light-1&&!b.seen[light-1]){
        b.seen[light-1]=true;b.shake=220;play(31,Surprise,140);
    }
}
void door(int s){
    if(b.room[s+1]==LeftIn+s){play(4);return;}
    b.closed[s]=!b.closed[s];b.shake=90;play(3,Fx,105);
}
void camera(int k){
    b.camera=k;b.glitchTime=170;b.viewAge=0;b.roll=randomN(100);
    play(11);if(k==West&&b.fox==3){b.fox=4;b.foxDelay=1690;play(10,Steps,140);}
    if(k==WestCorner&&b.gold==-1){b.gold=-2;play(38,Surprise,80);}
}
void flip(){
    b.raised=!b.raised;setLight(0);
    if(b.raised){
        if(b.gold>0)b.gold=0;
        play(5,Fx,98);b.cool=1000+randomN(16000);
    }else{
        play(-1,Noise);play(7,Fx,125);
        if(b.gold==-2)b.gold=4500;
    }
}
int usage(){return 1+b.closed[0]+b.closed[1]+(b.light!=0)+b.raised;}
void moveTo(int who,int room){
    int was=b.room[who];b.room[who]=room;
    if(b.raised&&(was==b.camera||room==b.camera)){
        b.glitchTime=550+randomN(600);int n=randomN(4);play(n?11+n:8,Noise,83);
    }
    if(who){
        b.seen[who-1]=false;
        if(room==LeftIn||room==RightIn){
            if(b.light==who)setLight(0);
            play(22+randomN(4),Steps,64);
        }else play(9,Steps,room>=LeftDoor?104:48);
    }else{
        play(56+randomN(3),Steps,89);play(55,Run,29);
        if(room==FreddyIn)play(59,Ambient,58);
        else if(room==Kitchen)play(30,Ambient,47);
        else if(was==Kitchen)play(0,Ambient,36,true);
    }
}
void wander(int who){
    int room=b.room[who];
    if(room>=LeftIn)return;
    // Branches are compiled from the Clickteam overlap tests and position actions.
    int first=who==1?0:who==2?14:27,last=who==1?14:who==2?27:34;
    for(int i=first;i<last;i++)if(exits[i][0]==room){
        int branch=0;
        if(i+1<last&&exits[i+1][0]==room){
            if(room==LeftDoor||room==RightDoor)branch=b.closed[room-LeftDoor];
            else if(!who)branch=b.closed[1];
            else branch=randomN(2);
        }
        moveTo(who,exits[i+branch][1]);return;
    }
}
void blackout(){
    stop();play(26);play(28,Bed,53,true);
    b.black=1;b.blackTime=0;b.closed[0]=b.closed[1]=b.raised=b.phone=false;
    b.light=b.gold=b.power=b.flip=0;b.target=0;
}
void nightStep(){
    int t=b.elapsed+=10;
    int hour=t/(user.fast?45000:90000);
    if(hour==6){win();return;}
    if(hour!=b.hour){
        b.hour=hour;
        if(hour>=2&&hour<=4)b.ai[1]++;
        if(hour==3||hour==4){b.ai[2]++;b.ai[3]++;}
    }
    auto dec=[](int& n){if(n>0)n-=10;};
    dec(b.shake);dec(b.glitchTime);dec(b.cool);dec(b.hallucination);
    if(b.pan!=b.target)b.pan+=b.pan<b.target?1:-1;
    if(t%40==0)for(int i=0;i<2;i++)b.gate[i]=clamp(b.gate[i]+(b.closed[i]?1:-1),0,15);
    if(b.black){
        int a=b.blackTime+=10;
        if(a>=20000||(a%(b.black==3?2000:5000)==0&&!randomN(5))){
            b.blackTime=0;
            if(++b.black==2)play(30,Steps,116);
            else if(b.black==3){stop();play(9,Steps,36);}
            else attack(4);
        }
        return;
    }
    if(t==1000)play(37,Eerie,20,true);
    if(t==1500)play(40,Robot,3,true);
    if(!user.unlimited){
        if(t%1000==0)b.power-=usage();
        if(b.night>=2&&t%(max(3,8-b.night)*1000)==0)b.power--;
        if(b.power<=0){blackout();return;}
    }else b.power=1000;
    if(t%40==0){
        int prev=b.flip;b.flip=clamp(b.flip+(b.raised?1:-1),0,11);
        if(prev!=11&&b.flip==11){camera(b.camera);play(6,Noise,42,true);}
        if(b.flip==11)b.viewAge+=40;
    }
    if(b.raised&&b.glitchTime==0&&voices[Noise].id<0)play(6,Noise,42,true);
    if(b.phone&&voices[Phone].id<0)b.phone=false;
    if(b.gold>0&&(b.gold-=10)==0){attack(5);return;}
    if(t%1000==0){
        if(!randomN(100000)&&!b.gold)b.gold=-1;
        if(!randomN(1000))b.hallucination=400;
        if(b.room[0]==FreddyIn&&!b.raised&&!randomN(4)){attack(0);return;}
    }
    if(t%4000==0){
        if(b.room[2]==Kitchen&&!randomN(2))play(16+randomN(4),Steps,b.raised&&b.camera==Kitchen?112:38);
        if(!b.fox&&!randomN(30))play(21,Surprise,56);
    }
    if(t%5000==0&&!randomN(30))play(29,Surprise,40);
    if(t%10000==0&&!randomN(50))play(39,Surprise,29);
    for(int i=0;i<4;i++){
        if(t%moveMs[i]||randomN(20)>=b.ai[i])continue;
        if(!i){
            if(!b.raised&&!b.freddyDelay&&b.room[0]!=FreddyIn)b.freddyDelay=max(10,10000-500*b.ai[0]);
        }else if(i==3){
            if(!b.raised&&!b.cool&&b.fox<3&&++b.fox==3)b.foxDelay=25000;
        }else wander(i);
    }
    if(b.freddyDelay){
        int r=b.room[0];
        if(b.raised&&b.camera==r)b.freddyDelay=max(10,10000-500*b.ai[0]);
        else if(b.freddyDelay>10)b.freddyDelay-=10;
        else if(r==EastCorner?(b.raised&&b.camera!=EastCorner):!b.raised){
            if(r!=Stage||(b.room[1]!=Stage&&b.room[2]!=Stage))wander(0);
            b.freddyDelay=0;
        }
    }
    if(b.fox>=3&&(b.foxDelay-=10)<=0){
        if(b.raised)flip();
        if(!b.closed[0]){attack(3);return;}
        play(27,Steps,124);b.power-=10;b.fox=randomN(2);b.shake=400;
    }
    if(b.room[1]==LeftIn||b.room[2]==RightIn){
        if(b.flip==11&&!b.breach)b.breach=1;
        if(b.breach){
            if(++b.breach>=3000&&b.raised)flip();
            if(!b.flip&&!b.raised){attack(b.room[1]==LeftIn?1:2);return;}
        }
    }
}
void step(){
    switch(page){
    case Warning:if(age>=3600)home();break;
    case Ad:if(age>=(user.forced?23000:7000))intro(1);break;
    case Intro:if(age>=3300)beginShift(b.night);break;
    case Office:nightStep();break;
    case Scare:
        if(attacker==5&&age>=1000){home();break;}
        if(age>=(attacker==4?1750:attacker==5?1050:1120)){
            stop();enter(Static);play(20,Bed,86);
        }break;
    case Static:if(age>=10000){stop();enter(GameOver);}break;
    case GameOver:if(age>=10000){if(!randomN(10000))enter(Creepy);else home();}break;
    case Dawn:
        if(age==2450)play(33,Fx,138);
        if(age>=6700){
            if(b.night<5)intro(b.night+1);
            else{stop();play(30,Bed,116);enter(End);}
        }break;
    case End:if(age>=24000)home();break;
    case Creepy:if(age>=10000)home();break;
    case Waiting:if(age>=660)intro(b.night);break;
    default:break;
    }
}
