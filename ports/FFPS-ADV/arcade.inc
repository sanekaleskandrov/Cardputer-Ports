struct Mini{
    int id,round,score,tries,x,y,target,health,mark,lane,level,ammo,hit[4];
    float time,delay,shot,sy,py,speed,car[4],flight;
    u8 field[20][20];
}a;
int tri(int t,int n){t=wrap(t,n*2);return t<n?t:2*n-t;}
bool closeTo(int x,int y,int range){return x>=y-range&&x<=y+range;}
void pizza(){
    a={};a.x=89;a.y=78;a.py=54;a.round=1;a.ammo=6;enter(Retro);music(170);
}
void feeding(unsigned t,unsigned keys,float dt){
    if(page==Retro){if(t&ok){enter(Recipe);play(168);}return;}
    if(page==Recipe){
        if(dx(t)||dy(t))menu^=1;
        if(t&ok){enter(menu?Feed:Design);play(168);}
        return;
    }
    if(page==Design){
        menu=wrap(menu+2*dy(t),6)^bool(dx(t));
        if(t&Hand){a.mark^=1<<menu;play(254);}
        if(t&Start){enter(Recipe,1);play(168);}
        return;
    }
    a.x=clamp(a.x+dx(keys)*max(1,int(dt*83)),16,116);
    a.py=clamp(a.py+dy(keys)*dt*84,0.f,88.f);a.y=24+int(a.py);
    if(a.x<=56&&!a.ammo){a.ammo=6;play(165);}
    if(t&ok&&a.shot<=0&&a.ammo){a.ammo--;a.shot=a.x+9;a.sy=a.y;play(163);}
    int block=20+tri(int(age*85),94);
    if(a.shot>0){
        float old=a.shot;a.shot+=dt*175;
        if(a.round>=3&&old<166&&a.shot>=166&&closeTo(a.sy,block,15)){a.shot=0;play(166);}
        if(a.shot>=206){
            for(int j=0;j<4;j++)if(closeTo(a.sy,27+27*j,12)&&a.hit[j]<a.round){
                a.hit[j]++;a.score+=100;play(164);break;
            }
            a.shot=0;
        }
    }
    if(a.score>=a.round*(a.round+1)*200){
        a.round++;for(auto& n:a.hit)n=0;
        a.ammo=6;play(168);
    }
    if(a.round>4||t&Action){enter(Intro);music(28);speak(27);}
}
void drawFeed(){
    if(page==Retro){backdrop(2804);if(int(age*2)%3!=2)sprite(2950,120,123);return;}
    if(page==Recipe){backdrop(2805);mid(1947,18,18,75,68+21*menu);return;}
    if(page==Design){
        backdrop(2806);
        constexpr int tx[]={43,53,40,47,41,43},ty[]={61,68,72,71,60,60};
        for(int j=0;j<6;j++){
            int x=125+j%2*39,y=59+j/2*16;
            if(a.mark>>j&1){image(2893+j,tx[j],ty[j]);border(x,y,37,14,mint);}
            if(menu==j){border(x-1,y-1,39,16,gold);image(1594,x+28,y+9,8,12);}
        }
        return;
    }
    backdrop(2807);
    constexpr int rounds[]={1824,1828,1835,1842};
    mid(rounds[a.round-1],44,10,92,23);smallNum(230,12,a.score);
    for(int j=0;j<a.ammo;j++)mid(1947,18,18,28+19*(j%2),21+19*(j/2));
    if(!a.ammo)mid(1521,27,15,76,41);
    if(a.round==1&&age<6){
        tiny(13,96,"MOVE WASD");tiny(13,107,"THROW");tiny(13,115,"SPACE");
    }
    for(int j=0;j<4;j++)if(a.hit[j]<a.round){
        sprite(2951+j%2,206,27+j*27);
        if(a.round>1)smallNum(226,24+j*27,a.round-a.hit[j]);
    }
    if(a.round>=3)mid(1924,23,29,166,20+tri(int(age*85),94));
    mid(a.shot>0?1854:int(age*6)%2?1852:1850,21,28,a.x,a.y);
    if(a.shot>0)mid(1947,18,18,a.shot,a.sy);
}
void beginArcade(int i){
    a={};a.id=i;a.x=1;a.y=1;a.time=27;a.tries=3;a.py=58;a.health=4;
    for(int j=0;j<4;j++)a.car[j]=220+63*j;
    enter(Arcade);speak(-1);music(i==18?42:i==19?34:i==35?217:i==34?212:i==54?230:215);
    if(i==18){
        a.x=a.y=10;a.time=60;
        for(int y=0;y<20;y++)for(int x=0;x<20;x++){
            if(x==10&&y==10)continue;
            if(roll(7)==0){a.field[y][x]=1+roll(15);a.target++;}
        }
        for(int j=0;j<3;j++){
            auto& c=a.field[3+j*5][16-j*6];
            if(c)a.target--;
            c=16+j;
        }
    }
    if(i==29){speak(197);a.time=12;}
    if(i==54){a.level=r.puppet;a.target=roll(4);a.time=18;}
}
void endGame(){
    r.rating+=a.score;r.cash+=100*(r.rating/1000-(r.rating-a.score)/1000);
    if(r.lore==7)s.certs|=32;
    enter(Score);save();music(-1);play(a.score?167:227);
}
void secret(){
    enter(Secret);music(a.id==19?38:20);a.x=10;a.y=88;
}
void arcade(unsigned t,unsigned keys,float dt){
    if(page==Score){if(t&ok)plan();return;}
    if(page==Secret){
        if(a.id==19){
            a.x=clamp(a.x+dx(keys)*max(1,int(80*dt)),8,230);
            a.y=clamp(a.y+dy(keys)*max(1,int(80*dt)),24,107);
            if(t&ok&&a.x>147&&a.y<70){play(40);a.level++;if(a.level>=2){r.lore|=2;a.score+=5000;endGame();}}
        }else if(t&ok){r.lore|=a.id==18?1:4;a.score+=5000;endGame();}
        return;
    }
    if(t&Use){endGame();return;}
    int i=a.id;a.time-=dt;a.delay-=dt;
    if(i==18){
        int h=dx(t),v=h?0:dy(t),x=a.x+h,y=a.y+v;
        int edge=h<0?1:h>0?2:v<0?4:8;
        if((h||v)&&unsigned(x)<20&&unsigned(y)<20&&(!(mazeWalls[20*a.y+a.x]&edge)||a.flight>0)){
            a.x=x;a.y=y;auto& c=a.field[y][x];
            if(c>=16){a.level=c-15;a.flight=c==18?8:0;a.delay=8;play(47);}
            if(c&&c<=15){a.target--;a.score+=100;a.time+=.7f;play(43+roll(4));}
            c=0;
            if(a.delay>0&&a.level==2)for(int py=max(0,y-1);py<=min(19,y+1);py++)
                for(int px=max(0,x-1);px<=min(19,x+1);px++){
                    auto& fruit=a.field[py][px];
                    if(fruit&&fruit<16){a.target--;a.score+=100;fruit=0;}
                }
            if(a.delay>0&&a.level==1)repeat=.068f;
        }
        a.flight-=dt;
        if(!a.target){r.maze=min(3,r.maze+1);if(r.maze==3){secret();return;}endGame();return;}
    }else if(i==19||i==35){
        a.py=clamp(a.py+dy(keys)*dt*111,20.f,111.f);
        if(i==19&&age>18&&a.py>101){secret();return;}
        if(i==35&&(keys&ok)&&a.shot<=0){a.shot=42;a.sy=a.py;play(223);}
        if(a.shot>0){a.shot+=dt*185;if(a.shot>239)a.shot=0;}
        for(int j=0;j<4;j++){
            float& x=a.car[j];int y=28+24*j;
            x-=dt*(68+7*j+age*2);
            if(a.shot>0&&closeTo(x,a.shot,18)&&closeTo(y,a.sy,12)){
                x=-15;a.shot=0;a.score+=300;play(221);
            }
            if(closeTo(x,29,17)&&closeTo(y,a.py,12)&&a.delay<=0){
                a.health--;a.delay=1;play(36);
            }
            if(x< -12){x=245+roll(180);a.score+=100;}
        }
    }else if(i==54){
        a.lane=wrap(a.lane+dy(t),4);a.x=int(age*38)%220;
        if(t&ok&&a.x>135&&a.lane==a.target){
            a.score+=500;play(257);
            if(r.puppet>=3){secret();return;}
            r.puppet++;endGame();return;
        }
    }else if(i==8){
        a.x=wrap(a.x+dx(t),5);a.y=wrap(a.y+dy(t),3);
        if(t&ok&&!a.field[a.y][a.x]){
            a.field[a.y][a.x]=1;a.tries--;a.score+=100*(1+roll(10));play(190);
        }
    }else if(i==29){
        if(t&ok&&!a.mark){
            a.mark=1;a.score=500;
            if(!roll(5)){int id=199+roll(3);speak(id);a.time=clips[id].size/8000.f+1;}
            else{speak(202);a.time=3;}
        }
    }else if(i==53){
        if(t&ok){
            r.prize++;a.tries=0;a.score=100;play(198);
            if(r.prize==10){r.items[58]=1;a.score+=5000;}
            else if(r.prize%3==0){r.gear|=2;a.score+=500;}
        }
    }else if(i==36||i==37){
        a.target=tri(int(age*5),10);
        if(t&ok){a.score=a.target*(i==36?500:1000);a.tries=0;play(i==36?115:255);}
    }else if(i==33){
        if(t&ok&&a.delay<=0){
            a.delay=.16f;a.level++;a.score+=100;play(216);
            if(a.level>=20){a.score+=5000;a.tries=0;}
        }
        a.time=min(a.time,9.f-age);
    }else if(i==51){
        a.speed=max(0.f,a.speed-dt*28);
        if(t&ok){a.speed+=7;play(231);}
        a.score=max(a.score,int(a.speed)*50);
        if(a.speed>=100||age>=12)a.tries=0;
    }else if(i==0||i==45){
        a.target=tri(int(age*(i==0?62:93)),100);
        if(t&ok&&a.delay<=0){
            a.delay=.4f;a.tries--;a.score+=a.target*10;play(190);
        }
    }else{
        a.target=i==47?76+tri(int(age*62),88):120;
        if(a.flight>0){
            a.flight-=dt;
            if(a.flight<=0){
                bool hit=closeTo(a.x,a.target,i==34?14:i==32?12:23);
                if(hit){a.score+=i==34?250:i==32?2000:1000;play(i==34?214:189);}
                else play(192);
                if(i!=34)a.tries--;
            }
        }else{
            a.x=18+tri(int(age*(i==34?148:110)),204);
            if(t&ok){a.flight=.32f;play(i==34?213:188);}
        }
    }
    if(a.time<=0||!a.tries||a.health<=0)endGame();
}
void drawArcade(){
    int i=a.id;
    if(page==Secret){
        if(i==19){
            fill(0,0,W,H,0x0981);image(1178,108,5,111,72);image(a.level?1195:1196,161,29,40,21);
            mid(1174,12,23,a.x,a.y);
        }else{
            backdrop(i==18?1350:1349);fit(i==18?40:2435,166,118);
            if(i==18)center(122,"I HAVE HIM. FOLLOW ME.",gold);
        }
        return;
    }
    if(page==Score){
        backdrop(2818);helpy(213,132);
        num(105,59,r.rating,white);
        if(int(age*2)%3!=2)sprite(2953,120,127);
        return;
    }
    if(i!=18&&i!=19&&i!=54)backdrop(i==8?2817:i==33?2819:1509);
    if(i==18){
        int sy=clamp(a.y*11-54,0,90);
        image(3039,0,-sy,240,135,true);image(3040,0,135-sy);
        for(int y=0;y<20;y++)for(int x=0;x<20;x++){
            int p=7+119*x/10,q=7+89*y/8-sy,v=a.field[y][x];
            if(v)sprite(3040+v,p,q);
        }
        sprite(3059,7+119*a.x/10,7+89*a.y/8-sy);
        fill(4,4,36,11,0);timer(6,6,int(a.time*10));
        fill(180,120,57,11,0);image(2117,182,122,28,6);smallNum(236,123,a.score);
        if(a.delay>0&&a.level){sprite(3055+a.level,219,23);smallNum(231,21,int(a.delay)+1);}
        border(0,0,W,H,dim);
    }else if(i==19||i==35){
        if(i==19){
            backdrop(3060);
            for(int j=0;j<2;j++)for(int k=0;k<11;k++)image(3064,k*27-int(age*113)%27,30+j*66);
            image(3066,5,7);num(23,8,1+min(3,int(age/6.75f)),white);
            image(3065,196,7);num(216,8,int(80+age*2),white);
        }else for(int n=0;n<42;n++)fill(wrap(n*31-int(age*85),240),n*19%135,2,1,white);
        for(int j=0;j<4;j++)mid(i==19?3061+j/2:2222,17,13,a.car[j],28+24*j);
        if(a.delay<0||int(age*10)%2)mid(i==19?3063:2206,i==19?17:28,13,29,a.py);
        if(a.shot>0)fill(a.shot,a.sy,7,2,scarlet);
        for(int j=0;j<a.health;j++)fill(6+6*j,122,4,3,mint);
        if(i==19&&age>18)fill(0,110,65,6,rose);
    }else if(i==54){
        image(3080,132,14);image(3079,205,12);
        u16 colors[]={mint,rose,sky,gold};fill(92,5,30,6,colors[a.target]);
        for(int j=0;j<4;j++){
            fill(5,35+j*26,228,1,dim);mid(2373,14,18,a.x,26+j*26);fill(a.x-4,24+j*26,8,4,colors[j]);
        }
        mid(2364,18,21,202,26+a.lane*26);sprite(3078,107,126);
    }else if(i==8){
        num(38,3,a.tries);
        for(int j=0;j<15;j++)if(!a.field[j/5][j%5])mid(2061,19,14,44+j%5*38,36+j/5*32);
        sprite(3000,44+a.x*38,36+a.y*32);
    }else if(i==29||i==53){
        fit(i==29?2434:908,116,122,120,68);
        if(i==29&&a.mark)mid(2137,28,17,120,98);
    }else if(i==36||i==37){
        sprite(3075,120,23);sprite(i==36?3072:3073,120,72);
        for(int j=0;j<a.target;j++)sprite(3074,27+19*j,102+tri(j*11,8));
    }else if(i==33||i==51){
        if(i==33)sprite(3071,120,108-4*a.level);
        else{mid(411,126,99,120,65);mid(2296,15,14,120+tri(int(age*110),48)-24,64);}
        bar(31,114,178,5,i==33?a.level*5:int(a.speed),100,gold);
    }else if(i==0||i==45){
        sprite(i==0?3067:3069,120,91);
        if(i==45)sprite(3070,128,40);
        sprite(3068,85,101);
        fill(175,19,14,100,navy);fill(175,119-a.target,14,a.target,a.target>85?mint:gold);
    }else{
        if(i==34)mid(2140,74,98,a.target,79);
        else{
            mid(2032,61,4,a.x,50);
            fit(i==47?2055:i==32?2013:2009,i==1?57:126,62,a.target,108);
            if(!a.flight)mid(2024,11,11,a.x,15);
            mid(2036+3-a.tries,42,6,120,41);
        }
        int w=i==34?14:i==32?12:23;
        fill(a.target-w,85,2*w,3,mint);
        int y=a.flight>0?32+int((.32f-a.flight)*201):32;
        mid(i==34?2152:a.flight>0?2019:2409,i==34?12:22,i==34?12:34,a.x,y);
    }
    if(i!=18&&i!=19&&i!=8&&i!=54){
        smallNum(32,5,a.score);smallNum(235,5,int(a.time)+1);
        if(age<.75f)sprite(2954,120,30);
        else if(i!=35&&int(age*2)%3!=2)sprite(2955,120,128);
    }
}
