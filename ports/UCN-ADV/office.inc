void office(){
    int p=int(g.pan),j=g.office;
    image(j?offices[j]:g.off?176:g.energy<15?175:174,-p,0,0,0,true);
    if(g.off){shade(0,0,W,H);return;}
    int x[]={28,259,116,287},y[]={36,36,20,101},w[]={23,22,30,26},h[]={86,86,16,33};
    for(int k=0;k<4;k++)if(g.travel[k]>0){
        int id=doorPics[k*11+min(10,int(g.travel[k]*11))];
        image(id,x[k]-p,y[k],w[k],max(1,int(h[k]*g.travel[k])));
    }
    if(active(20))image(2765,max(1,32-p),61,13,5);
    if(active(21))image(2766,min(226,264-p),61,13,5);
    if(active(8)||active(9))image(active(8)?1065:1037,213,94,23,24);
    if(g.blind)image(2753,159,61,51,51);
    if(g.dark)image(300,106,100,26,26);
    if(active(16))image(182,65-p/2,18,88,103);
    if(active(24))image(2771,g.a[24].lane?130:6,18,100,108);
    if(active(25)||g.ai[25])image(active(25)?2776:492,177-p/2,77,51,41);
    if(active(13))image(189,35,48,85,76);
    if(active(39))image(212,68,16,51,111);
    if(g.ai[40])image(g.sign?854:857,g.sign?229-p:59-p,99,16,24);
    for(int id:vents)if(active(id)&&g.a[id].step>=4){
        image(id==7?713:id==10?715:id==14?310:id==30?690:688,119-p,21,24,20);
    }
    if(active(38))image(rock[int(g.time*5)%6],165-p/2,30,48,92);
    if(active(46)){image(217+g.a[46].step,94,30,83,86);image(399,116,103,16,21);}
    if(active(32))image(200,114,52,16,20);
    int desk=14+(36-p)/2;
    image(deskLeft[j],desk,135-pics[deskLeft[j]].h,0,0,false,0);
    image(desks[j*4+int(g.spin)%4],desk+91,38,0,0,false,1);
    if(g.ai[1]||g.ai[3])image(g.figurine?307:308,desk+51,80,14,30);
    if(active(18))for(int k=0;k<min(5,1+int((10-g.a[18].limit)*.5f));k++)
        image(little[int(g.time*9+k)%5],29+k*43,87+(k%2)*14,19,24);
    int parts[]={1468,1463,1464,1465,309};
    for(int k=0;k<min(5,g.foxy);k++)fit(parts[k],45,36,26+43*k,109);
    if(active(11))image(10,36,0,93,135);
    for(int i=5;i<=6;i++)if(active(i)){
        int k=min(10,max(0,int((3.9f-g.ai[i]*.095f-g.a[i].limit)*12)));
        fit(i==5?toyB[k]:toyC[k],147,135,i==5?158:76,67);
    }
    if(active(41))image(parrot[int(g.time*12)%12],int(g.a[41].limit*43),28,22,30);
    if(g.bonus){image(rockFoxy[12],90,10,57,106);stripe(87,"1 +1%   2 60F   3 MUTE   4 +10C",lime);}
    if(g.noiseBurst&&g.ai[15])image(2789,1,1,92,76);
    if(g.light){
        int cx=156-p;
        for(int yy=12;yy<122;yy++)for(int xx=cx-55;xx<cx+55;xx++){
            int r=(yy-67)*(yy-67)+(xx-cx)*(xx-cx);
            if(r<3025){
                u16 c=flip(screen[yy][xx]);int a=(3025-r)/190;
                screen[yy][xx]=flip(min(31,(c>>11)+a)<<11|min(63,((c>>5)&63)+a*2)<<5|min(31,(c&31)+a));
            }
        }
    }
    if(g.mask||g.maskTime>0){
        int frame=clamp(int(g.maskTime*35),0,7);
        int id=masks[1+(g.mask?frame:7-frame)];
        image(id,0,0);
    }
    if(active(50))image(bonnet[int(g.time*12)%10],int(g.a[50].limit*62)-26,67,33,65);
    if(active(52))image(1781,96,11,44,114);
}
void camera(){
    int i=g.cam;
    int scenes[]={0,177,311,1010,0,g.figurine?1062:g.foxy>2?105:g.foxy?99:1061,1035,1039,1011};
    if(i!=4)image(scenes[i],-15,0,0,0,true);
    if(i==1&&active(0)){
        int stages[]={730,883,906,907};int k=g.a[0].step;
        image(stages[k-1],115-k*26,18,20+k*12,32+20*k);
    }
    if(i==2&&requested()>=0){
        int id=requested();image(id==19?1197:id==23?1198:1199,66,8,47,114);
    }
    if(i==3&&g.ai[48])image(active(48)?1161:18,68,18,68,96);
    if(i<=2&&active(22))image(i==1?878:902,24,5,111,116);
    if(i<=2&&active(40)&&i==g.a[40].lane+1)image(i==1?528:851,58,14,64,100);
    if(i==4){
        center(35,tr("ТОЛЬКО ЗВУК","AUDIO ONLY"),white,90);
        text(12,65,tr("W ЗАВЕСТИ","W WIND BOX"),white);
        border(12,76,108,8,white);fill(14,78,int(g.box*1.04f),4,g.box<25?scarlet:lime);
        text(12,90,tr("T СМЕНИТЬ МЕЛОДИЮ","T CHANGE MUSIC"),sky);
        if(active(2))text(12,103,"!!!",scarlet);
    }
    if(i==5&&g.figurine)image(298,87,20,67,88);
    if(i==6&&(g.ai[29]||active(51))){
        if(active(51))image(plush[1+int(g.time*8)%12],67,33,52,89);
        fill(43,75,78,24,0);center(78,"SHOWTIME",white,82);
        num(69,89,g.show/45,lime);text(79,89,"AM",lime);
    }
    if(i==7){
        int id=requested();fill(4,86,136,32,0);border(4,86,136,32,white);
        text(8,91,id<0?"DEATH COIN":names[id],sky);
        text(8,104,tr("E КУПИТЬ","E BUY"),white);num(91,104,id<0?10:price(id),gold);
    }
    if(i==8&&g.ai[4]){
        image(g.sub==0?1190:g.sub==1?(g.hugs==1?1193:1192):(g.hugs==2?1195:1196),35,30,106,67);
        fill(8,98,137,19,0);text(10,100,"W/S",white);num(36,100,g.sub+1);
        text(50,100,g.sub==g.hugs?"MR.HUGS!":"CLEAR",g.sub==g.hugs?scarlet:mint);
        text(10,109,g.closed==g.sub?"CLOSED":"E CLOSE",lime);
    }
    if(g.coin[i])image(208,33,52,12,12);
    if(active(39)&&g.guitar==i)image(260,62,18,35,86);
    if(active(15))image(2788,4,0,75,120);
    if(active(17))image(2821,109,0,127,131);
    if(g.glitch||g.jam){
        if(g.jam||s.flashes)image(1375,0,0,W,H);
        if(g.jam)stripe(57,"CAM ERROR",scarlet);
    }
    if(s.flashes)for(int j=0;j<90;j++){int n=(j*1543+int(g.time*60)*47)%32160;screen[n/240][n%240]^=0x8631;}
    image(720,145,48,93,75);
    int xx[]={0,168,195,147,217,150,194,213,173},yy[]={0,101,101,88,89,51,53,70,69};
    for(int k=1;k<=8;k++){
        fill(xx[k],yy[k],19,11,i==k?0x8cc0:0x2124);border(xx[k],yy[k],19,11,white);
        digits(xx[k]+4,yy[k]+2,k);
    }
    text(6,19,"CAM",white);digits(29,19,i);
    if(g.coin[i])text(50,19,"E +1",gold);
}
void routes(){
    bool v=g.view==2;
    image(v?398:396,9,16,136,104);
    for(int j=0;j<3;j++){
        int x=39+j*34,y=v?59:70;
        border(x-6,y-6,13,13,g.node==j?gold:dim);
        if((v?g.snare:g.lure)==j)fill(x-3,y-3,7,7,lime);
    }
    for(int i=0;i<50;i++)if(active(i)&&(v?vent(i):duct(i))){
        auto& a=g.a[i];int lane=a.lane;
        int xx=39+lane*34+(i%3-1)*5,yy=12+a.step*21;
        if(i==30&&int(g.time*4)%3)continue;
        image(3001+i,xx-5,yy-7,11,14);
    }
    if(!v)fill(g.duct?91:36,103,21,4,scarlet);
    text(149,26,v?"VENT":"DUCT",sky);
    text(149,43,"A/D",white);text(149,54,tr("ВЫБОР","SELECT"));
    text(149,70,v?tr("E ЛОВУШКА","E SNARE"):tr("E ПРИМАНКА","E AUDIO LURE"),lime);
    if(!v)text(149,87,tr("W ЗАСЛОНКА","W SWITCH"));
}
void hud(){
    fill(0,0,W,11,0);fill(0,124,W,11,0);
    text(3,2,g.view==1?"CAM":g.view==2?"VENT":g.view==3?"DUCT":tr("ОФИС","OFFICE"),sky);
    text(48,2,"A W S D",dim);
    int at[]={48,84,60,72};
    for(int k=0;k<4;k++)if(g.doors>>k&1)border(at[k]-2,0,9,11,lime);
    if(g.death)text(96,2,"P",scarlet);
    text(106,2,"F",gold);num(114,2,g.coins,gold);
    timer(145,2,int(g.time*10));num(199,2,g.time<45?12:int(g.time)/45,white);text(215,2,"AM",white);
    num(2,126,int(g.energy+.5f),g.energy>15?white:scarlet);text(20,126,"%");
    for(int k=0;k<min(10,g.usage);k++)fill(29+4*k,126,3,7,k<3?lime:scarlet);
    const char* dev[]={"OFF","GEN","HEAT","A/C","VENT","GMB"};
    text(73,126,dev[g.device],g.device?lime:dim);
    text(104,126,"FAN",g.fan?sky:dim);
    text(128,126,"N",dim);num(135,126,g.noise,g.noise>=3?scarlet:lime);
    if(g.air<23)text(151,126,"R AIR!",scarlet);
    else if(g.ai[12]&&g.box<23)text(151,126,"CAM04!",scarlet);
    num(206,126,int(g.temp),g.temp>89?scarlet:sky);text(226,126,"F");
    if(g.lock)stripe(16,"CAM LOCK",scarlet);
    if(active(49))stripe(17,"K MUTE",lime);
    if(!s.hints)return;
    const char* hint=nullptr;
    if(active(47)||active(8)||active(9))hint="S";
    else if(active(5)||active(6)||active(11)||active(13))hint="X";
    else if(active(46)&&g.a[46].step)hint="V";
    else if(active(25)||active(16)||active(18))hint="Z";
    else if(active(55))hint="3";
    else if(active(51))hint="CAM 06";
    else if(active(2))hint="CAM 04 / T";
    else if(active(38))hint="E -5 / 2";
    else if(active(20)||(active(0)&&g.a[0].step==4))hint="A";
    else if(active(21))hint="D";
    else if(active(28))hint=g.a[28].lane?"D":"A";
    else if(active(32)||active(50))hint="E";
    else if(active(39))hint=tr("НАЙДИ ГИТАРУ","FIND GUITAR");
    else if(active(40))hint="C";
    else if(active(4))hint="CAM 08";
    else if(active(48))hint="5";
    else if(requested()>=0&&!watching(7))hint="CAM 07";
    for(int j:vents)if(active(j)&&g.a[j].step>=4)hint="W";
    if(hint)stripe(113,hint,gold);
}
void renderNight(){
    fill(0,0,W,H,0);
    if(!g.view)office();else if(g.view==1)camera();else routes();
    if(g.flipTime>0){
        int k=clamp(int(g.flipTime*44),0,9),id=monitor[g.view?10-k:k+1];
        image(id,0,H-pics[id].h);
    }
    if(g.distort){
        if(active(52))shade(0,0,W,H);
        else if(s.flashes)mid(2767,226,135);
    }
    if(g.air<0||active(52))shade(0,0,W,H);
    if(active(31))mid(trash[int(g.time*9)%5],221,127);
    if(active(44))fit(ftchica[int(g.time*5)%4],210,130);
    if(g.dd&&g.phase-g.time<6&&g.phase-g.time>2)image(g.maxMode?shadow[int(g.time*10)%11]:dee[int(g.time*10)%10],65,33,84,91);
    if(active(53))image(2017,0,0,240,135);
    if(active(54)){mid(2027,109,119);stripe(102,&"LOL"[min(g.lol,3)],gold);}
    if(active(55)){
        int shut=int((7-g.a[55].limit)*9);
        image(277,0,shut-60,240,89);image(501,0,102-shut,240,89);
    }
    if(active(43)){int ads[]={37,213,214};backdrop(ads[g.a[43].lane]);stripe(112,"E SKIP");}
    if(active(26)){
        image(128,7,21,137,76);fill(49,62,32,2,lime);image(358,20+int(g.fish*6)%9*10,53,14,8);text(12,29,"B",scarlet);
    }
    hud();
}
