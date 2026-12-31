constexpr int vehicles[]={scene_car01_full,scene_car02_full,scene_car02k_full,scene_car03_full,scene_car03kfull,
    scene_car04_full,scene_car05_full,scene_car06_full,scene_car06_pfull,scene_car07_full,scene_car08_full,scene_car08c_full,
    scene_car09full,scene_car09_pfull,scene_car09_tfull,scene_car09full_slide,scene_car10_full,scene_car10k_full,
    scene_car11full,scene_car12_full,scene_bike01_full,scene_bike03_full,scene_bike03_full2,scene_bus01_full,
    scene_bus02_full,scene_bus03_full,scene_targonca_full};
constexpr int nCars=sizeof vehicles/sizeof *vehicles;
constexpr int goals[]={5000,5,50,500};
constexpr int stops[]={scene_benzinkut01,scene_oldpetrolstation,scene_muhely,scene_lake_garage,
    scene_legjobb_benzinkut,scene_old_house,scene_ramatyputri1,scene_nagy_benzinkut,scene_yellow_food_kut,
    scene_viztorony,scene_buszmegallo,scene_cabin,scene_mansion,scene_vizmu};
constexpr int objects[]={benzineskannaGeo,oil_canGeo,palack01Geo,zsemleGeo,kolbaszGeo,boxGeo,wheelGeo,engineGeo,batteryGeo,car01_coolantGeo};
const char* itemName(int i){
    const char* a[]={tr("БЕНЗИН","PETROL"),tr("МАСЛО","OIL"),tr("ВОДА","WATER"),tr("БУЛКА","BREAD"),
        tr("КОЛБАСА","SAUSAGE"),tr("РЕМОНТ","REPAIR KIT"),tr("КОЛЕСО","WHEEL"),tr("МОТОР","ENGINE"),
        tr("АКБ","BATTERY"),tr("РАДИАТОР","RADIATOR")};
    return a[i];
}
float roadKnot(int i){return i<2?0:(int(mix(s.seed+u32(i))%750)-375)*.1f;}
float road(float z){
    int j=int(floorf(z*.004f));float f=(z-j*250)*.004f;
    int i=s.base/250+j;float a=roadKnot(i);return a+(roadKnot(i+1)-a)*f*f*(3-2*f);
}
float heading(float z){return atanf((road(z+2)-road(z-2))*.25f);}
float X(){return s.inside?s.x:s.px;}
float Z(){return s.inside?s.z:s.pz;}
float dist2(float x,float z){return sq(X()-x)+sq(Z()-z);}
bool nearCar(){return s.inside||dist2(s.x,s.z)<18;}
int metres(){return max(0,s.base+int(s.z));}
int siteID,siteKind,target;
float siteZ,siteX,side,bunnyX,bunnyZ,attackDelay;
Stop* site;
void refreshSite(){
    // Floating origin: even at 5000 km the player can still walk a centimetre.
    int delta=int(Z()/1000)*1000;
    if(delta){s.base+=delta;s.z-=delta;s.pz-=delta;bunnyZ-=delta;}
    int pos=s.base+int(Z());
    int id=pos<250?0:1+max(0,pos+125)/1250;
    siteZ=(id?500+(id-1)*1250:0)-s.base;
    u32 h=mix(s.seed+id*57);
    siteKind=id==0?scene_haz02:id==1?scene_benzinkut01:stops[h%14];
    side=id<=1||h&128?1:-1;siteX=road(siteZ)+side*(siteKind==scene_mansion?52:siteKind==scene_old_house||siteKind==scene_nagy_benzinkut||siteKind==scene_yellow_food_kut?26:14);
    site=&s.visited[id%28];
    if(site->id!=id)*site={id,0,0,0};
    if(id!=siteID){siteID=id;bunnyX=siteX;bunnyZ=siteZ+9;attackDelay=0;}
}
int itemAt(int i){
    if(!siteID)return i;
    if(i<3)return i;
    return 3+mix(s.seed+siteID*37+i)%7;
}
float lootX(int i){return road(siteZ)+side*(5.2f+(i/5)*1.6f);}
float lootZ(int i){return siteZ+(i%5-2)*1.45f;}
int closest(){
    int t=-1;float best=2.6f;
    for(int i=0;i<10;i++)if(!(site->taken&(1<<i))){
        float d=dist2(lootX(i),lootZ(i));if(d<best){best=d;t=i;}
    }
    return t;
}
int loose(){return site->taken&1024?0:1+mix(s.seed+siteID*91)%cargoCount;}
float looseX(){return road(siteZ)+5.4f*side;}
#include "physics.inc"
void resumeGame(){
    show(Play);siteID=-1;refreshSite();steer=orbit=wheel=damage=notice=stepClock=tilt=0;
    door=s.door;hood=s.hood;trunk=s.trunk;autosave=100;
}
void newGame(){
    rules=selectedRules;
    auto lang=s.lang,vol=s.volume,manual=s.manual;
    s={};s.seed=seed;s.km=goals[goal];s.lang=lang;s.volume=vol;s.manual=manual;s.vehicle=vehicle;
    s.x=1.6f;s.z=0;s.px=-1;s.pz=-3.9f;s.look=.62f;s.clock=8;s.gear=1;s.brake=1;
    s.fuel=3;s.water=1;s.oil=1.2f;s.temp=24;s.installed=15;
    s.condition=s.health=s.drink=s.food=100;
    memset(bodies,0,sizeof bodies);memset(partial,0,sizeof partial);charge=-1;lateral=0;
    place(ballID,-.85f,-2.55f,0);
    resumeGame();save();
}
// Positive = pour into the vehicle, negative = draw back into the container.
int transfer(int type,int ml){
    float& tank=type==Petrol?s.fuel:type==Oil?s.oil:s.water;
    int maxML=type==Petrol?30000:type==Oil?4000:5000;
    int current=clamp(int(roundf(tank*1000)),0,maxML);
    int moved=clamp(ml,-current,maxML-current);
    if(moved){
        tank=(current+moved)*.001f;
        if(type==Water&&moved>0)s.temp=max(24.f,s.temp-moved*.0125f);
    }
    return moved;
}
void pour(unsigned k,float dt){
    int dir=int(bool(k&DoorKey))-int(bool(k&CameraKey));
    if(!dir||!nearCar()||s.engine||fabsf(s.v)>.2f)return;
    int type=liquid(s.held),ml=amount(s.held);
    int request=clamp(dir*max(1,int(dt*1250)),ml-capacity(type),ml);
    int moved=transfer(type,request);
    if(moved){s.held=container(type,ml-moved);if(!fx.size)sound(18);}
}
void useItem(int i,bool service,bool inHand=false){
    if(!inHand&&!s.bag[i])return;
    if((i<=Oil||i>=Tools||service)&&!nearCar()){say(tr("НУЖНА МАШИНА","MOVE NEAR VEHICLE"));return;}
    if(i<=Water){
        int ml=amount(bagID(i));
        if(i==Water&&!service){
            s.drink=min(100.f,s.drink+ml*.024f);s.bladder+=ml*.0115f;
        }else{
            int moved=transfer(i,ml);if(!moved)return;
            if(moved<ml){partial[i]=ml-moved;sound(18);return;}
        }
        partial[i]=0;
    }
    if(i==Loaf||i==Meat){s.food=min(100.f,s.food+(i==Meat?55:33));s.bowel+=20;s.health=min(100.f,s.health+8);}
    if(i==Tools){if(s.condition>=100)return;s.condition=min(100.f,s.condition+40);}
    if(i>=Spare){int bit=1<<(i-Spare);if(s.installed&bit)return;s.installed|=bit;}
    if(inHand)s.held=0;else s.bag[i]--;
    sound(i<=Water?18:8);say(tr("ГОТОВО","DONE"));
}
void togglePart(int i){
    if(!nearCar()||s.engine||fabsf(s.v)>.2f||i<Spare)return;
    int bit=1<<(i-Spare);
    if(s.installed&bit){s.bag[i]++;s.installed&=~bit;sound(7);}
    else useItem(i,true);
}
void useHeld(){
    int item=usable(s.held);if(item<Loaf||item==Count)return;
    if(item>=Spare){
        if(s.engine||fabsf(s.v)>.2f||fabsf(lateral)>.2f){say(tr("ЗАГЛУШИ МОТОР","STOP THE CAR"));return;}
        if(s.installed&(1<<(item-Spare))){say(tr("СНАЧАЛА СНИМИ ДЕТАЛЬ","REMOVE OLD PART FIRST"));return;}
    }
    useItem(item,false,true);
}
void ignition(){
    if(s.engine){s.engine=0;sound(2);return;}
    if((s.installed&6)!=6||s.condition<=0||s.temp>119){say(tr("НУЖЕН РЕМОНТ","CHECK PARTS AND HEAT"));return;}
    if(!s.fuel){say(tr("НЕТ БЕНЗИНА","EMPTY TANK"));return;}
    s.engine=1;sound(1);
}
void fatigue(float dt){
    if(!(rules&NoThirst))s.drink=max(0.f,s.drink-dt*.070f);
    if(!(rules&NoHunger))s.food=max(0.f,s.food-dt*.045f);
    s.tired=min(100.f,s.tired+dt*.042f);
    if(s.food<=0||s.drink<=0||s.tired>=100||s.bladder>100||s.bowel>100)s.health-=dt*.42f;
    else if(s.health>0&&s.drink>70&&s.food>70)s.health=min(100.f,s.health+dt*.08f);
}
void manage(unsigned key){
    if(key&Map)show(Pack);
    if((key&Collect)&&nearCar()&&fabsf(s.v)<1){show(Trunk);s.trunk=1;}
    if(key&SaveGame)if(save())say(tr("СОХРАНЕНО","SAVED"));
    if(key&TimeKey&&fabsf(s.v)<.2f&&!s.engine){
        s.clock=fmodf(s.clock+8,24);s.tired=0;s.temp=26;
        if(!(rules&NoHunger))s.food=max(0.f,s.food-12);
        if(!(rules&NoThirst))s.drink=max(0.f,s.drink-17);
        say(tr("ПРОШЛО 8 ЧАСОВ","SLEPT 8 HOURS"));
    }
    if(key&Use&&nearCar()&&fabsf(s.v)<1&&fabsf(lateral)<1){
        if(s.inside){s.px=s.x-2.1f*cosf(s.angle);s.pz=s.z+2.1f*sinf(s.angle);s.look=s.angle+PI/2;s.brake=1;}
        s.inside^=1;s.door=!s.inside;sound(s.inside?6:5);orbit=tilt=0;
    }
    if((key&DoorKey)&&(s.inside||!bottle(s.held)))s.light^=1;
    if(key&Reset&&nearCar())ignition();
    if(s.inside){
        if(key&CameraKey)s.cam=(s.cam+1)%3;
        if(key&Hand){s.brake^=1;sound(2);}
        if(key&Action)sound(4);
        if(s.manual)s.gear=clamp(int(s.gear)+int(bool(key&NextWeapon))-int(bool(key&PrevWeapon)),-1,4);
    }else{
        if(key&CameraKey&&s.held&&!bottle(s.held)){useHeld();return;}
        if(key&Job){
            if(!s.held)grab(true);
            else if(stash(s.held))s.held=0;
        }else if(key&Action){
            if(s.held)charge=0;
            else grab(false);
        }else if(key&Duck&&!s.held)kick();
        if(key&Hand){s.bladder=s.bowel=0;sound(18);}
        if(nearCar()&&!s.held){
            if(key&CameraKey){s.door^=1;sound(s.door?5:6);}
            if(key&PrevWeapon){s.hood^=1;sound(s.hood?7:8);}
            if(key&NextWeapon){s.trunk^=1;sound(s.trunk?7:8);}
        }
    }
}
float rev;
void drive(unsigned k,float dt){
    bool gas=k&Gas,reverse=k&Brake;
    float speed=fabsf(s.v);
    bool dirt=fabsf(s.x-road(s.z))>4.3f;
    if(s.inside){
        if(!s.manual){
            if(reverse&&s.v<.35f)s.gear=-1;
            if(gas&&s.v>-.35f)s.gear=1;
            if(s.gear>0)s.gear=speed<8?1:speed<16?2:speed<25?3:4;
        }
        float wanted=int(bool(k&Right))-int(bool(k&Left));
        steer=approach(steer,wanted,dt*(wanted?2.45f:4.3f));
        orbit=approach(orbit,1.56f*(int(bool(k&LookRight))-int(bool(k&LookLeft))),dt*4);
    }else{
        steer=0;gas=reverse=false;
        if(bottle(s.held))pour(k,dt);
        if(s.held)s.turn+=dt*2.8f*(int(bool(k&NextWeapon))-int(bool(k&PrevWeapon)));
        s.look+=dt*2.15f*(int(bool(k&Right))-int(bool(k&Left)));
        float f=int(bool(k&Gas))-int(bool(k&Brake)),r=int(bool(k&LookRight))-int(bool(k&LookLeft));
        float a=dt*(k&Jump?6.6f:3.5f)/sqrtf(1+mass(s.held)*.027f);
        s.px+=a*(f*sinf(s.look)+r*cosf(s.look));s.pz+=a*(f*cosf(s.look)-r*sinf(s.look));
        if((r||f)&&(stepClock-=dt)<=0){if(!fx.size)sound(fabsf(s.px-road(s.pz))>4?12:13);stepClock=.4f;}
        tilt=approach(tilt,k&AimKey?52.f:0.f,dt*155);
    }
    float ratios[]={3.27f,0,3.8f,2.12f,1.41f,.96f};
    float ratio=ratios[s.gear+1];
    bool pedal=s.manual?gas:(gas&&s.gear>0)||(reverse&&s.gear<0);
    rev=clamp(speed*ratio/45,.12f,1.06f);
    if(s.engine){
        s.fuel=max(0.f,s.fuel-dt*(.0006f+.006f*max(float(pedal),rev)));
        s.oil=max(0.f,s.oil-.000006f*dt*(.3f+pedal));
        float cooling=(s.installed&8)?min(1.f,s.water/3.5f):0;
        s.temp+=dt*(.40f+pedal*.48f-max(0.f,s.temp-65)*cooling*(.024f+speed*.0008f));
        if(s.temp>112){s.water=max(0.f,s.water-dt*.012f);s.condition-=dt*.7f;if(!fx.size)sound(17);}
        if(s.oil<1)s.condition-=dt*.27f;
        if(s.condition<=0||!s.fuel||s.temp>128)s.engine=0;
    }else s.temp=approach(s.temp,24,dt*.35f);
    pitch=s.engine?int(104+rev*285+pedal*42):0;
    const auto& chassisData=chassis[s.vehicle];
    float load=chassisData.kg/(chassisData.kg+payload());
    if(s.brake||(!s.manual&&((reverse&&s.v>0)||(gas&&s.v<0)))||(s.manual&&reverse)){
        s.v=approach(s.v,0,dt*(s.brake?13:9)*load*(dirt?.65f:1));
    }else if(pedal&&s.engine&&ratio>0&&rev<1&&(s.installed&1)){
        float mass=s.vehicle>=23?.66f:s.vehicle>=20?1.26f:1;
        s.v+=dt*(s.gear<0?-1:1)*(.94f*ratio+1.32f)*mass*load*(dirt?.65f:1);
    }
    s.v=approach(s.v,0,dt*(.17f+speed*speed*.00085f+(dirt?.065f*speed:0)));
    float length=(chassisData.front+chassisData.rear)*.01f;
    moveCar(dt,length,dirt);
    wheel+=s.v*dt/.3f;
    if(s.inside){s.px=s.x;s.pz=s.z;}
    else walkAroundCar();
    s.clock=fmodf(s.clock+dt/60,24);fatigue(dt);
    refreshSite();
    physics(dt);
    if(siteID>0&&!site->dead&&dist2(bunnyX,bunnyZ)<625){
        float d=sqrtf(dist2(bunnyX,bunnyZ))+.01f;
        if(s.inside&&d<2&&speed>4){site->dead=1;sound(16);s.bag[Meat]++;}
        else if(!s.inside&&!(rules&Peaceful)){
            if(d>1){bunnyX+=dt*2.1f*(X()-bunnyX)/d;bunnyZ+=dt*2.1f*(Z()-bunnyZ)/d;}
            else if((attackDelay-=dt)<=0){attackDelay=2;damage=.25f;s.health-=7;sound(15);}
            if((k&Duck)&&d<2.8f){site->dead=1;sound(16);s.bag[Meat]++;}
        }
    }
    if(s.health<=0){show(Dead);pitch=0;}
    else if(metres()>=s.km*1000){show(Finish);pitch=0;}
    else if((autosave-=dt)<=0){autosave=100;save();}
}
