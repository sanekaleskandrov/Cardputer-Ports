#include "font.inc"
constexpr u16 paper=0xffdb,white=65535,gold=0xff25,leaf=0xbfe5,dark=0x18e3,
    soil=0x51e4,wood=0x9307,cream=0xfeb1,red=0xfaa7,slate=0x2965;
void dot(int x,int y,u16 c){if(unsigned(x)<240&&unsigned(y)<135)screen[y][x]=lcd(c);}
void box(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(135,y+h);j++)for(int i=max(x,0);i<min(240,x+w);i++)screen[j][i]=lcd(c);
}
void edge(int x,int y,int w,int h,u16 c){
    box(x,y,w,1,c);box(x,y+h-1,w,1,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);
}
u16 blend(u16 a,u16 b,unsigned t){
    u32 i=(a|(u32(a)<<16))&0x07e0f81f,j=(b|(u32(b)<<16))&0x07e0f81f;
    i=(((32-t)*i+t*j)>>5)&0x07e0f81f;return u16(i|(i>>16));
}
void tint(int x,int y,int w,int h,u16 c,int a){
    for(int j=max(0,y);j<min(135,y+h);j++)for(int i=max(0,x);i<min(240,x+w);i++){
        auto& dst=screen[j][i];dst=lcd(blend(lcd(dst),c,a));
    }
}
void tiny(int x,int y,const char* s,u16 c){
    while(*s){
        auto p=strchr(alphabet,*s++);
        if(p)for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(letters[p-alphabet][i]&(1<<j))dot(x+i,y+j,c);
        x+=6;
    }
}
int letter(const char*& p){
    int a=u8(*p++);if(a<128)return a;
    int q=u8(*p++);if(a==208&&q==129)return 168;if(a==209&&q==145)return 184;
    return a==208?q+48:q+112;
}
int width(const char* p){int w=0;while(*p)w+=font[letter(p)].width;return w;}
void text(int x,int y,const char* p,u16 color=paper){
    while(*p){
        auto& g=font[letter(p)];
        for(int j=0;j<12;j++)for(int i=0;i<12;i++){
            int a=g.alpha[j*3+i/4]>>(i%4*2)&3;
            if(!a||unsigned(x+i)>=240||unsigned(y+j)>=135)continue;
            auto& dst=screen[y+j][x+i];dst=lcd(a==3?color:blend(lcd(dst),color,a*11));
        }
        x+=g.width;
    }
}
void mid(int x,int y,const char* s,u16 c=paper){text(x-width(s)/2,y,s,c);}
void center(int y,const char* s,u16 c=paper){mid(120,y,s,c);}
const char* num(int n){
    static char buf[12];char* p=buf+11;*p=0;
    do{*--p='0'+n%10;n/=10;}while(n>0);return p;
}
void digits(int x,int y,int n,u16 c){
    static const u16 bits[]={31599,11415,29671,29647,23497,31183,31215,29257,31727,31695};
    auto str=num(n);x-=int(strlen(str))*2;
    for(;*str;str++,x+=4){
        auto v=bits[*str-'0'];
        for(int j=0;j<15;j++)if(v&(1<<(14-j)))dot(x+j%3,y+j/3,c);
    }
}
void blit(const u16* src,int sw,int sh,int x,int y,int w,int h,u16 shade,int a,bool flip){
    if(!src)return;
    if(!w)w=sw;if(!h)h=sh;
    int dx=sw*256/w,dy=sh*256/h,left=x-w/2;
    for(int j=0;j<h;j++){
        int yy=y-h+j;if(unsigned(yy)>=135)continue;
        auto row=src+(j*dy>>8)*sw;
        for(int i=max(0,-left);i<min(w,240-left);i++){
            int u=(i*dx)>>8;u16 v=row[flip?sw-1-u:u];
            if(v)screen[yy][left+i]=lcd(a?blend(v,shade,a):v);
        }
    }
}
void stamp(int id,int x,int y,int w=0,int h=0,int=0,u16 shade=0,int a=0,bool flip=false){
    if(unsigned(id)>=size(sprites))return;
    auto s=sprites[id];blit(pixels+s.offset,s.w,s.h,x,y,w,h,shade,a,flip);
}
// A duration synchronizes a single action with a gameplay event. Continuous
// actions use their source timebase, including sub-tick time for 24/30 fps.
void animate(int id,int x,int y,int t,int slot=0,int duration=0,int w=0,int h=0,u16 shade=0,int a=0,bool flip=false){
    auto s=stripFor(id,slot);if(!s.count)return;
    int frac=page==Paused?0:int(accumulator*100);
    int frame=duration?clamp(t*s.count/duration,0,s.count-1):
        int(((unsigned(t)% (hz*s.count))*100+frac)*s.fps/(hz*100)%s.count);
    blit(filmFrame(s,frame),s.w,s.h,x,y,w,h,shade,a,flip);
}
void dialog(int x,int y,int w,int h){
    for(int r=0;r<3;r++)for(int c=0;c<3;c++){
        int dx=c==2?w-14:c*14,dy=r==2?h-12:r*12;
        int width=c==1?w-28:14,height=r==1?h-24:12;
        stamp(152+r*3+c,x+dx+width/2,y+dy+height,width,height);
    }
}
void panel(int x,int y,int w,int h,u16 base=slate){
    box(x+1,y+2,w,h,0x1061);box(x,y,w,h,base);
    edge(x,y,w,h,0x1081);box(x+2,y+1,w-4,1,blend(base,white,9));
    box(x+2,y+h-2,w-4,1,blend(base,0,9));
}
void header(const char* title,const char* footer){
    tint(0,0,240,135,0x1082,26);panel(3,2,234,17,0x3245);center(4,title,leaf);
    box(0,120,240,15,0x10a2);center(121,footer,cream);
}
void corners(int x,int y,int w,int h,u16 color){
    for(int i:{0,1})for(int j:{0,1}){
        int a=x+i*(w-1),d=y+j*(h-1);
        box(a-5*i,d,6,1,color);box(a,d-j*5,1,6,color);
    }
}
void titleMenu(){
    animate(a_loadbar_sprout,26,76,clockUI,0,0,20,20);
    animate(a_loadbar_zombiehead,212,80,clockUI,0,0,24,24);
    dialog(29,63,182,62);
    for(int j=-1;j<=1;j++){
        int k=(menu+j+menuSize)%menuSize;
        if(j==0){
            panel(46,86,148,17,0x5384);text(51,88,"<",gold);text(184,88,">",gold);
        }
        center(88+j*15,k==0&&user.resume?"Продолжить игру":modes[k],!j?white:0xc638);
    }
    tint(0,122,240,13,0,25);center(122,user.resume?"W/S  Выбор    Enter  Играть    R  Уровни":"W/S  Выбор     Enter  Играть     H  Помощь",cream);
    if(user.coins){stamp(79,9,15);text(17,2,num(user.coins),gold);}
    if(user.mute)text(205,2,"M   -");
}
void levelText(int x,int y,int level,u16 ink){
    text(x,y,num((level-1)/10+1),ink);text(x+6,y,"-",ink);text(x+10,y,num((level-1)%10+1),ink);
}
void listDraw(){
    header(modes[menu],"W/S  Выбор   Q/E  Лист   Enter  Старт   P  Назад");
    int n=maxLevels[menu];if(!menu)n=min(50,user.cleared+1);
    int start=clamp(option-2,0,max(0,n-5));
    for(int j=0;j<5&&j+start<n;j++){
        int k=j+start,y=21+19*j;
        panel(24,y,192,18,k==option?0x5365:slate);
        u16 color=k==option?gold:paper;
        text(32,y+2,num(k+1),color);
        if(menu<2){
            levelText(58,y+2,k+1,color);text(90,y+2,k==49?houses[5]:houses[k/10],color);
            text(160,y+2,num(waveCount[k]),cream);text(174,y+2,"волн");
            if(k<user.cleared)text(203,y+2,"+",leaf);
        }else if(menu==Survive||menu==Stand){
            text(55,y+2,houses[menu==Stand&&k==5?2:k%5],color);
            text(126,y+2,k>=10||(menu==Stand&&k==5)?"До поражения":k>=5?"Сложно":"Обычно");
        }else{
            text(62,y+2,menu==Mini?rules[k+1]:k==9?"До поражения":modes[menu],color);
            if(menu==Mini?(user.miniWins>>k)&1:(user.puzzleWins>>(k+(menu==Vase?0:10)))&1)text(201,y+2,"+",leaf);
        }
    }
}
void seedBar(){
    box(0,0,240,23,soil);box(0,1,240,1,0xc44a);box(0,21,240,1,0x2901);
    if(b.belt){
        for(int x=20-(b.ticks/4)%40;x<245;x+=40)stamp(161,x,21);
        box(0,2,30,19,soil);
    }
    stamp(78,15,14,14,14);box(2,14,26,7,0xfed2);digits(15,15,b.sun,0x18c1);
    int n=b.slots;
    if(b.rule==Whack||match()||b.rule==Aquarium){
        text(34,5,rules[b.rule],gold);text(157,5,num(b.rule==Aquarium?b.sun:b.score));
        text(184,5,"/");text(198,5,num(b.rule==Whack?b.waves:b.goal));return;
    }
    for(int i=0;i<n;i++){
        int x=30+i*21,p=cardId(i);
        box(x,2,20,19,0x2901);
        if(p>=0){
            if(b.rule==Brains){box(x+1,2,18,13,0x8c4e);stamp(49+p,x+10,15,12,13);}
            else stamp(101+p,x+10,15);
            box(x+1,15,18,6,0xff55);
            digits(x+10,15,price(i),price(i)>b.sun?0xc000:0x1080);
            if(b.cards[i]==COPY)edge(x+1,2,18,13,white);
            if(b.cool[i])tint(x,2,20,1+12*b.cool[i]/max(1,recharge[p]),0,22);
            else if(price(i)>b.sun)tint(x,2,20,13,0,14);
        }
        if(i==b.slot){edge(x-1,1,22,21,gold);edge(x,2,20,19,white);}
    }
    if(b.slots<=9){stamp(165,228,20);stamp(80,229,17);digits(228,17,b.slot+1,gold);}
}
void seedDraw(){
    tint(0,0,240,135,dark,27);seedBar();
    for(int i=0;i<49;i++){
        int x=3+(i%7)*18,y=25+i/7*15;
        box(x,y,17,14,i==seedCursor?0xbd29:0x41c5);
        stamp(i,x+8,y+14,14,14);
        if(!available(i))tint(x,y,17,14,0,24);
        if(find(b.cards,b.cards+b.slots,i)!=b.cards+b.slots)edge(x,y,17,14,leaf);
        if(i==seedCursor)edge(x-1,y-1,19,16,gold);
    }
    panel(131,25,107,106);
    mid(184,28,plants[seedCursor],leaf);
    animate(seedCursor,169,66,clockUI,0,0,23,23);stamp(78,192,60);text(201,47,num(cost[seedCursor]),gold);
    mid(184,67,houses[b.field],white);
    mid(184,80,"Q/E  Слот   R  Авто");
    mid(184,94,"Enter  Заменить");
    stamp(163,184,127,99,18);mid(184,111,"Пробел  В бой!",gold);
}
int floorY(int r,int c){
    if(roof())return 44+r*17+max(0,5-c)*3;
    return pool()?42+r*17:46+r*20;
}
void shadow(int x,int y,int w){
    tint(x-w/2,y-2,w,2,0,12);tint(x-w/2+2,y-3,w-4,1,0,9);
}
int worn(int hp,int full){return hp*3<full?27:hp*3<full*2?25:0;}
void plantDraw(int r,int c){
    auto& t=b.cells[r][c];int x=X(c),y=floorY(r,c);
    if(t.ice){animate(p_icetrail,x,y,0);if(c%3==0)animate(p_icesparkle,x,y+7,b.ticks);}
    if(t.crater)stamp(150,x,y);
    if(t.grave)stamp(83,x,y);
    if(t.vase)stamp(84+((c+r)%5==0?(t.vase>0?1:2):0),x,y);
    if(art()&&pattern(r,c)>=0&&t.type!=pattern(r,c)){
        stamp(pattern(r,c),x,y,15,15,0,white,16);corners(x-10,y-18,21,18,gold);
    }
    if(t.base>=0)animate(t.base,x,y+1,b.ticks,0,0,20,11);
    int id=t.type;
    if(id>=0){
        int dy=t.base==POT?5:t.base==LILY?2:0;
        shadow(x,y,16);
        auto s=sprites[id];int w=s.w,h=s.h;
        if(id==COB)x+=10;
        int slot=0,time=b.ticks+((r+c)&1)*9,duration=0;
        if(t.asleep)slot=2;
        else if(id==NUT||id==TALL||id==GARLIC)slot=worn(t.hp,HP(id));
        else if(id==MINE&&t.age<281){
            if(t.age<261){slot=4;h=7;}else{slot=3;time=t.age-261;duration=20;}
        }else if(id==SUNSH&&t.age>=1800){
            w=16;h=19;slot=t.age<1820?4:3;time=t.age-1800;
        }else if(id==PEPPER||id==CHERRY||id==DOOM||id==BLOW){slot=1;time=t.age;duration=16;}
        else if(id==CHOMP&&t.wait){slot=t.anim?1:t.wait>710?3:2;if(t.anim){time=15-t.anim;duration=15;}}
        else if(id==COB&&t.wait&&!t.anim)slot=t.wait>38?3:4;
        else if(id==MAGNET&&!t.anim&&t.wait>5)slot=3;
        else if(id==SHY){
            for(auto& z:b.zombies)if(z.hp>0&&abs(z.row-r)<=1&&abs(z.x-x)<29){slot=3;break;}
        }
        if(t.anim&&!slot&&!t.asleep){
            slot=1;duration=id==COB?30:id==MAGNET||id==GOLD?15:id==SPIKE||id==ROCK||id==GLOOM||id==FUME?16:20;
            time=duration-t.anim;
            if(id==SPLIT&&target(r,x,true))slot=3;
        }
        if(id==CACTUS){
            auto z=target(r,x,false,true);if(z&&flying(*z)){slot=t.anim?4:3;h+=5;}
        }
        if(b.rule==Big){w+=4;h+=4;}
        if(id==LAMP)animate(p_lanternshine,x,y+10,b.ticks);
        animate(id,x,y-dy,time,slot,duration,w,h,0x5274,t.asleep?8:0);
        if(t.asleep)animate(a_z,x+6,y-h+2,b.ticks,0,0,7,9);
        if(t.hp<HP(id)/2){box(x-6,y-1,12,2,0x4000);box(x-6,y-1,t.hp*12/HP(id),2,red);}
        if(id==COB&&!t.wait)corners(x-17,y-18,34,18,gold);
        if(id==CHOMP&&t.wait>120)digits(x,y-12,t.wait/20,white);
    }
    if(t.armor)animate(PUMPKIN,x,y,b.ticks,worn(t.armor,4000),0,21,10);
    if(t.ladder){box(x-5,y-14,2,15,cream);box(x+4,y-14,2,15,cream);for(int a=2;a<14;a+=4)box(x-4,y-a,9,1,cream);}
}
void enemy(const Zombie& z){
    if(b.rule==Invisible&&!z.hit&&!z.cold&&!z.stun)return;
    int r=z.row,x=int(z.x),y=floorY(r,colAt(x)),kind=z.type;
    int time=z.cold?z.age/2:z.age,slot=0,duration=0;
    if(kind==DIGGER&&!z.phase){animate(p_diggertunnel,x,y+12,time);animate(a_zombie_digger,x,y,time);return;}
    if(kind==SNORKEL&&hidden(z)){animate(a_zombie_snorkle,x,y,time);return;}
    if(kind==BOSS){
        int phase=z.age%200;
        y=clamp(y+24,98,133);
        slot=worn(z.hp,durability[BOSS]);
        if(z.age<40){slot=10;time=z.age;duration=40;}
        else if(z.age<90){slot=3;time=z.age-40;duration=50;}
        else if(phase<40){slot=5+r;duration=40;time=phase;}
        else if(phase>=150&&phase<180){slot=12+min(3,r);duration=30;time=phase-150;}
        else if(b.budget>0){slot=21-r;}
        y=max(y,26+int(stripFor(a_zombie_boss,slot).h));
        animate(a_zombie_boss,x-6,y,time,slot,duration,0,0,z.cold?0x3e9f:white,z.hit?18:z.cold?12:0);
        if(z.age>=90&&phase>=40&&phase<150&&!b.budget)
            animate(a_zombie_boss_driver,x-13,y-48,z.age,z.hit?4:0);
        box(163,25,69,4,0);box(164,26,67*z.hp/durability[BOSS],2,red);return;
    }
    shadow(x,y,14);
    if(!z.guard&&(kind==CONE||kind==BUCKET||kind==DOOR))kind=0;
    if(z.action)slot=1;
    if(kind==CONE||kind==BUCKET||kind==DOOR)slot+=worn(z.guard,shields[kind]);
    if(kind==PAPER&&z.angry)slot=z.stun?5:z.action?4:3;
    if(kind==BALLOON&&z.phase)slot=z.stun?3:z.action?1:4;
    if(kind==BUNGEE){
        y-=max(0,z.action-22);box(x,21,1,max(0,y-39),paper);
        slot=z.action>22?0:z.action>8?1:3;
    }
    if(kind==JACK)slot=z.action>0&&z.action<17?3:0;
    if(kind==GIANT&&z.gun){slot=3;duration=22;time=22-z.gun;}
    else if(kind==GIANT&&z.action){duration=34;time=z.action;}
    if(kind==IMP&&z.age<16){slot=z.age<10?3:4;x+=max(0,10-z.age)*9;y-=max(0,25-abs(z.age-5)*5);}
    if(kind==LADDER)slot=z.metal?(z.action?4:0):z.stun?5:z.action?1:3;
    if(kind==CATAPULT&&x<185&&z.gun<12&&z.age%50>=26){slot=1;time=z.age%50-26;duration=24;}
    if(kind==DIGGER)slot=z.stun?4:z.action?1:3;
    if(kind==DANCE&&!z.action)slot=z.age<24?3:z.age%160<40?4:z.age%160<63?5:0;
    if((kind==POLE||kind==DOLPHIN)&&z.phase){
        if(z.stun&&z.stun<=10){slot=3;duration=10;time=10-z.stun;x+=z.stun*23/10;y-=12-abs(z.stun-5)*2;}
        else slot=z.action?1:4;
    }
    if(kind==POGO&&z.phase)slot=z.action?1:3;
    if(kind==POGO&&!z.phase)y-=abs(z.age%16-8);
    if(flying(z))y-=5;
    auto sp=stripFor(49+kind,slot);int w=sp.w,h=sp.h;
    if(z.mini){w=w*2/3;h=h*2/3;}
    if(wet(r)&&kind!=BOSS)y+=2;
    if(!r&&kind!=BUNGEE&&y-h<23){
        int height=max(12, floorY(0,colAt(x))-20);
        w=max(1,w*height/max(1,h));h=height;y=23+height;
    }
    animate(49+kind,x,y,time,slot,duration,w,h,z.ally?0xd21f:z.cold?0x36ff:white,
        z.hit?20:z.ally||z.cold?11:0,z.ally||(kind==DIGGER&&z.phase)||(kind==YETI&&z.phase)||(b.rule==Aquarium&&z.phase));
    if(kind==FLAG)animate(a_zombie_flagpole,x-7,y-8,time);
    if(z.stun&&z.cold)animate(p_icetrapzombie,x,y+7,b.ticks);
    else if(z.stun>22)stamp(92,x,y-h+5);
    if(kind==GIANT&&z.angry)box(x-9,y-h+9,4,2,0xf800);
    if(b.rule==War||b.rule==War2)stamp(kind==CONE?NUT:PEA,x-3,y-h+13,13,13,0,0,0,true);
}
void fog(){
    if(b.field!=3||b.wind||b.flash)return;
    int start=campaign()?max(3,7-(b.level-30)/2):4;
    int front[135];fill_n(front,135,X(start)-12);
    for(int r=0;r<b.rows;r++)for(int c=0;c<9;c++)if(b.cells[r][c].type==LAMP){
        int cy=floorY(r,c)-9;
        for(int y=max(23,cy-36);y<min(128,cy+37);y++)
            front[y]=max(front[y],X(c)+int(sqrtf(36*36-(y-cy)*(y-cy))*1.3f));
    }
    for(int y=23;y<128;y++)for(int x=front[y];x<240;x++){
        int f=mist[(y+7)%44][(x+b.ticks/5)%96];
        int g=mist[(y+28)%44][(x+45+b.ticks/8)%96];
        int alpha=clamp((x-front[y])*2+f/2-9,0,30);
        u16 cloud=blend(0x5b70,0xdf3e,min(32,(f+g)/2));
        auto& dst=screen[y][x];dst=lcd(blend(lcd(dst),cloud,alpha));
    }
}
void boardDraw(){
    if(pool())for(int i=0;i<5;i++)animate(p_poolsparkly,40+39*i,103,b.ticks);
    for(int r=0;r<b.rows;r++){
        int y=floorY(r,0);
        if(!lane(r)){if(b.rule==Unsod)tint(26,y-19,190,20,0x69e4,25);continue;}
        if(b.mowers[r]==1)stamp(75+(roof()?2:wet(r)?1:0),16,y);
        else if(b.mowers[r]){
            animate(p_mowercloud,b.mowers[r]-10,y+13,b.ticks);
            animate(roof()?a_roofcleaner:wet(r)?a_poolcleaner:a_lawnmower,b.mowers[r],y,b.ticks,0,0,21,17);
        }
        if(b.brains[r])stamp(81,15,y);
        if(b.rule==Portal&&r!=2){
            int x=X(r<2?3:5);
            animate(r<2?a_portal_circle:a_portal_square,x,y,b.ticks,0,0,19,21);
            animate(r<2?p_portalcircle:p_portalsquare,x,y+9,b.ticks);
        }
        for(int c=0;c<9;c++)plantDraw(r,c);
        for(auto& z:b.zombies)if(z.hp>0&&z.row==r)enemy(z);
    }
    for(auto& s:b.shots)if(s.life){
        int y=floorY(clamp(int(s.y+.5f),0,b.rows-1),colAt(s.x))-7;
        if(s.target>=0)y-=min(15,int(abs(b.zombies[s.target].x-s.x)*.35f));
        if(s.kind==10||s.kind==11){
            animate(s.kind==10?p_fireball_trail:p_iceball_trail,int(s.x)+9,y+13,b.ticks);
            animate(s.kind==10?a_zombie_boss_fireball:a_zombie_boss_iceball,int(s.x),y+7,b.ticks);
        }else if(s.kind==2)animate(a_firepea,int(s.x),y,b.ticks,0,0,11,7);
        else if(s.kind>=20)animate(s.kind-20,int(s.x),y+5,b.ticks);
        else stamp(s.kind==12?93:87+s.kind,int(s.x),y+(s.kind>=10&&s.kind<=11?8:0),0,0,0,0x2dff,s.kind==12?17:0);
    }
    for(auto& f:b.effects)if(f.life){
        int duration=f.id>>16,slot=(f.id>>8)&255,id=f.id&255,x=f.x;
        if(!duration){duration=12;x=X(x);id=id==2?p_planting:id==1?p_powie:p_zombiehead;}
        int time=duration-f.life+(page==Win?over:0);
        if(time>=duration)continue;
        int y=floorY(f.y,colAt(x));
        if(id>=motionCount)y+=stripFor(id,slot).h/2-(id==p_planting||id==p_plantingpool?1:id>=p_zombiearm&&id<=p_zombietrafficcone?22:12);
        if(id==a_zombie_boss)y=clamp(y+24,88,133);
        if(id==a_coffeebean)y-=8;
        animate(id,x,y,time,slot,duration);
    }
    if(b.storm){
        if(!b.flash)tint(0,22,240,113,0,13);
        for(int i=0;i<12;i++)animate(i%3?a_rain_splash:a_rain_circle,(i*53+10)%240,41+i*31%88,b.ticks+i%2*4,0,0,12,8);
    }
    fog();if(b.freeze)tint(0,22,240,113,0x259f,9);
    if(b.flash)tint(0,22,240,113,white,b.flash*2);
    for(auto& d:b.drops)if(d.life){
        int y=floorY(0,colAt(d.x))+int(d.y*(pool()||roof()?17:20))-3;
        animate(d.value>0?a_sun:d.value==-1000?a_diamond:d.value==-50?a_coin_gold:a_coin_silver,int(d.x),y,b.ticks);
    }
    int x=X(b.col),y=floorY(b.row,b.col);
    tint(x-10,y-18,21,19,white,5);
    corners(x-11,y-20,23,22,0);corners(x-10,y-19,21,20,b.cannon>=0?red:gold);
    if(match()&&b.held>=0)edge(X(b.held%9)-10,floorY(b.held/9,b.held%9)-19,21,20,white);
    seedBar();
    tint(0,128,240,7,0,21);
    if(campaign()){digits(6,129,(b.level-1)/10+1,paper);box(11,131,3,1,gold);digits(20,129,(b.level-1)%10+1,paper);}
    else digits(10,129,b.round+1,gold);
    if(b.rule==Vases||b.rule==Brains||match()||b.rule==Aquarium||b.rule==Slot){
        stamp(79,187,135,7,7);digits(207,129,user.coins,gold);
    }else{
        box(137,129,99,5,dark);box(138,130,min(b.wave,b.waves)*97/b.waves,3,leaf);
        for(int i=10;i<=b.waves;i+=10)box(137+97*i/b.waves,128,2,6,red);
        digits(112,129,b.wave,white);digits(128,129,b.waves,cream);box(118,131,3,1,paper);
    }
    if(user.fast)tiny(30,128,"X2",gold);
    if(!b.planning&&b.ticks<34&&b.rule==Normal){
        animate(a_startreadysetplant,120,88,b.ticks,0,34);
    }else if(b.planning||b.ticks<34){
        tint(36,58,168,17,0,22);
        center(60,b.planning?"Пробел - начать оборону":b.rule!=Normal?rules[b.rule]:"На старт. Внимание. Сажай!",gold);
    }
    if(b.wave==b.waves&&hintTime&&b.budget>0)animate(a_finalwave,120,86,max(0,38-hintTime),0,38);
    if(b.ticks<95&&!b.planning){
        const char* tip=b.rule==Brains?"Съешь мозги слева во всех рядах":
            b.rule==Vases?"Enter  Разбить вазу или посадить":
            b.rule==Whack?"Enter  Ударить зомби у курсора":
            bowling()?"Enter  Бросок из первых трёх столбцов":
            b.rule==Slot?"Пробел  Автомат за 25. Цель: 2000":
            b.rule==Aquarium?"Enter  Вода: купить. Берег: кормить":
            match()?"Enter  Собери 75 троек":
            campaign()&&b.level==1?"Enter  Посади горохострел на траве":
            campaign()&&b.level==2?"Сначала посади подсолнух":
            campaign()&&b.level==11?"Ночью бери бесплатные спорогрибы":
            campaign()&&b.level==21?"Посади кувшинку на воду":
            campaign()&&b.level==41?"На крыше стреляй капустой":nullptr;
        if(tip){tint(16,109,208,15,0,25);center(110,tip,cream);}
    }
}
void draw(){
    memcpy(screen,bg,sizeof screen);
    if(page==Play||page==Paused||page==Win||page==Loss)boardDraw();
    switch(page){
    case Home:titleMenu();break;
    case List:listDraw();break;
    case Seeds:seedDraw();break;
    case Play:break;
    case Paused:{
        tint(0,0,240,135,0,15);panel(44,14,152,106);
        center(20,"Пауза",leaf);
        const char* labels[]={"Продолжить","Сохранить и выйти","Начать заново","Управление","Покинуть поле"};
        for(int i=0;i<5;i++){if(sel==i)box(49,36+15*i,142,14,0x4325);center(37+15*i,labels[i],i==sel?gold:paper);}
        break;
    }
    case Win:case Loss:{
        if(page==Loss){
            tint(0,0,240,135,0,21);
            animate(a_zombieswon,120,104,min(45,over),31,50);
            center(113,"Enter  Ещё раз      P  В меню",cream);break;
        }
        if(b.rule==DrZ&&over<107){
            animate(p_bossexplosion,186,95,over);break;
        }
        tint(0,0,240,135,0,15);panel(23,27,194,81);
        center(33,page==Win?(b.rule==DrZ?"Зомбосс повержен!":"Победа!"):"Зомби съели твои мозги!",page==Win?leaf:red);
        if(page==Win&&b.kind==Adventure&&b.level<50&&unlock(b.level+1)>unlock(b.level)){
            int id=unlock(b.level+1)-1;stamp(id,65,68);mid(133,52,plants[id],gold);
        }else{stamp(79,93,66);text(105,53,num(user.coins),gold);}
        center(73,page==Loss?"Enter  Ещё раз":b.level==maxLevels[b.kind]?"Enter  В меню":"Enter  Дальше",white);
        center(89,"P  В меню");break;
    }
    case Garden:
        panel(0,0,240,21,0x2224);text(4,4,"Сад дзен",leaf);stamp(79,199,17);text(208,4,num(user.coins),gold);
        for(int i=0;i<32;i++){
            auto p=user.pots[i];int x=44+(i%8)*23,y=44+i/8*24;
            if(p.type){
                animate(POT,x,y,clockUI,3,0,16,10);
                animate(p.stage?p.type-1:a_zengarden_sprout,x,y-5,clockUI,0,0,10+p.stage*3,10+p.stage*3);
                if(!p.water)dot(x,y-2,0x07ff);
            }
            if(gardenIndex==i)corners(x-11,y-19,23,21,0xfde0);
            if(clockUI-toolTime<28&&toolPot==i)animate(toolId,x+7,y-6,clockUI-toolTime,0,28);
        }
        animate(a_stinky,15+abs(clockUI/2%400-200),121,clockUI,0,0,0,0,0,0,clockUI/2%400>=200);
        box(0,121,240,14,dark);center(121,"Enter  Полив    E  Удобрение 50    X  Продать");break;
    case Shop:{
        panel(0,0,240,19,0x3245);text(12,3,"Магазин Дейва",leaf);
        animate(a_crazydave,40,130,over,over<18?3:hintTime?5:over<55?1:0,over<18?18:0);
        box(0,120,240,15,0x10a2);center(121,"W/S  Товар     Enter  Купить     P  В меню",cream);
        stamp(79,182,17);text(192,4,num(user.coins),gold);
        for(int i=0;i<5;i++){
            int j=clamp(sel-2,0,6)+i,y=20+i*20;
            panel(84,y,154,19,j==sel?0x4384:slate);
            stamp(!j?101:j==10?33:39+j,95,y+17,16,16);
            text(107,y+3,!j?"Доп. ячейка":j==10?"Росток в сад":plants[39+j]);
            text(202,y+3,shopPrice(j)?num(shopPrice(j)):"Есть",gold);
        }
        break;
    }
    case Book:{
        header("Альманах","Пробел  Текст   Enter  Анимации   R  Дейв");
        int first=bookIndex<49?0:49,last=first?75:49;
        for(int i=first;i<last;i++){
            int x=14+(i-first)%8*16,y=first?40+(i-first)/8*22:34+(i-first)/8*14;
            stamp(i,x,y,13,first?19:13);
            if(i==bookIndex)edge(x-8,y-(first?20:14),16,first?21:15,gold);
        }
        int n=bookIndex-first;panel(138,23,99,91);mid(187,27,first?names[n]:plants[n],leaf);
        animate(bookIndex,187,82,clockUI,0,0,first?26:31,first?38:31);
        if(first){text(149,92,"Жизнь");text(190,92,num(durability[n]+shields[n]),gold);}
        else{stamp(162,186,106);digits(192,96,cost[n],dark);}
        break;
    }
    case Article:{
        bool awardPage=article>=75;
        header(awardPage?"Достижения Android":article<49?plants[article]:names[article-49],"W/S  Лист     Q/E  Дальше    P  Назад");
        stamp(164,120,120,238,101);
        box(7,23,226,94,paper);
        const char* p=copyText.lines;
        for(int j=0;j<8&&p<copyText.lines+509&&*p;j++){
            text(11,24+j*11,p,j?dark:soil);p+=strlen(p)+1;
        }
        digits(208,111,leafIndex+1,soil);box(214,113,3,1,soil);digits(222,111,copyText.pages,soil);
        if(awardPage)digits(17,111,article-74,soil);
        break;
    }
    case Speaking:{
        tint(0,0,240,135,0,12);
        int pose=over>62?0:copyText.pose;
        if(talkIndex==line2310&&over>=18)pose=7;
        animate(a_crazydave,45,128,over,pose);
        dialog(83,7,155,111);
        const char* p=copyText.lines;
        int y=59-min(8,int(copyText.pages))*6;
        for(int j=0;j<8&&p<copyText.lines+509&&*p;j++){
            mid(160,y+12*j,p,cream);p+=strlen(p)+1;
        }
        box(0,120,240,15,dark);
        center(121,afterTalk==Book?"A/D  Реплика    Q/E  Лист     P  Назад":"Enter  Дальше      Пробел  Пропустить",gold);
        break;
    }
    case Digging:
        for(int r=1;r<=3;r++)plantDraw(r,2);
        corners(X(b.col)-11,floorY(b.row,b.col)-20,22,20,gold);
        stamp(80,X(b.col)+7,floorY(b.row,b.col)-5);
        box(0,0,240,22,soil);center(4,"WASD  Выбери растение     X  Выкопай",gold);
        break;
    case Letter:
        tint(0,117,240,18,0,26);center(119,"Enter  Дальше      P  В меню",gold);break;
    case Theater:{
        header(actor<motionCount?"Анимации":"Эффекты","A/D  Модель    W/S  Действие    P  Назад");
        if(!readDirectory(actor))break;
        auto s=stripFor(actor,actionSlot);
        mid(120,21,directory.name,cream);
        int scale=min(5,min(174/max(1,int(s.w)),80/max(1,int(s.h))));
        int w=scale?s.w*scale:s.w*3/4,h=scale?s.h*scale:s.h*3/4;
        animate(actor,120,75+h/2,over,actionSlot,0,w,h);
        text(5,42,num(actor+1),gold);text(5,59,num(actionSlot+1),leaf);
        text(210,42,num(s.count),cream);text(210,59,num(s.fps),white);text(209,71,"fps",white);
        break;
    }
    case Achievements:{
        header("Достижения","W/S  Список   Пробел  Каталог Android   P  Назад");
        const char* labels[]={"Первый газон","Ночная смена","Пора купаться","Сквозь туман","На крыше","Победить Зомбосса","Уничтожить 100 зомби","Собрать 10 000 солнца","Выиграть 25 раз","Вырастить цветок"};
        for(int i=0;i<5;i++){
            int k=clamp(sel-2,0,5)+i,y=21+i*19;
            panel(15,y,210,18,k==sel?0x4365:slate);text(25,y+3,labels[k]);text(205,y+3,(user.awards>>k)&1?"+":"-",gold);
        }
        break;
    }
    case Quit:case Confirm:
        panel(13,37,214,58);center(44,page==Quit?"Выйти в BinDeck?":"Заменить сохранённую игру?",gold);
        mid(76,70,"Нет",!sel?leaf:white);mid(164,70,"Да",sel?leaf:white);break;
    case Help:{
        header(sel?"Специальные режимы":"Управление","Q/E  Страница    Enter  Назад");
        const char* labels[]={"WASD  Клетка      1-0 или Q/E  Семена","Enter  Посадить или выбрать     X  Лопата","Пробел  Сбор или старт после выбора","T  Автосбор     F  Скорость     M  Звук","P  Пауза, сохранение и выход","Днём грибы спят. Разбуди их кофе.","Для воды нужны кувшинки, для крыши горшки."};
        const char* extra[]={"Боулинг: бросай слева, в столбцах 1-3.","Вазы: разбивай, сажай и зачисти поле.",
            "Я, зомби: ставь зомби справа от растений.","Три в ряд: выбери двух соседей по очереди.",
            "Аквариум: в воде купи зомби за 100.","На берегу покорми за 5. Накопи 1000.",
            "Пушка: Enter на ней, потом на цели."};
        for(int i=0;i<7;i++)center(23+13*i,sel?extra[i]:labels[i],i<5?paper:leaf);break;
    }
    }
    if(hintTime||saveError){tint(44,95,152,15,0,28);center(96,saveError?"Ошибка записи LAWN.SAV":hint,gold);}
}
