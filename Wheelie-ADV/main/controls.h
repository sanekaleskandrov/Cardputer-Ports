constexpr const char* bikeLabels[]={"Chassis","Wheels","Pipes","Susp.","Tail","Speed","More"};
constexpr const char* riderLabels[]={"Rider","Upper","Lower","Shoes","Helmet","Hair","Hat"};
constexpr const char* settingLabels[]={"Speedometer","Music","Sfx","Volume","Balance aid","Controls"};
constexpr const char* trackLabels[]={"Time","Obstacles","Balance aid","Start"};
constexpr const char* engines[]={"2 Stroke","4 Stroke","Sport","Chopper","Bicycle"};
constexpr const char* tracksMenu[]={"Quit","Credits","Music","Options","Keys"};
static int optionsCount(Page p){
    if(p==Settings)return sizeof settingLabels/sizeof *settingLabels;
    return sizeof trackLabels/sizeof *trackLabels;
}
static void openPage(Page p){
    page=p;row=0;elapsed=0;
    if(p==Tracks)cursor=profile.track;
    if(p==Garage){preview=0;loadBike();}
    if(p==Rider||p==Bike){tab=slot=foot=example=part=wheel=rider=0;flipView=false;row=1;}
    if(p==Sound)preview=.12f;
    loadMenu();
}
static void swap(uint8_t& a,int count,int delta){a=wrap(a+delta,count);}
static int partsCount(){
    return rig.tags?__builtin_popcount(rig.tags):1;
}
static int paintIndex(){
    auto tags=rig.tags;
    for(int i=0;i<part&&tags;++i)tags&=tags-1;
    return tags?__builtin_ctz(tags):0;
}
static bool rgbPage(){return page==Bike?tab==0||tab==1||tab==2:tab!=0;}
static bool choices(){return (page==Bike&&tab==0)||(page==Rider&&tab>0);}
static int options(){
    if(choices())return 1;
    if(page==Bike){
        const int rows[]={1,4,1,4,3,2,2};return rows[tab];
    }
    return 3;
}
static int tabsCount(){return 7;}
static Pixel& paint(){
    if(page==Bike)return tab==1?tune().rimColor[wheel]:tab==2?tune().exhaust:tune().paint[paintIndex()];
    constexpr int parts[]={0,1,2,4,5,9,5};
    return outfit().palette[parts[tab]+(tab==4?slot:0)];
}
static int selCount(){
    if(page==Bike)return partsCount();
    const int counts[]={1,7,5,5,19,10,12};return counts[tab];
}
static int selected(){
    if(page==Bike)return part;
    auto& a=outfit();
    const int values[]={rider,a.top,a.leg,a.shoe,a.head<19?a.head:0,a.head<19?0:a.head-19,a.hat};
    return values[tab];
}
static void choose(int d){
    if(page==Bike){part=wrap(part+d,partsCount());return;}
    auto& a=outfit();
    int i=wrap(selected()+d,selCount());
    switch(tab){
        case 1:a.top=i;break;
        case 2:a.leg=i;break;
        case 3:a.shoe=i;break;
        case 4:a.head=i;break;
        case 5:a.head=19+i;break;
        case 6:a.hat=i;if(a.hat&&a.head<19)a.head=19;break;
    }
    dress(rider);dirty=true;
}
static void editValue(int d){
    auto& t=tune();auto& a=outfit();
    if(choices()){choose(d);return;}
    if(page==Rider){
        if(row==1){rider^=1;profile.passenger|=rider;}
        if(row==2)a.sex^=1;
        if(row==3)swap(a.weight,5,d);
        dress(rider);
    }else if(tab==1){
        if(row==1)wheel^=1;
        if(row==2)swap(t.rim[wheel],14,d);
        if(row==3)t.tire[wheel]^=1;
        if(row==4)t.size[wheel]=5+wrap(wheelSize(wheel)+6+d,13);
        tiresLoad();
    }else if(tab==2){
        if(!rig.pedals){swap(t.pipe,13,d);tiresLoad();}
    }else if(tab==3){
        tuneSuspension(row<=2,(row-1)%2,d);
    }else if(tab==4){
        if(row!=1||spec().hasTail)t.hide^=1<<(3-row);
    }
    else if(tab==5)swap(row==1?t.accel:t.speed,10,d);
    else if(tab==6){if(row==1)swap(t.glow,11,d);else flipView=!flipView;}
    dirty=true;
}
static void tuneMenu(unsigned nav,int d,int v,bool ok){
    int last=1+options()+(rgbPage()?3:0);
    if(pressed&Back){openPage(Garage);return;}
    if(pressed&Next){save();resetRace(true);return;}
    if(pressed&Visor)flipView=!flipView;
    if(pressed&Two){profile.passenger^=1;dirty=true;}
    if(pressed&Tab){tab=wrap(tab+1,tabsCount());row=1;slot=0;return;}
    if(page==Rider&&tab==4&&(pressed&One))slot=wrap(slot+1,4);
    if(v){row=wrap(row+v,last+1);return;}
    if(!row){
        if(d){tab=wrap(tab+d,tabsCount());slot=0;}
        if(ok)row=1;
    }else if(row==last){
        if(d)foot=wrap(foot+d,5);
        if(!ok)return;
        switch(foot){
            case 0:openPage(Garage);break;
            case 1:
                if(page==Bike){defaultTune(profile.model);tiresLoad();}
                else{
                    auto& a=outfit();a={};a.weight=2;
                    Pixel base[]={0xfdb2,0x2377,0x2377,white,0xef7d,0x2377,white,0x2150,0xff44,0x7202};
                    memcpy(a.palette,base,sizeof base);dress(rider);
                }
                dirty=true;break;
            case 2:
                if(page==Bike){
                    for(int i=0;i<18;i++)tune().paint[i]=colors[wrap(i*3+example*2,15)];
                }else{
                    auto& a=outfit();a.head=(example+1)%19;a.top=(example+1)%7;a.leg=(example+2)%5;
                    a.palette[1]=colors[example%10];a.palette[5]=colors[(example+3)%10];dress(rider);
                }
                ++example;dirty=true;break;
            case 3:origin=page;openPage(Keys);break;
            case 4:save();resetRace(true);break;
        }
    }else if(row<=options()){
        if(d)editValue(d);
        if(ok)row++;
    }else{
        if(ok){row++;return;}
        int j=row-options()-1,offset=j==0?11:j==1?5:0,mask=j==1?63:31;
        if(d){
            auto& p=paint();
            int level=limit(((p>>offset)&mask)+d,0,mask);
            p=(p&~(mask<<offset))|(level<<offset);dirty=true;
        }
    }
    (void)nav;
}
static void adjust(int d,bool select){
    if(page==Settings){
        switch(row){
            case 0:profile.mph^=1;break;
            case 1:swap(profile.song,4,d);break;
            case 2:profile.sfx^=1;break;
            case 3:profile.volume=limit(profile.volume+d,0,10);break;
            case 4:profile.assist^=1;break;
            case 5:origin=Settings;openPage(Keys);break;
        }
    }else if(page==TrackSetup){
        switch(row){
            case 0:profile.night^=1;profile.lights=profile.night;break;
            case 1:profile.clear^=1;break;
            case 2:profile.assist^=1;break;
            case 3:if(select){save();resetRace(true);}return;
        }
    }
    dirty=true;
}
static void menu(unsigned nav){
    int d=bool(nav&Right)-bool(nav&Left),v=bool(nav&Down)-bool(nav&Up);
    bool ok=pressed&(OK|Space);
    if(page==Credits||page==Keys){
        if(pressed&(OK|Space|Back|Help))openPage(origin);
        return;
    }
    if(pressed&Help){origin=page;openPage(Keys);return;}
    if(page==Bike||page==Rider){tuneMenu(nav,d,v,ok);return;}
    if(page==Tracks){
        if(pressed&Back){exiting=true;return;}
        if(pressed&Options){openPage(Settings);return;}
        if(pressed&Tab)cursor=profile.track>=8?0:8;
        else if(v){
            int base=profile.track>=8?8:0,last=base?13:7;
            if(cursor>=14)cursor=v>0?base:base+4;
            else if(v>0&&cursor>=base+4)cursor=14;
            else if(v<0&&cursor<base+4)cursor=18;
            else cursor=limit(cursor+v*4,base,last);
        }else if(d)cursor=cursor>=14?14+wrap(cursor-14+d,5):wrap(cursor+d,14);
        if(cursor<14&&cursor!=profile.track){profile.track=cursor;dirty=true;loadMenu();}
        if(ok){
            switch(cursor){
                case 14:exiting=true;break;
                case 15:origin=Tracks;openPage(Credits);break;
                case 16:swap(profile.song,4,1);dirty=true;break;
                case 17:openPage(Settings);break;
                case 18:origin=Tracks;openPage(Keys);break;
                default:openPage(Garage);break;
            }
        }
        return;
    }
    if(pressed&Back){openPage(page==Garage||page==Settings?Tracks:Garage);return;}
    if(page==Garage){
        if(nav&Plus10)d=10;
        if(nav&Minus10)d=-10;
        if(d){
            swap(profile.model,82,d);loadBike();dirty=true;
            return;
        }
        if(pressed&Tab)v=1;
        if(v)row=wrap(row+v,7);
        if(pressed&Paint){openPage(Bike);return;}
        if(pressed&Riders){openPage(Rider);return;}
        if(pressed&Engine){openPage(Sound);return;}
        if(pressed&Next){openPage(TrackSetup);return;}
        if(pressed&Two){profile.passenger^=1;dirty=true;return;}
        if(ok)switch(row){
            case 0:save();resetRace(true);break;
            case 1:openPage(Bike);break;
            case 2:openPage(Rider);break;
            case 3:openPage(Sound);break;
            case 4:openPage(TrackSetup);break;
            case 5:profile.passenger^=1;dirty=true;break;
            case 6:openPage(Tracks);break;
        }
    }else if(page==Sound){
        if((v||d)&&!rig.pedals){swap(tune().engine,4,d?d:-v);dirty=true;}
        if(pressed&OK)openPage(Garage);
    }else{
        if(pressed&Tab){openPage(page==Settings?Tracks:Garage);return;}
        if(v)row=wrap(row+v,optionsCount(page));
        if(d||ok)adjust(d?d:1,ok);
    }
}
static void update(unsigned keys,float dt){
    static float repeat=0,credit=0,idle=0;
    pressed=keys&~held;held=keys;
    ++ticks;elapsed+=dt;
    if(bad){
        if(pressed&Back)exiting=true;
        if(pressed&OK)init();
        return;
    }
    if(pressed&Music){swap(profile.song,4,1);dirty=true;}
    if(pressed&FX){profile.sfx^=1;dirty=true;}
    if(pressed&(Quiet|Loud)){
        profile.volume=limit(profile.volume+((pressed&Loud)?1:-1),0,10);dirty=true;
    }
    if(page==Run){
        raceControls();
        credit=page==Run?credit+dt*timeScale:0;
        while(page==Run&&!bad&&credit>=1.f/120){
            credit-=1.f/120;
            simulate(keys);
        }
    }else if(page==Paused){
        if(pressed&(OK|Pause|Space))page=Run;
        else if(pressed&Back){record(false);openPage(Garage);}
        else if(pressed&Retry){record(false);resetRace(false);}
    }else if(page==Failed||page==Finished){
        if(page==Failed&&run.fell&&run.fall<1.6f){
            credit+=dt*timeScale;
            while(credit>=step&&!bad){credit-=step;advanceSparks();wreckStep();fallStep();}
        }
        if(pressed&Back)openPage(Garage);
        else if(pressed&(Retry|OK|Space))resetRace(false);
    }else{
        credit=0;
        unsigned nav=pressed;
        if(!keys||pressed)repeat=.36f;
        else if((repeat-=dt)<=0){nav|=keys&(Up|Down|Left|Right|Plus10|Minus10);repeat=page==Bike||page==Rider?.060f:.115f;}
        if(page==Sound)preview=mix(preview,(keys&(Space|Cut))?1.f:.12f,limit(dt*5,0.f,1.f));
        menu(nav);
    }
    if(pressed)idle=0;
    else idle+=dt;
    if(exiting||(page!=Run&&idle>.7f))save();
}
