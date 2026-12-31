enum Panel{Office,Cams,Vents,Repair};
enum Hazard{None,BB,Chica,Mangle,Puppet,Freddy,Foxy};
struct Shift{
    Panel view;
    int room,duct,pos,seal,sealing,repair,errors,uses,phantom,triggerCam,code,cakes,decoy;
    float time,pan,flip,noise,charge,sealTime,remaining,total,vent,video,blackout,
          move,walk,stare,nextGhost,puppet,garble,alarm,flash,run,danger,secretTap;
    bool alt,hideMap;
}g;
bool showcase;
constexpr int phone[]={31,37,33,34,35,36};
int hourLength(){return hourSec[(night==1?0:2)+(s.cheats&1)];}
int cam(){return g.view==Vents?g.duct:g.room;}
bool onCam(){return g.view==Cams||g.view==Vents;}
void beginNight(){
    g={};g.room=9;g.duct=11;g.pan=99;g.nextGhost=19;g.move=11;
    g.pos=night==1?0:7+roll(4);showcase=false;
    enter(Night);music(66,67);if(s.calls)speak(phone[night-1]);
}
void sunrise(){
    if(night<5)s.night=night+1;
    if(night==5){s.stars|=1;if(s.secrets&32)s.stars|=2;}
    if(night==6){s.stars|=4;if(s.cheats==4)s.stars|=8;}
    save();audioOff();enter(Won);play(19);
}
void attack(int id,bool demo=false){
    showcase=demo;variant=id;
    if(!demo&&id<3)audioOff();
    play(73);enter(Scare);
}
void fault(int bit){
    if((s.cheats&8)||g.errors&bit)return;
    g.errors|=bit;play(4);
    if(bit==4)g.alarm=0;
}
void reboot(int item){
    g.repair=item+1;g.remaining=g.total=item==3?13.f:6.5f;
    play(71);
}
void repaired(){
    int mask=g.repair==4?7:1<<(g.repair-1);
    g.errors&=~mask;
    if(mask&1){g.uses=0;g.charge=0;}
    if(mask&2)g.video=0;
    if(mask&4)g.vent=g.alarm=g.blackout=0;
    g.repair=0;play(5);
}
void panel(Panel p){
    if(p==g.view)p=Office;
    if(p==Office||g.view==Office)g.flip=.24f;
    if(p!=Vents)g.sealing=0;
    if(p==Repair)menu=0;
    g.view=p;g.noise=.14f;
    play(p==Office?70:p==Repair?71:69);
}
void switchRoom(int n){
    if(n==cam())return;
    if(g.view==Vents)g.duct=n;else g.room=n;
    g.noise=.14f;play(74);g.secretTap=0;
}
void lure(){
    if(g.charge>0||g.errors&1)return;
    g.charge=10.5f;
    for(unsigned i=0;i<sizeof(lures)/sizeof(*lures);i+=2){
        if(g.pos==lures[i]&&g.room==lures[i+1]){
            g.pos=g.room;g.move=10+roll(5);g.noise=.5f;g.danger=0;break;
        }
    }
    g.uses+=night;
    if(g.uses>=10)fault(1);
    play(roll(2)?21:23+roll(2));
}
void springStep(){
    int p=g.pos;
    if(!p)return;
    if(p>=11&&p<=15){
        g.pos=ventOut[2*(p-11)+(g.seal!=p)];
        play(g.seal==p?8:11);
    }else if(p==16){g.pos=17;g.run=.8f;play(22);}
    else if(p==17)g.pos=18;
    else if(p==18)g.pos=roll(4)?19:1;
    else if(p==1)g.pos=19;
    else if(p>=19){
        if(g.view!=Office||g.blackout>0||g.pan<45||g.danger>12)attack(p==20?1:g.pan<40?2:0);
    }else{
        int next[5],n=0;
        for(unsigned i=0;i<sizeof(routes)/sizeof(*routes);i+=2)
            if(routes[i]==p)next[n++]=routes[i+1];
        if(n){
            int j=roll(n);
            if(!j&&n>1&&roll(10)<night)j=1+roll(n-1);
            g.pos=next[j];play(g.pos>=11&&g.pos<=15?7+roll(3):53+roll(6));
        }
    }
    if(p!=g.pos){g.alt=roll(2);g.danger=0;if(onCam()&&(cam()==p||cam()==g.pos))g.noise=.66f;}
}
void ghost(int id){
    g.phantom=id;g.stare=0;g.walk=0;
    g.triggerCam=id==BB?(roll(2)?7:9+roll(2)):id==Chica?7:id==Puppet?8:4;
}
void banish(){
    g.phantom=None;g.stare=0;g.nextGhost=17+roll(20)-night;
}
void haunt(float dt){
    if(night<2)return;
    if(!g.phantom){
        if((g.nextGhost-=dt)<=0){
            const int choices[]={BB,Mangle,Freddy,Chica,Foxy,Puppet};
            ghost(choices[roll(night==2?2:night==3?5:6)]);
        }
        return;
    }
    int id=g.phantom;
    g.walk+=dt;
    bool watching=g.view==Cams&&g.room==g.triggerCam&&!(g.errors&2);
    if(id==Freddy)watching=g.view==Office&&g.pan>44;
    if(id==Foxy)watching=g.view==Office&&g.pan<52;
    if(!watching){
        if(g.stare>0||g.walk>(id==Freddy?8:28))banish();
        return;
    }
    g.stare+=dt;
    if(g.stare<(id==Freddy?3.6f:id==Foxy?.68f:1.55f-night*.10f))return;
    banish();g.view=Office;g.flip=0;
    if(id==Mangle){g.garble=6;fault(1);play(1);}
    else if(id==Puppet){g.puppet=14;play(2);}
    else attack(id==BB?4:id==Chica?5:id==Foxy?6:3);
}
void arcade(int,bool);
bool secret(unsigned t){
    if(night==4&&g.view==Office&&number>=0){
        g.code=(g.code*10+number)%1000000;play(74);
        if(g.code==395248){g.code=0;arcade(3,false);return true;}
    }
    if(!(t&Collect))return false;
    if(night==5&&g.view==Office){arcade(4,false);return true;}
    if(g.view!=Cams||g.errors&2)return false;
    if(g.room==8||g.room==3){
        if(g.secretTap>0){g.secretTap=0;arcade(g.room==8?0:5,false);return true;}
        g.secretTap=.65f;play(74);
    }
    if(night==3&&(g.room==2||g.room==3||g.room==4||g.room==6)){
        g.cakes|=1<<g.room;play(42);
        if(g.cakes==92){arcade(2,false);return true;}
    }
    if(night==2&&g.room==7){g.code=-1;play(74);say("1  2 / 3  4");}
    return false;
}
void controls(unsigned t,unsigned keys,float dt){
    if(t&TimeKey)speak(-1);
    if(g.repair||g.puppet>0)return;
    if(secret(t))return;
    if(t&CameraKey&&onCam())g.hideMap=!g.hideMap;
    else if(t&(Map|Hand))panel(onCam()?Office:Cams);
    else if(t&Reset)panel(Repair);
    else if(t&Use)panel(g.view==Vents?Cams:Vents);
    else if(g.view==Office){
        g.pan=clamp(g.pan+dt*200*((!!(keys&Right))-(!!(keys&Left))),0.f,156.f);
        if(t&PrevWeapon)g.pan=0;
        if(t&Action)g.pan=156;
        if(t&Start)panel(g.pan<65?Repair:Cams);
    }else if(g.view==Repair){
        navigate(t,5);
        if(confirm(t)){if(menu==4)panel(Office);else reboot(menu);}
    }else{
        bool ducts=g.view==Vents;
        int first=ducts?11:1,count=ducts?5:10;
        if(g.sealing)return;
        if(g.code<0&&number>=0){
            g.code=g.code==-1?-10-number:g.code*10-number;
            if(g.code==-11324){g.code=0;arcade(1,false);}
            else if(g.code<=-10000)g.code=0;
            play(74);return;
        }
        int step=!!(t&(Right|Brake|NextWeapon))-!!(t&(Left|Gas|PrevWeapon));
        if(step)switchRoom(first+wrap(cam()-first+step,count));
        if(number>=0&&(!ducts||(number>=1&&number<=5)))switchRoom(ducts?10+number:number?number:10);
        if(confirm(t)&&!ducts)lure();
        else if(confirm(t)&&ducts&&g.duct!=g.seal){g.sealing=g.duct;g.sealTime=3;play(72);}
    }
}
void simulate(unsigned t,unsigned keys,float dt){
    if(t&Pause){selected=menu;enter(Paused);return;}
    controls(t,keys,dt);if(page!=Night)return;
    g.time+=dt;
    if(g.time>=6*hourLength()){sunrise();return;}
    for(float* v:{&g.charge,&g.puppet,&g.garble,&g.noise,&g.flip,&g.run,&g.flash,&g.blackout,&g.secretTap})*v=max(0.f,*v-dt);
    if(g.repair&&(g.remaining-=dt)<=0)repaired();
    if(g.sealing&&(g.sealTime-=dt)<=0){g.seal=g.sealing;g.sealing=0;play(5);}
    if(onCam()&&(g.video+=dt)>=13*((10+night-1)/night))fault(2);
    if(night>1&&(g.vent+=dt)>10*ventSec[night-2])fault(4);
    if(g.errors&4){
        float old=g.alarm;g.alarm+=dt;
        if(int(old/6)!=int(g.alarm/6)){g.blackout=1.5f;g.decoy=1+roll(10);play(0);}
        if(int(old/2)!=int(g.alarm/2)&&!g.repair)play(76);
    }
    if(g.pos>=19)g.danger+=dt;
    if(night>1&&(g.move-=dt)<=0){
        springStep();
        g.move=(11-night+roll(7))*(s.cheats&4?.5f:1.f)*(g.errors&4?.72f:1.f);
        if(g.pos>=19)g.move=min(5.f,g.move);
    }
    if(page!=Night)return;
    haunt(dt);
    if(page==Night)music(66,g.puppet>0?2:g.errors&4?0:g.pos>=16?6:onCam()?68:67);
}
