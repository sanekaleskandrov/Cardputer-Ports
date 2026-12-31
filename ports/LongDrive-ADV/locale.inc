constexpr u16 cream=0xef57,orange=0xfd03,green=0x3443;
void panel(int x,int y,int w,int h){
    auto texture=(u16*)(art+woodPic);
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)screen[j][i]=flip(tint(flip(texture[(j%24)*64+(i&63)]),20));
    border(x,y,w,h,0xa48d);border(x+1,y+1,w-2,h-2,0x3104);
}
void decimal(int x,int y,float value,u16 c=cream){
    int a=int(max(value,0.f)*10+.5f);
    num(x,y,a/10,c);x+=a>=1000?18:a>=100?12:6;text(x,y,".",c);num(x+6,y,a%10,c);
}
void meter(int x,int y,int w,float value,u16 c){
    fill(x,y,w,4,ink);fill(x+1,y+1,int((w-2)*clamp(value,0.f,1.f)),2,c);
}
void strip(const char* label){shade(0,122,W,13);center(125,label,cream);}
void mirror(){
    fill(128,0,4,19,ink);fill(97,16,66,21,ink);border(98,17,64,19,0x52aa);
    fill(99,18,62,7,tint(0x751d,bright));
    float ca=cosf(s.angle),sa=sinf(s.angle);
    for(int j=0;j<10;j++){
        float d=48.f/(j+1);
        for(int i=-31;i<31;i++){
            float u=i*d*.026f,z=s.z-d*ca-u*sa,x=s.x-d*sa+u*ca;
            float r=fabsf(x-road(z));
            u16 c=r>4.2f?0xccee:r<.15f&&((int(z)&15)<9)?cream:0x4228;
            if(fabsf(z-siteZ)<5&&fabsf(x-siteX)<5)c=0x9b48;
            screen[25+j][130+i]=flip(tint(c,bright));
        }
    }
}
void hud(){
    if(s.inside&&s.cam==0){
        fill(0,96,240,39,0x2925);fill(0,97,240,2,0x8bcd);
        for(int i=0;i<97;i++){
            int j=i/5;
            fill(j-8,i,9,1,0x3146);fill(239-j,i,9,1,0x3146);
        }
        fill(16,93,207,3,0xb1a3);
        pic(s.light?glowingPic:speedoPic,53,100,124,30);
        int needle=clamp(int(57+fabsf(s.v)*2.6f),56,171);
        line(115,119,needle,101,scarlet);line(116,119,needle+1,101,scarlet);
        line(150,127,144+int(s.fuel*.44f),121,orange);
        line(79,127,73+int(s.temp*.103f),121,orange);
        mirror();
        camera(0,0,0,0,149,150);
        mesh(art+steeringGeo,-.014f,0,.544f,0,1,steer*1.52f,0,0,true);
    }
    shade(0,0,105,14);shade(162,0,78,14);
    num(4,4,metres()/1000,cream);text(36,4,"KM",cream);
    int t=int(s.clock*60);if(t<600)text(64,4,"0",cream);num(t<600?70:64,4,t/60,cream);text(76,4,":",cream);
    if(t%60<10)text(82,4,"0",cream);num(t%60<10?88:82,4,t%60,cream);
    for(int j=0;j<3;j++){
        int x=164+25*j;pic(iconPic+392*j,x,0,14,14);
        float hp=j==0?s.health:j==1?s.food:s.drink;
        meter(x+12,6,12,hp*.01f,hp<25?scarlet:j==2?0x67bf:mint);
    }
    if(s.inside){
        if(s.cam!=0){shade(0,105,70,30);shade(176,105,64,30);}
        num(6,109,int(fabsf(s.v)*3.6f),cream);text(26,109,"KM/H",cream);
        text(6,122,s.brake?tr("РУЧНИК","BRAKE"):!s.engine?tr("МОТОР -","OFF"):s.gear<0?"R":s.gear==0?"N":"D",s.brake?orange:mint);
        if(!s.brake&&s.engine&&s.gear>0)num(17,122,s.gear,mint);
        decimal(184,109,s.fuel,s.fuel<1?scarlet:cream);text(211,109,"L",cream);
        num(184,122,int(s.temp),s.temp>105?scarlet:cream);text(206,122,"C",cream);
        if(s.light)text(225,109,"L",mint);
        if(!s.engine&&!notice)strip(tr("R ЗАЖИГАНИЕ   SPACE РУЧНИК","R IGNITION   SPACE HANDBRAKE"));
    }else{
        fill(118,68,5,1,cream);fill(120,66,1,5,cream);
        int t=closest();
        if(s.held){
            strip(tr("E БРОСОК  Q/G ВРАЩАТЬ  C БАГАЖ","E THROW  Q/G ROTATE  C CARGO"));
            shade(184,17,56,11);decimal(188,19,mass(s.held));text(224,19,"KG",mint);
            if(charge>=.22f)meter(60,77,120,power(),power()>=1?scarlet:orange);
            if(bottle(s.held)){
                shade(1,17,84,12);text(4,19,itemName(liquid(s.held)),cream);
                decimal(52,19,amount(s.held)*.001f,mint);text(74,19,"L",cream);
                if(nearCar()&&charge<0)strip(s.engine?tr("R ЗАГЛУШИТЬ МОТОР","R STOP ENGINE"):
                    tr("I ДОЛИТЬ   B СЛИТЬ   K В РЮКЗАК","I POUR   B DRAIN   K PACK"));
            }else if(usable(s.held)<Count){
                shade(1,17,100,12);text(4,19,itemName(usable(s.held)),cream);
                text(4,32,usable(s.held)>=Spare?tr("B УСТАНОВИТЬ","B FIT PART"):tr("B ИСПОЛЬЗОВАТЬ","B USE"),mint);
            }
        }else if(nearestBody()||nearLoose()||t>=0){
            pic(ic_pick_up,103,75,14,14);
            strip(tr("E ВЗЯТЬ   K В РУКУ   V ПНУТЬ","E TAKE   K HOLD   V KICK"));
            if(t>=0&&!nearestBody()&&!nearLoose())text(121,79,itemName(itemAt(t)),mint);
        }
        else if(nearCar()){pic(ic_sit_exit,112,74,14,14);strip(tr("F СЕСТЬ  B ДВЕРЬ  Q/G КРЫШКИ","F ENTER  B DOOR  Q/G LIDS"));}
        else if(!siteID&&metres()==0)strip(tr("WASD К МАШИНЕ   F СЕСТЬ","WASD APPROACH CAR   F ENTER"));
        else if(dist2(s.x,s.z)>144){
            float a=atan2f(s.x-X(),s.z-Z())-s.look;
            shade(89,18,62,11);text(91,20,sinf(a)>0?"CAR >":"< CAR",cream);num(124,20,sqrtf(dist2(s.x,s.z)),orange);
        }
    }
    if(damage>0)border(0,0,W,H,scarlet);
    if(notice>0){shade(18,18,204,13);center(21,msg,orange);}
}
#include "front.inc"
void inventory(){
    panel(3,3,234,129);center(9,tr("РЮКЗАК И МАШИНА","PACK AND VEHICLE"),orange);
    for(int i=0;i<Count;i++){
        int y=21+i*9;
        if(i==cursor)fill(8,y-1,99,9,0x6384);
        text(11,y,itemName(i),i==cursor?0xffff:cream);num(78,y,s.bag[i],mint);
        if(i>=Spare)text(97,y,s.installed&(1<<(i-Spare))?"+":"-",orange);
    }
    const char* names[]={tr("БАК","TANK"),tr("МАСЛО","OIL"),tr("ВОДА","WATER"),tr("КУЗОВ","BODY"),tr("УСТАЛ","TIRED")};
    float vals[]={s.fuel,s.oil,s.water,s.condition,s.tired};
    for(int i=0;i<5;i++){text(116,22+i*11,names[i],cream);decimal(157,22+i*11,vals[i],mint);}
    pic(ic_pissicon,115,77,14,14);meter(131,82,30,s.bladder*.01f,gold);
    pic(ic_shiticon,115,93,14,14);meter(131,98,30,s.bowel*.01f,orange);
    pic(cursor==Water?ic_hose_in:cursor>=Spare?ic_mount_dismount:ic_drink_v2,192,83,14,14);
    if(cursor<=Water&&s.bag[cursor]){decimal(193,66,amount(bagID(cursor))*.001f,mint);text(214,66,"L",cream);}
    center(112,tr("E ИСПОЛЬЗОВАТЬ  F В РАДИАТОР","E USE / FIT   F FILL COOLANT"),cream);
    center(122,notice>0?msg:tr("R СНЯТЬ   K В РУКУ   TAB НАЗАД","R REMOVE   K HOLD   TAB BACK"),orange);
}
int albumKind,albumIndex,shown=-1,lastFrame;
float zoom=1,spin;
bool freeze;
Row current;
void album(){
    int k=albumKind,i=albumIndex,tag=k*10000+i;
    bool change=tag!=shown;
    if(change){
        if(!record(k,i,current))return;
        shown=tag;lastFrame=-1;building.key=0;
    }
    panel(0,0,W,H);
    if(k==2){
        if(change&&!frame(k,current,0,depth,sizeof depth))return;
        int w=depth[0][0],h=depth[0][1];auto data=(u16*)depth+2;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            u16 v=data[y*w+x];screen[(H-h)/2+y][(W-w)/2+x]=v?v:flip(((x^y)&8)?0x8430:0x52aa);
        }
    }else{
        int idx=int(spin*1000/max(1,int(current.ms)))%current.frames;
        if(lastFrame!=idx){
            if(!frame(k,current,idx,building.bytes,sizeof building.bytes))return;
            lastFrame=idx;
        }
        camera(0,.15f,0,0,56,136);
        auto d=(const int16_t*)building.bytes;float size=k==1?1.f/120:1;
        float x=0,y=0,z=0;
        if(k==0){
            int low[]={32767,32767,32767},high[]={-32768,-32768,-32768};
            for(int j=0;j<d[0];j++)for(int t=0;t<3;t++){
                int v=d[2+j*3+t];low[t]=min(low[t],v);high[t]=max(high[t],v);
            }
            size=512.f/max(1,max(high[0]-low[0],max(high[1]-low[1],high[2]-low[2])));
            x=(low[0]+high[0])/1024.f;y=(low[1]+high[1])/1024.f;z=(low[2]+high[2])/1024.f;
        }
        // Fit all rotations to the space between the bars before manual zoom.
        // Keep the distance constant while rotating, including for tall doors.
        if(k<2){
            float radius=0,halfHeight=0;
            for(int j=0;j<d[0];j++){
                auto p=d+2+j*3;
                radius=max(radius,sq(p[0]/512.f-x)+sq(p[2]/512.f-z));
                halfHeight=max(halfHeight,fabsf(p[1]/512.f-y));
            }
            float r=sqrtf(radius);
            size=min(size*1.25f,1.58f/max(.001f,max(r*1.64f,r+halfHeight*3.1f)));
        }
        float a=spin*.56f+.64f;size*=zoom;
        mesh(building.bytes,size*(z*sinf(a)-x*cosf(a)),-y*size,1.58f+size*(x*sinf(a)+z*cosf(a)),a,size);
    }
    fill(0,0,W,13,ink);fill(0,122,W,13,ink);
    const char* kinds[]={tr("СЦЕНЫ","SCENES"),tr("СЕТКИ","MESHES"),tr("ТЕКСТУРЫ","TEXTURES"),tr("АНИМАЦИИ","MOTION")};
    text(4,3,kinds[k],orange);num(75,3,i+1,cream);text(101,3,"/",cream);num(109,3,banks[k].count,cream);
    text(150,3,"TAB  A/D  W/S",mint);center(125,current.name,cream);
}
void overlay(){
    if(page==Pack){inventory();return;}
    if(page==Paused){navigation(cursor,true);return;}
    if(page==Options){settings();return;}
    if(page==Slots){saves();return;}
    if(page==Credits){
        window(capCredits,5);
        for(int j=0;j<9;j++)text(59,29+j*9,(char*)building.bytes+20440+(cursor+j)*29,cream);
        center(111,tr("W/S  C КОЛЛЕКЦИЯ  ESC","W/S  C COLLECTION  ESC"),orange,145);
        return;
    }
    if(page==Quit||page==Offline){
        window(page==Quit?capQuit:capOnline,page==Quit?6:2);
        center(52,page==Quit?tr("ВЕРНУТЬСЯ В BINDECK?","RETURN TO BINDECK?"):
               tr("ДОСТУПНА ОДИНОЧНАЯ ИГРА","SINGLE PLAYER ONLY"),cream,144);
        center(89,page==Quit?tr("ENTER ДА   ESC НЕТ","ENTER YES   ESC NO"):"ESC",orange,144);return;
    }
    panel(12,5,216,125);
    if(page==Trunk){
        center(10,tr("БАГАЖНИК","CARGO"),orange);
        for(int j=0;j<12;j++){
            int x=22+(j%4)*27,y=26+(j/4)*24;
            border(x,y,25,22,j==cursor?orange:dim);
            num(x+3,y+3,j+1,cream);if(s.cargo[j])text(x+15,y+10,"+",mint);
        }
        int id=s.cargo[cursor]?s.cargo[cursor]:s.held;
        if(id){
            camera(0,0,0,0,62,105);
            float scale=.36f/max(radius(id),hull(id).height*.01f);
            objectMesh(id,.77f,0,1.57f,anim,0,scale,handheld);
            center(103,id>=firstSupply?itemName(liquid(id)):handheld.row.name,cream);
            if(bottle(id)){decimal(142,92,amount(id)*.001f,mint);text(165,92,"L",mint);}
        }
        decimal(143,17,payload(),mint);text(187,17,"KG",cream);
        center(116,tr("E ОБМЕНЯТЬ   C ЗАКРЫТЬ","E SWAP WITH HAND    C CLOSE"),mint);
    }else if(page==Help){
        const char* lines[]={tr("W/S  ХОДЬБА ИЛИ ГАЗ / ТОРМОЗ","W/S  WALK OR ACCELERATE / BRAKE"),
            tr("A/D  ПОВОРОТ   J/L  ОБЗОР","A/D TURN   J/L LOOK OR STRAFE"),
            tr("F СЕСТЬ / ВЫЙТИ  R ЗАЖИГАНИЕ","F ENTER / EXIT  R IGNITION"),
            tr("SPACE РУЧНИК    I СВЕТ","SPACE HANDBRAKE   I LIGHTS"),
            tr("B КАМЕРА ИЛИ ДВЕРЬ   E СИГНАЛ","B CAMERA OR DOOR   E HORN"),
            tr("Q/G ПЕРЕДАЧИ ИЛИ КРЫШКИ","Q/G GEARS OR OPEN LIDS"),
            tr("E БРОСОК  K В РУКУ  TAB РЮКЗАК","E THROW  K HOLD  TAB INVENTORY"),
            tr("X БЕЖАТЬ  V УДАР   T СПАТЬ","X RUN   V ATTACK  T SLEEP"),
            tr("C БАГАЖ   SPACE ПЕШКОМ - ТУАЛЕТ","C CARGO  SPACE ON FOOT - TOILET"),
            tr("P СОХРАНИТЬ   ESC ПАУЗА","P SAVE    ESC PAUSE")};
        for(int j=0;j<10;j++)text(20,12+j*11,lines[j],j%2?cream:mint);
    }else{
        center(36,page==Confirm?tr("ЗАМЕНИТЬ СОХРАНЕНИЕ?","REPLACE SAVED TRIP?"):
            page==Dead?tr("ВЫ ПОГИБЛИ","YOU DIED"):tr("ВЫ ДОЕХАЛИ!","YOU MADE IT!"),orange);
        if(page!=Confirm){num(91,58,metres()/1000,cream);text(128,58,"KM",cream);}
        center(93,page==Confirm?tr("ENTER ДА   ESC НЕТ","ENTER YES   ESC NO"):tr("ENTER В МЕНЮ","ENTER MAIN MENU"),cream);
    }
}
int typed=-1;
bool typeKey(int idx){
    if((page==Album||page==Setup)&&idx>=1&&idx<=10){typed=idx%10;return true;}
    return false;
}
void menu(unsigned keys,float dt){
    bool ok=keys&(Start|Action),esc=keys&Pause;
    int d=int(bool(keys&Brake))-int(bool(keys&Gas)),h=int(bool(keys&Right))-int(bool(keys&Left));
    if(d||h||ok||esc)sound(ok?10:11);
    int count=page==Title?7:page==Paused?6:page==Pack?Count:page==Trunk?12:page==Slots?3:page==Credits?creditLines-8:4;
    if(page==Trunk)d=d*4+h;
    if(page==Credits)d+=h*9;
    cursor=(cursor+count+d)%count;
    if((page==Title||page==Credits)&&(keys&Collect)){
        show(Album);shown=-1;albumKind=albumIndex=sub=0;zoom=1;freeze=false;return;
    }
    if(page==Album){
        if(esc){show(Title,1);return;}
        if(keys&Map){albumKind=(albumKind+1)%4;albumIndex=0;zoom=1;}
        int n=banks[albumKind].count;
        albumIndex=(albumIndex+h+10*d+100*(int(bool(keys&NextWeapon))-int(bool(keys&PrevWeapon)))+n*100)%n;
        if(typed>=0){sub=(sub*10+typed)%10000;albumIndex=clamp(sub-1,0,n-1);typed=-1;}
        if(keys&Hand)freeze=!freeze;
        zoom=clamp(zoom+(int(bool(keys&Action))-int(bool(keys&Reload)))*.25f,.5f,3.f);
        if(!freeze)spin+=dt;
        return;
    }
    if(page==Title){
        if(!validSave&&!cursor)cursor=d<0?6:1;
        if(esc){show(Quit);return;}
        if((cursor==1&&h>0)||(keys&Map)){show(Rules);return;}
        if(ok)switch(cursor){
            case 0:if(load(true))resumeGame();break;
            case 1:show(Setup,3);break;
            case 2:show(Offline);break;
            case 3:back=Title;show(Slots,slot);break;
            case 4:back=Title;show(Options);break;
            case 5:show(Credits);break;
            case 6:show(Quit);break;
        }
    }else if(page==Quit){
        if(esc)show(Title,6);
        else if(ok){
#ifdef __XTENSA__
            software_reset();
#else
            show(Title);
#endif
        }
    }else if(page==Credits||page==Offline){
        if(esc||ok)show(Title,page==Credits?5:2);
    }else if(page==Rules){
        if(esc)show(Title,1);
        else if(keys&Map)show(Setup,3);
        else if(cursor==3){if(ok){back=Setup;show(Slots);}}
        else if(ok||h)selectedRules^=1u<<cursor;
    }else if(page==Setup){
        if(esc){show(Title,1);return;}
        if(keys&Map){show(Rules);return;}
        if(typed>=0){seed=(seed*10+typed)%10000;typed=-1;cursor=1;}
        if(cursor==0)vehicle=(vehicle+nCars+h)%nCars;
        if(cursor==1)seed=(seed+h+10000)%10000;
        if(cursor==2)goal=(goal+h+4)%4;
        if(ok){if(cursor!=3)cursor=3;else{back=Setup;show(Slots);}}
    }else if(page==Slots){
        if(esc)show(back,back==Paused?2:3);
        else if(ok){
            if(back==Setup){
                if(stamp[cursor])show(Confirm,cursor);
                else{slot=cursor;newGame();}
            }else{
                int previous=slot;slot=cursor;
                if(load(true))resumeGame();else slot=previous;
            }
        }
    }else if(page==Confirm){
        if(esc)show(Slots,cursor);else if(ok){slot=cursor;newGame();}
    }else if(page==Paused){
        if(esc)show(Play);
        else if(ok)switch(cursor){
            case 0:show(Play);break;
            case 1:if(save())say(tr("СОХРАНЕНО","SAVED"));show(Play);break;
            case 2:back=Paused;show(Slots,slot);break;
            case 3:case 4:back=Paused;show(cursor==3?Options:Help);break;
            case 5:if(save())show(Title);else show(Play);break;
        }
    }else if(page==Trunk){
        if(esc||(keys&Collect)){s.trunk=0;show(Play);}
        else if(ok){std::swap(s.cargo[cursor],s.held);s.turn=0;}
    }else if(page==Pack){
        if(esc||(keys&Map))show(Play);
        else if(ok||keys&Use)useItem(cursor,keys&Use);
        else if(keys&Reload)togglePart(cursor);
        else if((keys&Job)&&!s.inside&&!s.held&&s.bag[cursor]){
            s.bag[cursor]--;s.held=bagID(cursor);s.turn=0;
            if(cursor<=Water)partial[cursor]=0;
            show(Play);
        }
    }else if(page==Options){
        if(esc||(ok&&cursor==3))show(back,back==Title?4:3);
        else if(keys&Map)show(Help);
        else if(ok||h){
            if(!cursor)s.lang^=1;
            if(cursor==1)s.volume=clamp(s.volume+(h?h:1),0,6);
            if(cursor==2)s.manual^=1;
        }
    }else if(esc||ok)show(page==Help?back:Title);
}
void tick(unsigned keys,float dt){
    static unsigned old;unsigned press=keys&~old;old=keys;
    dt=clamp(dt,.001f,.12f);anim+=dt;notice-=dt;damage-=dt;
    if(page==Boot){if(!boot())failed=true;return;}
    if(failed){bootError("CHECK GAMES/TLD BANKS");return;}
    if(page==Play){
        if(press&Pause){charge=-1;memcpy(depth,screen,sizeof depth);show(Paused);}
        else{
            manage(press);
            if(page!=Play||s.inside||!s.held)charge=-1;
            if(charge>=0){
                if(keys&Action)charge=min(1.43f,charge+dt);
                else{release();charge=-1;}
            }
            if(page==Play){
                int n=1+int(dt*40);for(int i=0;i<n&&page==Play;i++)drive(keys,dt/n);
                door=approach(door,s.door,dt*2);hood=approach(hood,s.hood,dt*2);trunk=approach(trunk,s.trunk,dt*2);
            }
        }
    }else{pitch=0;menuTime+=dt;menu(press,dt);}
    pump();
    switch(page){
        case Play:world();hud();break;
        case Title:navigation(cursor);break;
        case Setup:case Rules:setup();break;
        case Album:album();break;
        default:fill(0,0,W,H,ink);overlay();
    }
    pump();
}
