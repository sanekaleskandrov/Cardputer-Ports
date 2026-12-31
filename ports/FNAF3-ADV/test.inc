const char* output;
void snap(const char* name){
    draw();char path[512];snprintf(path,sizeof path,"%s/%s.rgb",output,name);
    auto f=fopen(path,"wb");assert(f&&fwrite(screen,1,sizeof screen,f)==sizeof screen);fclose(f);
}
void press(unsigned key){tick(key,.05f);tick(0,.05f);}
void digit(int n){assert(typeKey(n?n:10));tick(0,.05f);}
void advance(float seconds){
    for(;seconds>.001f;seconds-=.1f)tick(0,min(seconds,.1f));
}
// Deterministic strategy using the same inputs as the keyboard. Give the
// test player knowledge of the enemy location, but no immunity or time skips.
void survival(){
    s.cheats=0;
    for(int n=2;n<=6;n++){
        int attempts=0;
        do{
            night=n;beginNight();
            for(int j=0;j<3601&&page==Night;j++){
                unsigned t=0;
                int p=g.pos;
                if(g.repair||g.sealing){}
                else if(g.stare>0&&g.phantom!=Freddy)t=onCam()?Map:Reset;
                else if(p>=11&&p<=15&&p!=g.seal){
                    if(g.view!=Vents)t=Use;
                    else if(g.duct!=p)number=p-10;
                    else t=Start;
                }else if(g.errors){
                    int target=(g.errors&4)?2:g.errors&1?0:1;
                    if(g.view!=Repair)t=Reset;
                    else if(menu!=target)t=Brake;
                    else t=Start;
                }else if(g.view!=Cams)t=g.view==Vents?Use:Map;
                else if(p<=10||p==16||p==19){
                    constexpr int prefer[]={0,1,5,4,2,8,7,8,9,10,9};
                    int goal=p==16?2:p==19?1:prefer[p];
                    if(g.room!=goal)number=goal%10;
                    else if(!g.charge)t=Action;
                }
                simulate(t,t,.1f);number=-1;
            }
            attempts++;
        }while(page!=Won&&attempts<20);
        printf("Night %d: attempts %d, time %d, result %d\n",n,attempts,int(g.time),page==Won);
        assert(page==Won);
    }
}
void captureNight(){
    s.calls=0;night=3;beginNight();g.pos=9;g.move=30;g.pan=0;
    for(int i=0;i<136;i++){
        unsigned key=i<16?Right:i==20||i==65?Map:i==36?Action:i==48?Use:i==54?Start:i==80?Reset:i==92?Start:0;
        if(i==32)typeKey(8);
        if(i==75)fault(1);
        tick(key,.08f);
        char name[24];snprintf(name,sizeof name,"night%03d",i);snap(name);
    }
}
void arcadeTest(){
    for(int i=0;i<6;i++){
        arcade(i,true);char name[]="game0";name[4]+=i;snap(name);
        tick(Gas,.09f);assert(m.y<665);advance(1.3f);assert(m.ground);
        if(i==3){
            assert(m.room==6);
            for(int j=0;j<2;j++){press(Gas);advance(1.2f);}
            assert(m.room==0);
        }
        if(i==4)for(int k=0;k<4;k++)press(Action);
        if(i<3){
            for(auto& q:pickups)if(q[0]==i){
                m.x=q[1];m.y=q[2]+53;m.vy=0;m.kid=2840;age=0;tick(0,.01f);
            }
            assert(m.bits==(i==0?127:i==1?15:255));
        }
        m.x=i==0?55:i==2||i==4?1100:2930;m.y=i==0?295:668;
        tick(0,.01f);assert(m.end>0&&m.goal==1<<i);
        press(Start);assert(page==ArcadeList);
    }
    night=2;beginNight();press(Map);digit(8);press(Collect);press(Collect);
    assert(page==Arcade&&m.id==0);press(Pause);
    press(Map);digit(7);press(Collect);for(int i:{1,3,2,4})digit(i);
    assert(page==Arcade&&m.id==1);press(Pause);
    night=3;beginNight();press(Map);for(int i:{3,2,4,6}){digit(i);press(Collect);}
    assert(page==Arcade&&m.id==2);press(Pause);
    night=4;beginNight();for(int i:{3,9,5,2,4,8})digit(i);
    assert(page==Arcade&&m.id==3);press(Pause);
    night=5;beginNight();press(Collect);assert(page==Arcade&&m.id==4);press(Pause);
    press(Map);digit(3);press(Collect);press(Collect);assert(page==Arcade&&m.id==5);
    s.secrets=31;for(int k=0;k<70;k++)tick(Right,.1f);
    assert(s.secrets==63);press(Pause);
    printf("PASS: 6 arcade entries, goals, Happiest Day flag\n");
}
int main(int argc,char** argv){
    assert(argc==2);output=argv[1];
    tick(0,.01f);assert(art&&pics[3199].off&&clips[76].size&&!badSave);
    press(Start);snap("title");press(Start);assert(page==Ad);snap("ad");
    press(Start);snap("ready");press(Start);assert(page==Night&&night==1);
    advance(6.f);assert(caption.start>0);snap("call");press(TimeKey);assert(!channels[1].size);
    snap("office");press(PrevWeapon);snap("left");press(Action);snap("right");
    press(Pause);float tm=g.time;advance(.4f);assert(g.time==tm);press(Pause);
    while(page==Night)simulate(0,0,.2f);
    assert(page==Won&&s.night==2);age=2;snap("six");press(Start);snap("follow");
    assert(page==Follow);
    for(unsigned key:{Brake,Brake,Right,Gas,Gas}){
        int old=m.step;
        if(key==Right)while(m.y<55)tick(Brake,.08f);
        if(key==Gas)while(m.x<100)tick(Right,.08f);
        for(int i=0;i<35&&m.step==old;i++)tick(key,.08f);
        assert(m.step==old+1);
    }
    advance(2.5f);assert(page==Ready&&night==2);press(Start);
    for(int i=0;i<2;i++){
        s.en=i;
        for(int id:phone){speak(id);assert(captions.size&&channels[1].size);subtitles();assert(caption.end>0);}
    }
    s.en=0;speak(-1);press(Map);g.move=50;g.pos=9;advance(.3f);
    assert(g.view==Cams);snap("cam9");press(CameraKey);assert(g.hideMap);press(CameraKey);
    digit(8);press(Action);assert(g.pos==8&&g.charge>0);
    press(Use);advance(.35f);snap("vents");press(Action);advance(3.2f);assert(g.seal==11);
    for(int i=11;i<=15;i++){
        g.seal=i;g.pos=i;springStep();assert(g.pos<11);
        g.seal=0;g.pos=i;springStep();assert(g.pos>=16);
    }
    g.pos=12;g.seal=11;digit(2);advance(.3f);snap("shaft");
    press(Use);assert(g.view==Cams);
    for(int i=1;i<=10;i++){digit(i%10);g.pos=i;assert(g.room==i);advance(.3f);
        char buf[20];snprintf(buf,sizeof buf,"room%d",i);snap(buf);}
    fault(1);fault(2);fault(4);press(Reset);assert(g.view==Repair);advance(.4f);snap("repair");
    press(Brake);press(Brake);press(Brake);press(Start);advance(13.4f);
    assert(!g.errors&&!g.repair);printf("PASS: full night 1, Follow Me, calls, 15 cams, lure, 5 sealed/open vent pairs, reboot\n");
    for(int id=BB;id<=Foxy;id++){
        night=5;beginNight();ghost(id);g.move=60;g.pan=id==Foxy?0:100;
        if(id<=Puppet){g.view=Cams;g.room=g.triggerCam;}
        advance(.4f);
        char buf[]="phantom0";buf[7]+=id;snap(buf);
        for(int i=0;i<50&&g.phantom;i++)tick(0,.1f);
        if(id==Puppet)assert(g.puppet>0);
        else if(id==Mangle)assert(g.errors&1);
        else{assert(page==Scare);advance(1.3f);assert(page==Night&&g.errors&4);}
    }
    night=5;beginNight();ghost(BB);g.room=g.triggerCam;g.view=Cams;
    advance(.3f);press(Left);assert(!g.phantom&&!g.errors);
    for(int id=0;id<7;id++){
        attack(id,true);age=.72f*scareLength();char name[]="scare0";name[5]+=id;snap(name);
        for(int k=0;k<counts[id];k++)assert(pics[1500+50*id+k].off);
    }
    night=6;beginNight();
    for(int i=0;i<3600&&page==Night;i++)simulate(0,0,.1f);
    assert(page==Scare&&variant<3);advance(2);assert(page==Lost);snap("lost");
    press(Start);press(Start);assert(page==Night&&night==6);
    printf("PASS: phantom triggers and evasion, unattended night 6 lost, retry\n");
    survival();
    arcadeTest();
    night=5;beginNight();g.time=359.98f;tick(0,.1f);assert(page==Won&&(s.stars&3)==3);
    advance(.7f);press(Start);press(Pause);assert(page==Ending);snap("good");
    s.secrets=0;snap("bad");night=6;beginNight();g.time=359.98f;tick(0,.1f);assert(s.stars&4);
    advance(.7f);press(Start);assert(page==Fire);snap("fire");
    s.night=4;save();s.night=5;save();restore();assert(s.night==5);mock[s.seq&1][8]^=1;restore();assert(s.night==4);
    title(3);press(Start);snap("extras");press(Start);snap("gallery");press(Pause);press(Pause);
    press(Brake);press(Start);assert(page==Options);snap("options");press(Right);press(Pause);assert(s.en);snap("english");
    s.en=0;captureNight();
    printf("PASS: endings, backup slot recovery, RU/EN, captures\n");
}
