#include "font.inc"
const char* districts[]={"Пригород","Центр","Пляж","Парк аттракционов","Ночной город","Гольф-клуб","Порт","Мегаполис"};
inline void dot(int x,int y,u16 c){if(unsigned(x)<240&&unsigned(y)<135)screen[y][x]=lcd(c);}
void rect(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(y+h,135);j++)for(int i=max(x,0);i<min(x+w,240);i++)screen[j][i]=lcd(c);
}
void fallback(int x,int y,const char* s){
    for(;*s;s++,x+=6){
        auto p=strchr(alphabet,*s);if(!p)continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(letters[p-alphabet][i]&(1<<j))dot(x+i,y+j,paper);
    }
}
inline u16 mixColor(u16 a,u16 b,unsigned t){
    u32 i=(a|(u32(a)<<16))&0x07e0f81f,j=(b|(u32(b)<<16))&0x07e0f81f;
    i=(((32-t)*i+t*j)>>5)&0x07e0f81f;return u16(i|(i>>16));
}
void tint(int x,int y,int w,int h,u16 c,int a){
    for(int j=max(y,0);j<min(y+h,135);j++)for(int i=max(x,0);i<min(x+w,240);i++){
        auto& dst=screen[j][i];dst=lcd(mixColor(lcd(dst),c,a));
    }
}
void circle(int x,int y,int r,u16 c,bool filled=false){
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
        int d=j*j+i*i;if(d<=r*r+r&&(filled||d>=r*r-r))dot(x+i,y+j,c);
    }
}
int nextChar(const char*& p){
    u8 a=*p++;
    if(a<128)return a;
    u8 b=*p++;
    if(a==208&&b==129)return 168;
    if(a==209&&b==145)return 184;
    return a==208?b+48:b+112;
}
int width(const char* s){int w=0;while(*s)w+=ui.font[nextChar(s)].width;return w;}
void glyph(int x,int y,int code,u16 color){
    auto& g=ui.font[code];
    for(int j=0;j<12;j++)for(int i=0;i<12;i++){
        int a=(g.alpha[j*3+i/4]>>(i%4*2))&3;
        if(!a||unsigned(x+i)>=240||unsigned(y+j)>=135)continue;
        auto& dst=screen[y+j][x+i];dst=lcd(a==3?color:mixColor(lcd(dst),color,a*11));
    }
}
void text(int x,int y,const char* s,u16 c=paper){
    while(*s){int k=nextChar(s);glyph(x,y,k,c);x+=ui.font[k].width;}
}
void mid(int x,int y,const char* s,u16 c=paper){text(x-width(s)/2,y,s,c);}
void center(int y,const char* s,u16 c=paper){mid(120,y,s,c);}
const char* number(unsigned n){
    static char buffer[12];char* b=buffer+11;*b=0;
    do{*--b='0'+n%10;n/=10;}while(n);return b;
}
int story(const char* s,bool paint){
    // Archive story strings were converted to single-byte Cyrillic.
    int rows=0;const char* starts[8];
    while(*s&&rows<7){
        starts[rows++]=s;int length=0;auto space=s;
        while(*s&&length+ui.font[u8(*s)].width<229){
            if(*s==' ')space=s;
            length+=ui.font[u8(*s++)].width;
        }
        if(*s&&*s!=' '&&space>starts[rows-1])s=space;
        if(*s==' ')s++;
    }
    starts[rows]=s;
    int height=rows*11+6;
    if(!paint)return height;
    for(int j=0;j<height;j++)for(int x=0;x<240;x++)
        screen[120-height+j][x]=lcd(ui.wood[j%13][x%120]);
    rect(0,120-height,240,1,0x93a7);
    for(int i=0;i<rows;i++){
        int x=7;
        for(auto q=starts[i];q<starts[i+1];q++){
            glyph(x,123-height+11*i,u8(*q),paper);x+=ui.font[u8(*q)].width;
        }
    }
    return height;
}
void arrow(int x,int y,float a,u16 color){
    float s=sinf(a),c=cosf(a);
    for(int i=-6;i<=6;i++)for(int j=-6;j<=6;j++){
        float u=i*c+j*s,v=i*s-j*c;
        if(v>=abs(u)*.53f-3&&v<=5-abs(u)*1.48f)dot(x+i,y+j,color);
    }
}
void dial(){
    for(int y=0;y<135;y++)for(int x=0;x<240;x++)screen[y][x]=lcd(bg.title[y][x]);
    rect(0,58,240,13,0x1081);
    text(9,58,"H  Помощь");center(58,mute?"M  Без звука":"M  Звук");text(191,58,"P  Выход");
    for(int i=0;i<=70;i++){
        int x=22+i*28/10,h=(i%10==0?7:i%5==0?5:3);
        rect(x,77,1,h,0x4141);
    }
    int pos=22+level*28;
    rect(pos-1,74,2,12,0xb0a1);
    for(int i=0;i<8;i++)if(game.cleared&(1<<i))dot(22+i*28,85,white);
    tint(12,87,216,15,0x1081,23);
    text(16,88,"A",amber);text(217,88,"D",amber);
    arrow(30,95,-pi/2,paper);arrow(207,95,pi/2,paper);
    text(44,88,"0");text(50,88,number(level+1));mid(120,88,districts[level],white);
    auto count=number(levels[level].count);text(191-width(count),88,count);
    center(103,practice?"W/S    Тренировка":"W/S    На время",0x1881);
    bool resume=game.done&&level==game.level&&!practice;
    center(121,resume?"Enter  Продолжить      R  Сначала":"Enter  Начать поездку");
}
#include "scene.inc"
void goal(bool brief){
    auto& car=cars[driver];
    int x=px(car.gx,car.gz),y=pz(car.gx,car.gz);
    if(brief){
        int sx=px(player.x,player.z),sy=pz(player.x,player.z);
        int n=max(1,int(sqrtf(sq(x-sx)+sq(y-sy)))/6);
        for(int i=1;i<n;i++)circle(sx+(x-sx)*i/n,sy+(y-sy)*i/n,1,white,true);
        circle(sx,sy,7,teal);
        circle(x,y,7,amber,true);circle(x,y,6,0x1081,true);
        for(int j=0;j<3;j++)for(int i=0;i<4;i++)if((i+j)%2)rect(x-4+i*2,y-3+j*2,2,2,white);
        return;
    }
    if(x<10||x>229||y<10||y>124){
        float a=atan2f(x-120.f,67.f-y);x=clamp(x,10,229);y=clamp(y,11,123);
        if(x<60||x>180)y=max(y,30);
        circle(x,y,9,0x3183,true);circle(x,y,8,amber);arrow(x,y,a,amber);return;
    }
    circle(x,y,9+int(age*5)%4,white);circle(x,y,8,0x1902,true);circle(x,y,8,amber);
    for(int j=0;j<3;j++)for(int i=0;i<4;i++)rect(x-5+i*3,y-4+j*3,3,3,(i+j)%2?white:0);
}
void pickups(){
    for(int i=0;i<bonusCount;i++)if(available(i)){
        int x=px(bonus[i].x,bonus[i].z),y=pz(bonus[i].x,bonus[i].z);
        if(x<-7||x>246||y<-7||y>141)continue;
        circle(x,y,6,0x5800,true);circle(x,y,5,bonus[i].value==8?0xea80:0xe440,true);
        circle(x,y,6,paper);mid(x,y-6,number(bonus[i].value),white);
    }
}
void timer(){
    tint(3,3,52,16,0,24);
    if(practice)mid(29,5,"Без лимита");
    else{
        u16 color=clockTicks<500?red:paper;
        auto whole=number(clockTicks/50);
        text(26-width(whole),5,whole,color);text(26,5,".",color);
        text(29,5,number((clockTicks%50)/5),color);text(38,5,"с",color);
    }
    tint(190,3,47,16,0,24);
    text(197,5,number(driver+1));text(212,5,"/");text(219,5,number(carCount));
    if(toast&&mode==Drive){tint(89,22,62,15,0,21);center(23,message,amber);}
}
void panel(const char* title){
    tint(0,0,240,135,0,16);rect(26,22,188,91,0x10a2);
    rect(26,22,188,1,amber);rect(26,112,188,1,0x93c7);center(28,title,amber);
}
void draw(){
    bool menu=mode==Radio||mode==Replace||mode==Quit||mode==Help;
    if(menu)dial();
    else{
        bool watching=mode==Replay||mode==Complete;
        bool brief=mode==Brief;
        scenery(watching,brief);
        if(!watching&&!brief)lens();
        if(mode==Drive||mode==Paused||mode==Rewind){
            if(level==4){
                int x=px(player.x,player.z),z=pz(player.x,player.z);
                for(int i=0;i<19;i++){
                    int r=3+i/3;
                    tint(x+int((i+6)*sinf(player.a))-r,z-int((i+6)*cosf(player.a)),r*2,2,0xffac,3);
                }
            }
            pickups();
            if(level==0&&driver>=9)for(int i=0;i<65;i++){
                int x=(i*89+step*3)%240,y=(i*31+step*8)%135;
                tint(x,y,1,3,0xce7f,9);
            }
        }
        if(!watching)goal(brief);
        for(int i=0;i<driver;i++)if(active(i))vehicle(replay(i,step),i,false);
        if(!watching)vehicle(player,driver,true);
        if(flash>0&&mode==Drive)tint(0,0,240,135,red,int(flash*38));
        if(!watching)timer();
    }
    switch(mode){
    case Radio:break;
    case Replace:case Quit:
        panel(mode==Replace?"Начать заново?":"Выйти в BinDeck?");
        center(50,mode==Replace?"Текущий заезд будет заменён.":"Вернуться в меню устройства?");
        mid(78,81,"Отмена",choice?paper:amber);mid(164,81,"Да",choice?amber:paper);break;
    case Brief:{
        story(cars[driver].story,true);
        tint(62,3,116,16,0,24);center(5,cars[driver].name,white);
        rect(0,120,240,15,0x1081);
        const char* names[]={"Стандарт","Броня","Сцепление","Турбо"};
        text(6,121,"A/D",amber);text(28,121,names[perk]);
        if(perk)for(int j=0;j<25;j++)for(int i=0;i<28;i++)dot(208+i,23+j,ui.perks[perk-1][j][i]);
        if(driver)text(93,121,"Tab  Повтор");
        text(177,121,"Enter  Старт",amber);
        if(saveError){rect(62,3,116,16,0x8800);center(5,"Ошибка записи");}
        break;
    }
    case Rewind:tint(0,0,240,135,0x42d5,11);center(61,practice?"Перемотка":"Перемотка   -1 сек");break;
    case Replay:center(4,"Повтор");center(119,"Enter  Назад");break;
    case Paused:{
        panel("Пауза");const char* actions[]={"Продолжить","Перемотать","Управление","В меню"};
        for(int i=0;i<4;i++)center(46+15*i,actions[i],choice==i?amber:paper);
        break;
    }
    case TimeUp:panel("Время вышло");center(54,"Enter  Начать район сначала");center(82,"P  В меню");break;
    case Complete:
        panel(level==7?"Конец маршрута":"Район пройден!");
        center(44,districts[level]);center(60,"Tab  Смотреть повтор");
        center(75,level==7?"Enter  В меню":"Enter  Следующий район",amber);
        center(92,saveError?"Ошибка записи":"P  В меню");break;
    case Help:{
        tint(0,0,240,135,0,29);center(3,"Управление",amber);
        const char* controls[]={"A / D","S","R","C","H","M","Tab","P"};
        const char* help[]={"Поворот влево / вправо","Притормозить","Перемотка за 1 секунду","Сменить вид камеры",
            "Гудок","Звук и музыка","Повтор перед стартом","Пауза / назад"};
        for(int i=0;i<8;i++){text(24,18+i*12,controls[i],amber);text(64,18+i*12,help[i]);}
        center(119,"Enter  Назад");break;
    }
    default:break;
    }
}
