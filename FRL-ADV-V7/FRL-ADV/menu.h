// Front end for the 240x135 display. All settings are local to the RAM session.
enum {GOLD=RGB(255,210,25),BLUE=RGB(28,162,229),GREEN=RGB(113,233,38)};
#define L(ru,en) (english?(en):(ru))
static const char *const mainLabels[]={"ИГРАТЬ","ГАРАЖ","НАСТРОЙКИ","АВТОРЫ"};
#ifdef FRL_WIFI
#define LINK_RU "ДВОЕ WI-FI"
#define LINK_EN "WI-FI 2P"
#else
#define LINK_RU "ДВОЕ USB"
#define LINK_EN "USB 2P"
#endif
static const char *const modes[]={"ОБУЧЕНИЕ","ТРЕНИРОВКА","СОЛО","ПОГОНЯ","НА ВРЕМЯ",LINK_RU};
static const char *const settings[]={"УПРАВЛЕНИЕ","КАМЕРА","КОНТРРУЛЬ","ПРИБОРЫ","ГИРОСКОП","ЯЗЫК"};
static const char *const settingsEN[]={"CONTROLS","CAMERA","ASSIST","GAUGES","GYRO","LANGUAGE"};
static const char *const viewsEN[]={"NORMAL","HIGH","LOW","CLOSE","WING","BUMPER"};
static const char *const modesEN[]={"TUTORIAL","PRACTICE","SOLO","CHASE","TIME ATTACK",LINK_EN};
static const char *const views[]={"ОБЫЧНАЯ","ВЫСОКАЯ","НИЗКАЯ","КРУПНО","ЗА СПОЙЛЕРОМ","С БАМПЕРА"};
static const char *const names[]={
    "АВТО","ФАРЫ","ФОНАРИ","РЕШЕТКА","ПЕР. БАМПЕР","ЗАД. БАМПЕР","КАПОТ","СПОЙЛЕР","ЗЕРКАЛА",
    "КРЫЛО ПЛ","КРЫЛО ПП","КРЫЛО ЗЛ","КРЫЛО ЗП","ПОРОГ Л","ПОРОГ П","КРЫША","ВЫХЛОП","КАРКАС",
    "КОЗЫРЕК","ФОНАРИ 2","БАГАЖНИК","ДИСКИ","СУППОРТЫ","СТОЙКИ","ГАЙКИ","КРЕСЛА","РУЛЬ",
    "ПРИБОРКА","РЫЧАГ КПП","РУЧНИК","РЕМНИ","ДАТЧИКИ","ОБЕРЕГ","БУКСИР","КОЛЬЦО","НОМЕР",
    "НАКЛЕЙКА","ЛИВРЕЯ","ОБВЕС","МОТОР","ТУРБО","ИНТЕРКУЛЕР","ФИЛЬТР","ВПУСК","ПОКРАСКА","ЦВЕТ ДИСКОВ",
    "ШИНЫ","ЗАНИЖЕНИЕ","РАЗВАЛ ПЕР","РАЗВАЛ ЗАД","ВЫЛЕТ ПЕР","ВЫЛЕТ ЗАД","ТОНИРОВКА",
    "МАСШТАБ","СДВИГ X","СДВИГ Y","ПОВОРОТ","СТОРОНА","БЛОК","РАСПРЕДВАЛЫ","КПП","ЭБУ","ПАТРУБКИ","ДИАМЕТР"};
static const uint8_t order[]={MODEL,KIT,COLOR,TINT,4,5,6,7,8,1,2,3,9,10,11,12,13,14,15,16,17,18,19,20,HOOK,RING,PLATE,
    RIM,RIM_SIZE,RIM_COLOR,TYRE,LUG,CALIPER,DAMPER,LOWER,CAMBER,REAR_CAMBER,OFFSET,REAR_OFFSET,
    CHAIR,STEERING,SPEEDO,SHIFTER,LEVER,BELTS,GAUGE,CHARM,DRIVE_SIDE,
    MOTOR,POWER,CAMS,GEARBOX,ECU,INTAKE,TURBO,COOLER,FILTER,PIPES,LIVERY,DECAL,SIZE,POSX,POSY,ROTATE};
static const char *const namesEN[]={
    "CAR","HEADLIGHT","TAILLIGHT","GRILLE","F BUMPER","R BUMPER","HOOD","WING","MIRRORS",
    "FL FENDER","FR FENDER","RL FENDER","RR FENDER","L SKIRT","R SKIRT","ROOF","EXHAUST","CAGE",
    "VISOR","TAIL 2","TRUNK","RIMS","CALIPERS","DAMPERS","LUGS","SEATS","WHEEL","DASH","SHIFTER",
    "HANDBRAKE","HARNESS","GAUGES","CHARM","TOW HOOK","RING","PLATE","DECAL","LIVERY","BODY KIT",
    "ENGINE","TURBO","COOLER","FILTER","INTAKE","PAINT","RIM COLOR","TIRES","HEIGHT","F CAMBER",
    "R CAMBER","F OFFSET","R OFFSET","TINT","SCALE","MOVE X","MOVE Y","ROTATE","DRIVE SIDE",
    "BLOCK","CAMS","GEARBOX","ECU","PIPES","DIAMETER"};
static const char *const tabsEN[]={"GARAGE","BODY","WHEELS","INTERIOR","ENGINE","LIVERY"};
static const char *const lessonEN[]={"W  GAS    S  BRAKE","A D  OR ARROWS  STEER","SPACE  HANDBRAKE","STEER INTO THE SLIDE","V  CAMERA    P  PAUSE"};
_Static_assert(sizeof namesEN==sizeof names,"English names");
static const uint8_t begin[]={0,4,27,39,48,58,TUNE_COUNT};
static const char *const tabs[]={"ГАРАЖ","КУЗОВ","КОЛЕСА","САЛОН","МОТОР","ВИНИЛ"};
_Static_assert(sizeof order==TUNE_COUNT&&sizeof names/sizeof *names==TUNE_COUNT,"garage slots");
static int choices(int id){
    static const uint8_t sizes[]={45,44,9,7,16,16,8,8,8,9,13,9,24,2,6,6,6,6,7};
    if(id==INTAKE)return fitted[MOTOR].aux&7;
    if(id==RIM_SIZE)return fitted[RIM].flags;
    if(id==OFFSET||id==REAR_OFFSET)return fitted[RIM].aux;
    return !id?24:id<SLOTS?groups[id].size:sizes[id-SLOTS];
}
static const char *const lesson[]={"W  ГАЗ    S  ТОРМОЗ","A D  ИЛИ СТРЕЛКИ  РУЛЬ","ПРОБЕЛ  РУЧНИК ДЛЯ ЗАНОСА","РУЛИ В СТОРОНУ ЗАНОСА","V  КАМЕРА    P  ПАУЗА"};
static int cycle(int n,int d,int size){return (n+size+d)%size;}
// Car-local attachment points, in 5 cm units, in the same order as the groups.
// The final column is the preferred orbit angle in tenths of a radian.
static const int8_t mounts[][4]={
    {0,14,0,23},{-13,11,26,23},{-16,15,0,20},{-10,21,10,24},
    {0,8,39,27},{0,8,-39,5},{0,16,24,29},{0,19,-36,5},{-18,18,8,20},
    {-12,12,36,26},{-11,13,-38,5},{0,13,38,31},
    {-17,13,22,22},{17,13,22,-22},{-17,13,-22,10},{17,13,-22,-10},
    {-17,4,0,16},{17,4,0,-16},{0,26,-3,20},{-10,4,-40,4},{-14,16,-7,14},
    {0,24,-15,6},{0,15,-38,0},{0,16,-31,5},{8,7,40,-26},{11,5,-40,-5},{0,10,-41,0},
    {-17,7,22,18},{-17,9,25,20},{-17,5,25,19},{-17,12,22,16},{-18,7,20,16},
    {-17,6,18,14},{-16,13,18,18},{-17,4,0,16},{-17,9,18,15},{-17,9,-22,13},
    {-18,4,22,20},{-18,4,-22,11},
    {-8,13,-5,0},{-8,15,5,0},{-8,17,10,0},{0,12,3,0},{2,11,0,0},
    {8,16,-5,0},{0,18,9,0},{0,22,2,0},{8,15,5,0},
    {0,15,25,31},{0,14,29,31},{0,16,21,31},{0,11,16,31},{9,14,16,31},
    {6,13,24,31},{-7,13,25,31},{0,10,35,31},{8,13,29,31},{-8,11,30,31},
    {-16,15,0,16},{-17,11,0,16},{-17,13,5,16},{-17,11,9,16},{-17,8,0,16},{-17,11,-7,16}
};
_Static_assert(sizeof mounts/sizeof *mounts==TUNE_COUNT,"attachment points");
static V mountPoint(int i){
    const int8_t *m=mounts[i];
    V p={m[0]*.05f,m[1]*.05f,m[2]*.05f};
    if(section==3){
        if(order[i]==STEERING||order[i]==SPEEDO){
            const int16_t *loc=columns[model]+(order[i]==SPEEDO?3:0);
            p=(V){loc[0]*.001f,loc[1]*.001f,loc[2]*.001f};
        }else{p.y+=anchor(6);p.z+=anchor(7);}
        if(tune[DRIVE_SIDE])p.x=-p.x;
    }else if(section==2&&m[2]){
        p.z+=m[2]>0?anchor(1)-1.1f:anchor(3)+1.1f;
    }else if(section==1&&m[2]<-30)p.z+=anchor(5)+1.87f;
    return p;
}
static V marker(int i){
    V p=mountPoint(i);
    V q=world(p.x,p.y+.025f,p.z);
    return q.z>nearZ?project(q):(V){-500,-500,0};
}
static bool selectable(int i){return i&&i<60&&choices(order[i])>1;}
static void selectPoint(int i){
    row=i;goalAngle=mounts[i][3]*.1f;
}
static void nextPoint(int dx,int dy){
    // At some wheelbases the tail lamp sits directly over the wing in projection.
    if(order[row]==5&&dy<0&&selectable(7)){selectPoint(7);return;}
    int best=-1;
    float score=1e9f;
    V a=marker(row);
    for(int i=begin[section];i<begin[section+1];i++)if(i!=row&&selectable(i)){
        V b=marker(i);
        float u=b.x-a.x,v=b.y-a.y,along=u*dx+v*dy,across=u*dy-v*dx;
        if(!b.z||along<1)continue;
        float distance=along+across*across*3/along;
        if(distance<score){score=distance;best=i;}
    }
    if(best<0){
        best=row;
        int n=begin[section+1]-begin[section];
        do best=begin[section]+cycle(best-begin[section],dx+dy<0?-1:1,n);while(!selectable(best));
    }
    selectPoint(best);
}
static void garageCamera(int keys,float dt){
    float k=minf(.78f,dt*7);
    goalAngle=wrap(goalAngle+dt*1.9f*(!!(keys&LOOKR)-!!(keys&LOOKL)));
    car.look=wrap(car.look+wrap(goalAngle-car.look)*k);
    V p=mountPoint(row);
    float scale=tuning==2?.93f:.49f,range=tuning==2?2.45f:4.15f,pitch=.21f;
    if(!tuning){scale=0;range=5.1f;pitch=.15f;}
    if(section==2)range=tuning==2?1.62f:3.34f;
    if(section==3){scale=tuning==2?.8f:.54f;range=tuning==2?.96f:1.48f;pitch=.59f;}
    if(section==3&&tuning==2&&order[row]==STEERING){scale=1;range=.82f;pitch=.34f;}
    if(section==4){scale=tuning==2?.9f:.70f;range=tuning==2?1.18f:1.92f;pitch=.84f;}
    if(section==5){scale=0;range=tuning==3?4.25f:3.85f;pitch=.13f;}
    if(tuning==3&&layers[selected].side==3){pitch=1.44f;range=.54f;}
    aimX+=(p.x*scale-aimX)*k;aimZ+=(p.z*scale-aimZ)*k;
    aimY+=((section==3?(tuning==2&&order[row]==STEERING?.575f:.48f):.42f)+(p.y-.56f)*scale-aimY)*k;
    aimRange+=(range-aimRange)*k;aimPitch+=(pitch-aimPitch)*k;
}
static uint8_t beforeEdit[TUNE_COUNT];
enum {NCAT=sizeof categories/sizeof *categories};
static int category(int id){
    int i=0;while(i+1<NCAT&&id>=categories[i+1])i++;
    return i;
}
static void openEditor(void){
    memcpy(savedDesign,layers,sizeof savedDesign);
    beforeEdit[LIVERY]=tune[LIVERY];
    section=5;tuning=3;row=59;tool=0;
    goalAngle=layers[selected].side==2?-PI/2:PI/2;
    changePart(DECAL);
}
static void editLayers(int keys,int pressed,int dx,int dy){
    Layer *a=layers+selected;
    if(pressed&(OK|QUIT)){
        if(!(pressed&OK)){
            memcpy(layers,savedDesign,sizeof savedDesign);tune[LIVERY]=beforeEdit[LIVERY];
            loaded=loadLayers()&&fit(LIVERY);
        }
        tuning=1;selectPoint(59);return;
    }
    if(pressed&PAUSE){
        tune[LIVERY]=keys&HAND?0:cycle(tune[LIVERY],1,choices(LIVERY));changePart(LIVERY);return;
    }
    if(pressed&RESET){*a=(Layer){0};tool=0;changePart(DECAL);goalAngle=PI/2;return;}
    if(pressed&LIGHTKEY){
        for(int i=1;i<LAYERS;i++){
            int j=cycle(selected,i,LAYERS);
            if(!layers[j].id){layers[j]=*a;selected=j;break;}
        }
    }else if(pressed&(TAB|VIEW))selected=cycle(selected,pressed&TAB?1:-1,LAYERS);
    else if(dy&&(keys&HAND)){
        int j=cycle(selected,dy,LAYERS);
        Layer tmp=layers[j];layers[j]=*a;*a=tmp;selected=j;loaded=loadLayers();
    }else if(dy)tool=cycle(tool,dy,11);
    else if(dx){
        if(!a->id)*a=(Layer){0,16,40,40,0,0,0,0,32,9,0};
        if(!tool)a->id=keys&HAND?categories[cycle(category(a->id),dx,NCAT)]:cycle(a->id,dx,choices(DECAL));
        else{
            static const uint8_t count[]={0,79,81,81,72,4,2,45,33,40,2};
            uint8_t *p=(uint8_t*)a+1+tool;
            *p=cycle(*p,dx*((keys&HAND)&&count[tool]>10?5:1),count[tool]);
        }
    }else return;
    if(pressed&(TAB|VIEW))tool=0;
    if((pressed&(TAB|VIEW|LIGHTKEY))||(!tool&&dx))changePart(DECAL);
    if((pressed&(TAB|VIEW))||(dx&&tool==5))
        goalAngle=layers[selected].side==2?-PI/2:PI/2;
}
static void garageInput(int keys,int pressed,float dt,int dx,int dy){
    if(tuning==3){editLayers(keys,pressed,dx,dy);garageCamera(keys,dt);return;}
    if(tuning==2&&(pressed&(QUIT|TAB|VIEW|PAUSE))){
        memcpy(tune,beforeEdit,sizeof beforeEdit);loadCar();tuning=1;
        if(pressed&QUIT)return;
    }
    if(pressed&PAUSE){page=MODES;row=0;return;}
    if((!tuning&&(pressed&LIGHTKEY))||(tuning==1&&order[row]==DECAL&&(pressed&OK))){
        openEditor();return;
    }
    if(pressed&QUIT){
        if(tuning){tuning=section=0;selectPoint(0);}
        else{page=HOME;row=0;return;}
    }else if((pressed&(TAB|VIEW))||(!tuning&&(pressed&OK))){
        section=tuning?cycle(section,pressed&TAB?1:-1,6):1;
        tuning=1;int i=begin[section];
        while(i<begin[section+1]&&!selectable(i))i++;
        if(i==begin[section+1]){tuning=section=0;i=0;}
        selectPoint(i);
    }else if(pressed&OK){
        if(tuning==1)memcpy(beforeEdit,tune,sizeof beforeEdit);
        tuning=3-tuning;
    }else if(tuning==1&&(dx||dy||(pressed&HAND)))nextPoint(dx,dy);
    garageCamera(keys,dt);
    int id=order[row];
    if((pressed&RESET)&&!tuning){
        stock(model);
        loadCar();return;
    }
    if(dx&&tuning!=1){
        int n=choices(id);
        if((keys&HAND)&&n>10)dx*=n>100?50:10;
        if(id==MODEL){model=cycle(model,dx,n);loadCar();}
        else{
            tune[id]=cycle(tune[id],dx,n);
            if(id<SLOTS)changePart(id);
        }
    }
}
static void menuInput(int keys,int pressed,float dt){
    int dy=!!(pressed&BRAKE)-!!(pressed&GAS),dx=!!(pressed&RIGHT)-!!(pressed&LEFT);
    int next=!!(pressed&(OK|HAND));
    if(!loaded){
        if(pressed&QUIT)exitGame=1;
        if(next){page=HOME;row=0;openGarage();}
        return;
    }
    if(page==GARAGE){garageInput(keys,pressed,dt,dx,dy);return;}
    if(pressed&QUIT){
        if(page==HOME)exitGame=1;
        else if(page==TRACKS||page==LESSON)page=MODES;
        else if(page==RESULTS)page=TRACKS;
        else page=HOME;
        row=0;return;
    }
    if(page==HOME){
        phase=wrap(phase+dt*1.35f);
        homeAngle=wrap(homeAngle+dt*1.9f*(!!(keys&LOOKR)-!!(keys&LOOKL)));
        row=cycle(row,dy?dy:dx,4);
        if(next){
            page=row==0?MODES:row==1?GARAGE:row==2?OPTIONS:CREDITS;
            if(page==GARAGE)reset();
            section=row=tuning=0;car.look=goalAngle=PI-.85f;
            aimX=aimZ=0;aimY=.42f;aimRange=5.1f;aimPitch=.15f;
        }
    }else if(page==OPTIONS){
        row=cycle(row,dy,6);
        if(row==4&&gyro>0&&(pressed&RESET)){neutral=bank;steering=0;}
        if(dx||next){
            if(!row)triggers^=1;
            if(row==1)camera=cycle(camera,dx?dx:1,6);
            if(row==2)assist^=1;
            if(row==3)meters^=1;
            if(row==4)gyroMode(gyro<0?1:cycle(gyro,dx?dx:1,3));
            if(row==5)english^=1;
        }
    }else if(page==MODES){
        mode=cycle(mode,dy?dy:dx,6);
        if(next){page=mode==TRAIN?LESSON:TRACKS;row=0;}
    }else if(page==TRACKS){
        track=cycle(track,dx?dx:dy,NTRACKS);
        if(next){page=RACE;car.best=0;reset();}
    }else if(page==LESSON){
        row+=next?1:dx?dx:dy;
        if(row<0)row=0;
        if(row>=5){row=0;mode=PRACTICE;page=TRACKS;}
    }else if(page==RESULTS&&next){page=RACE;reset();}
    else if(page==CREDITS&&next)page=HOME;
}
static void text(int center,int y,const char *str,int color){
    int n=0;
    for(const unsigned char *p=(const unsigned char*)str;*p;p++)n+=(*p&192)!=128;
    int x=center-n*7/2;
    for(const unsigned char *p=(const unsigned char*)str;*p;p++,x+=7){
        int ch=*p;
        if(ch==208&&p[1])ch=64+*++p-144;
        else ch-=32;
        if(ch<=0||ch>=96)continue;
        for(int j=0;j<8;j++)for(int i=0;i<6;i++)if(menuFont[ch*8+j]&(1<<i))
            rect(x+i,y+j,1,1,color);
    }
}
static void stripes(int y,int color){
    for(int j=0;j<7;j++)for(int x=0;x<W;x++)frame[y+j][x]=((x+j)&8)?color:0;
}
static void background(const char *title,int color){
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        int k=(j/2)*120+i/2;
        frame[j][i]=(paper[k>>3]&(1<<(k&7)))?color:0;
    }
    stripes(0,GOLD);stripes(128,GOLD);text(120,12,title,WHITE);
}
static void button(int x,int y,int w,const char *str,bool active){
    rect(x+2,y+2,w,14,0);rect(x,y,w,14,active?WHITE:GOLD);
    rect(x,y+12,w,2,active?BLUE:RGB(194,126,0));
    if(active)for(int j=0;j<9;j++)rect(x+2,y+2+j,6-(j>4?j-4:4-j),1,BLUE);
    text(x+w/2+2,y+2,str,INK);
}
static void symbol(int id,int x,int y,int color){
    for(int j=0;j<16;j++)for(int i=0;i<16;i++)
        if(symbols[id*32+2*j+i/8]&(1<<(i&7)))rect(x+i,y+j,1,1,color);
}
static void vinylUI(void){
    const Layer *a=layers+selected;
    static const char *const labels[]={"НАКЛЕЙКА","МАСШТАБ","СДВИГ X","СДВИГ Y","ПОВОРОТ","СТОРОНА","ЗЕРКАЛО","ЦВЕТ","ПЛОТНОСТЬ","СЖАТИЕ","СКРЫТЬ"};
    static const char *const labelsEN[]={"DECAL","SCALE","MOVE X","MOVE Y","ROTATE","SIDE","MIRROR","COLOR","OPACITY","STRETCH","HIDE"};
    static const char *const sides[]={"ОБЕ","ЛЕВАЯ","ПРАВАЯ","ВЕРХ"};
    static const char *const sidesEN[]={"BOTH","LEFT","RIGHT","TOP"};
    rect(0,0,W,16,INK);symbol(12,2,0,GOLD);
    text(58,4,L("P ЛИВРЕЯ","P LIVERY"),WHITE);number(99,5,tune[LIVERY],2,CYAN,1);
    text(149,4,L("СЛОЙ","LAYER"),GOLD);number(174,5,selected+1,2,WHITE,1);label(187,5,"/12",WHITE,1);
    symbol(17,220,0,GREEN);
    int first=selected>7?selected-7:0;
    for(int i=first;i<first+8;i++){
        int y=17+(i-first)*12;
        rect(0,y,28,11,i==selected?GOLD:INK);
        number(2,y+2,i+1,2,i==selected?0:layers[i].hidden?BLUE:WHITE,1);
        if(layers[i].id){
            int n=decalSize[i];
            for(int j=0;j<100;j++)overlay(16+j%10,y+j/10,vinyl(i,(2*(j%10)+1)*n/20,(2*(j/10)+1)*n/20),32);
        }else label(18,y+2,"+",WHITE,1);
    }
    rect(206,18,34,34,INK);
    if(a->id)for(int j=0;j<1024;j++){
        int n=decalSize[selected];
        overlay(207+j%32,19+j/32,vinyl(selected,(j%32*n)>>5,(j/32*n)>>5),32);
    }
    else symbol(16,215,27,WHITE);
    rect(0,112,W,23,INK);rect(0,112,W,1,BLUE);
    text(45,115,!tool&&a->id?categoryNames[category(a->id)]:L(labels[tool],labelsEN[tool]),GOLD);
    int value=tool?((const uint8_t*)a)[1+tool]:a->id;
    if(tool==5)text(113,115,L(sides[value],sidesEN[value]),WHITE);
    else if(tool==7&&value)rect(97,115,31,8,paints[value-1]);
    else{
        if(tool==4)value*=5;
        if(tool==8)value=value*100/32;
        if((tool==2||tool==3)&&value<40)label(92,116,"-",WHITE,1);
        if(tool==2||tool==3)value=value<40?40-value:value-40;
        number(102,116,value,3,WHITE,1);
    }
    label(144,116,"TAB/V",CYAN,1);label(186,116,"L",GOLD,1);symbol(10,191,109,WHITE);
    label(216,116,"R",GOLD,1);symbol(11,222,109,WHITE);
    text(120,126,L("ENTER ПРИНЯТЬ    ESC ОТМЕНА","ENTER APPLY    ESC CANCEL"),WHITE);
}
static void render(void){
    prepareScene();
    if(!loaded){
        background(L("ОШИБКА MICROSD","MICROSD ERROR"),INK);text(120,49,"FIRMWARE/FRL217.PAK",WHITE);
        text(120,76,L("ENTER  ПОВТОР    ESC  ВЫХОД","ENTER RETRY    ESC EXIT"),GOLD);return;
    }
    if(page==RACE){scene();hud();return;}
    if(page==HOME||page==GARAGE){
        Car saved=car;
        reset();car.look=page==HOME?homeAngle:saved.look;car.view=0;
        if(page==GARAGE)car.x=car.z=car.yaw=0;
        scene();
        if(page==GARAGE&&tuning==1){
            for(int j=begin[section];j<=begin[section+1];j++){
                int i=j==begin[section+1]?row:j;
                if(!selectable(i))continue;
                V p=marker(i);
                int x=(int)p.x,y=(int)p.y,r=i==row?5:3;
                if(x<r||x>=W-r||y<22+r||y>=99-r)continue;
                for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++){
                    int d=a*a+b*b;
                    if(d<=r*r)frame[y+a][x+b]=d>(r-1)*(r-1)?INK:d<3?BLUE:i==row?GOLD:WHITE;
                }
            }
        }
        car=saved;
        if(page==HOME){
            label(62,10,"FR LEGENDS",INK,2);label(61,8,"FR LEGENDS",GOLD,2);
            symbol(3,221,4,INK);symbol(3,220,3,row==2?GOLD:WHITE);
            if(row==2)text(181,23,L("НАСТРОЙКИ","SETTINGS"),INK);
            for(int i=0;i<3;i++){
                int id=i==2?3:i,y=79+i*18;
                rect(4,y+2,71,16,0);rect(3,y,71,16,GOLD);
                if(id==row){rect(3,y,71,1,WHITE);rect(3,y+15,71,1,WHITE);rect(3,y,3,16,WHITE);}
                const char *str=L(mainLabels[id],i==0?"PLAY":i==1?"GARAGE":"CREDITS");
                symbol(i,7,y+1,0);symbol(i,6,y,WHITE);
                text(48,y+5,str,0);text(47,y+4,str,id==row?WHITE:INK);
            }
        }else{
            if(tuning==3){vinylUI();return;}
            stripes(0,BLUE);stripes(10,BLUE);rect(0,2,W,13,INK);
            text(48,4,cars[model],WHITE);
            text(114,4,L("СЛОТ","SLOT"),WHITE);number(135,5,model+1,2,GOLD,1);label(148,5,"/24",WHITE,1);
            text(204,4,L(tabs[section],tabsEN[section]),GOLD);
            if(!tuning){
                for(int j=-8;j<=8;j++){
                    int k=j<0?-j:j;
                    rect(5+k,65+j,4,1,WHITE);rect(231-k,65+j,4,1,WHITE);
                }
                rect(0,121,W,14,INK);text(176,124,L("МОЯ МАШИНА","MY CAR"),WHITE);
                button(3,104,75,L("L ВИНИЛ","L LIVERY"),false);
                button(166,104,71,L("P ИГРАТЬ","P PLAY"),false);
                text(61,124,L("ENTER ТЮНИНГ","ENTER TUNE"),GOLD);return;
            }
            if(tuning==1){
                for(int i=0;i<6;i++){
                    static const uint8_t icons[]={9,4,5,6,7,8};
                    int y=18+i*16;
                    rect(0,y,19,16,INK);symbol(icons[i],1,y,i==section?GOLD:WHITE);
                }
            }
            rect(0,114,W,21,INK);
            int id=order[row],n=id==DECAL?layers[selected].id:tune[id];
            int cost=id<SLOTS?fitted[id].cost:0;
            if(id>=POWER&&id<=ECU)cost=stageValue(id,0);
            if((id>=TURBO&&id<=FILTER)||id==PIPES)cost=intakePrices[stage(id)];
            if(cost&&tuning==2){
                rect(183,24,55,12,INK);
                text(195,26,cost&32768?"G":"USD",GOLD);
                number(208,27,cost&32767,5,WHITE,1);
            }
            if(section==4){
                rect(20,19,53,24,INK);
                number(23,22,torque(),3,GOLD,1);label(52,22,"NM",WHITE,1);
                number(23,33,limitRPM(),4,GOLD,1);label(52,33,"RPM",WHITE,1);
            }
            text(50,115,L(names[id],namesEN[id]),WHITE);
            if(id==DECAL)text(169,115,L("РЕДАКТОР","EDITOR"),GOLD);
            else if(id<SLOTS)text(169,115,fitted[id].name,GOLD);
            else if(id==TYRE)text(169,115,compounds[n],GOLD);
            else if(id==DRIVE_SIDE)text(169,115,n?L("ПРАВЫЙ","RIGHT"):L("ЛЕВЫЙ","LEFT"),GOLD);
            else{
                if(id==COLOR||id==RIM_COLOR)rect(120,115,40,8,id==COLOR?paint():paints[n]);
                number(171,116,id==OFFSET||id==REAR_OFFSET?n+fitted[RIM].bonus:n,2,GOLD,1);
            }
            number(5,126,n+1,3,GOLD,1);label(24,126,"/",WHITE,1);number(31,126,choices(id),3,WHITE,1);
            text(146,125,tuning==1?L("TAB ГРУППА  ENTER ДЕТАЛЬ","TAB GROUP  ENTER SELECT"):L("ENTER ПРИНЯТЬ  ESC ОТМЕНА","ENTER APPLY  ESC CANCEL"),WHITE);
        }
    }else if(page==OPTIONS){
        background(L("НАСТРОЙКИ","SETTINGS"),RGB(28,28,30));
        const char *on=L("ВКЛ","ON"),*off=L("ВЫКЛ","OFF");
        const char *sensor=gyro<0?L("ОШИБКА","ERROR"):gyro==2?L("ЧУТКИЙ","HIGH"):gyro?on:off;
        const char *values[]={triggers?L("КУРКИ","TRIGGERS"):L("КЛАВИШИ","KEYS"),L(views[camera],viewsEN[camera]),assist?on:off,meters?on:off,sensor,L("РУССКИЙ","ENGLISH")};
        for(int i=0;i<6;i++){
            int y=24+12*i;
            rect(18,y,204,11,i==row?GOLD:RGB(32,32,32));
            text(72,y+1,L(settings[i],settingsEN[i]),i==row?0:WHITE);
            text(169,y+1,values[i],i==row?0:GOLD);
        }
        if(row==4&&gyro>0){
            text(53,99,L("R ЦЕНТР","R CENTER"),WHITE);
            rect(98,102,120,2,WHITE);rect(156,99,2,8,BLUE);
            rect(154+(int)(steering*57),98,6,10,GOLD);
        }else text(120,99,triggers?L("G0 ГАЗ    TAB / ENTER ТОРМОЗ","G0 GAS    TAB / ENTER BRAKE"):L("WASD + СТРЕЛКИ БЕЗ FN","WASD + ARROWS WITHOUT FN"),WHITE);
        for(int i=0;i<W;i+=4)rect(i,110,2,1,WHITE);
        text(120,115,L("A D  ИЗМЕНИТЬ    ESC  НАЗАД","A D CHANGE    ESC BACK"),GOLD);
    }else if(page==MODES){
        background(L("ВЫБРАТЬ РЕЖИМ","SELECT MODE"),RGB(107,5,10));
        rect(58,24,124,99,BLUE);
        for(int i=0;i<6;i++)button(66,26+16*i,108,L(modes[i],modesEN[i]),mode==i);
    }else if(page==TRACKS){
        const uint16_t *cards=uiImage(BASE_SIZE+NTRACKS*RECORD_BYTES+track*5760,3*5760);
        background(L("ВЫБРАТЬ ТРАССУ","SELECT TRACK"),RGB(111,4,10));
        stripes(25,GOLD);stripes(92,GOLD);
        for(int j=0;j<3;j++){
            int n=cycle(track,j-1,NTRACKS),x=4+79*j;
            rect(x-2,34,76,56,n==track?GREEN:INK);
            for(int b=0;b<40;b++)for(int a=0;a<72;a++){
                frame[b+36][a+x]=cards[j*2880+b*72+a];
            }
            label(x,79,tracks[n],n==track?0:WHITE,1);
        }
        button(75,106,90,L("СТАРТ","START"),true);
    }else if(page==LESSON){
        const uint16_t *guidePixels=uiImage(8+24*sizeof groups+guidePixelsOffset+row*14112,14112);
        background(L("УПРАВЛЕНИЕ","CONTROLS"),INK);
        rect(62,26,116,67,WHITE);
        for(int i=0;i<7056;i++)frame[28+i/112][64+i%112]=guidePixels[i];
        text(120,98,triggers&&!row?L("G0  ГАЗ    TAB  ТОРМОЗ","G0 GAS    TAB BRAKE"):L(lesson[row],lessonEN[row]),WHITE);
        text(120,114,L("ENTER  ДАЛЬШЕ","ENTER NEXT"),GOLD);
    }else if(page==RESULTS){
        background(L("РЕЗУЛЬТАТ","RESULT"),INK);
        text(76,41,L("ВРЕМЯ МС","TIME MS"),WHITE);number(139,42,car.lapTime*1000,7,GOLD,1);
        text(76,62,L("ОЧКИ","SCORE"),WHITE);number(139,63,car.score,7,GOLD,1);
        button(64,99,112,L("ЕЩЕ РАЗ","RETRY"),true);
    }else{
        background(L("АВТОРЫ","CREDITS"),INK);text(120,48,"FR LEGENDS",GOLD);
        text(120,66,"FENG LI / IILEY",WHITE);text(120,91,"CARDPUTER ADV",WHITE);
    }
}
