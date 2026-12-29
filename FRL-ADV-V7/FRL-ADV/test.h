static void capture(const char *file){
    render();
    FILE *f=fopen(file,"wb");assert(f);
    assert(fwrite(frame,1,sizeof frame,f)==sizeof frame);
    fclose(f);
}
static unsigned redPixels(int y0,int y1){
    unsigned n=0;
    for(int y=y0;y<y1;y++)for(int x=20;x<220;x++){
        unsigned px=frame[y][x];
        if((px>>11)>24&&((px>>5)&63)<16)n++;
    }
    return n;
}
static void press(int key){update(key,key,.05f);}
static void settle(void){
    for(int i=0;i<16;i++)update(0,0,.05f);
    render();
}
static void checkPoints(void){
    int total=0,hidden=0,unreachable=0;
    for(section=0;section<6;section++){
        tuning=1;
        int lo=begin[section],hi=begin[section+1];
        unsigned graph[24]={0},all=0;
        for(int i=lo;i<hi;i++)if(selectable(i)){
            all|=1u<<(i-lo);
            selectPoint(i);settle();total++;
            V p=marker(i);
            if(p.x<5||p.x>234||p.y<27||p.y>93){
                if(!model)printf("Hidden row %d: %.0f %.0f\n",i,p.x,p.y);
                hidden++;
            }
            for(int j=0;j<4;j++){
                row=i;
                nextPoint(j==0?1:j==1?-1:0,j==2?1:j==3?-1:0);
                assert(row>=lo&&row<hi&&selectable(row));
                graph[i-lo]|=1u<<(row-lo);
            }
        }
        unsigned reached=all&-all;
        for(int step=lo;step<hi;step++)for(int i=lo;i<hi;i++)
            if(reached&(1u<<(i-lo)))reached|=graph[i-lo];
        if(reached!=all){
            printf("Unreachable group %d mask %x\n",section,all^reached);
            unreachable++;
        }
    }
    if(!model||hidden||unreachable)printf("Car %d points: %d hidden: %d groups with unreachable nodes: %d\n",model,total,hidden,unreachable);
    assert(!hidden&&!unreachable);
    tuning=section=row=0;aimX=aimZ=0;aimY=.42f;aimRange=5.1f;aimPitch=.15f;
}
int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    initGame();
    assert(loaded);
    capture("home.rgb");
    float angle=homeAngle;update(LOOKR,0,.1f);assert(homeAngle!=angle);
    for(int i=0;i<90;i++){update(LOOKL,0,.04f);render();if(i==37)capture("orbit.rgb");}
    homeAngle=angle;
    press(BRAKE);press(OK);assert(page==GARAGE);capture("garage.rgb");
    press(RIGHT);assert(model==1&&loaded);press(LEFT);assert(!model&&loaded);
    press(OK);settle();assert(tuning==1&&section==1);
    capture("points.rgb");
    int start=row;float target=aimZ;
    press(RIGHT);settle();assert(row!=start&&aimZ!=target);
    capture("focus.rgb");
    press(OK);assert(tuning==2);press(RIGHT);settle();capture("edit.rgb");
    assert(tune[order[row]]);press(QUIT);assert(!tune[order[row]]&&tuning==1);
    for(int i=2;i<=6;i++){press(TAB);settle();assert(section==i%6);}
    press(QUIT);assert(!tuning&&page==GARAGE);
    press(QUIT);press(BRAKE);press(BRAKE);press(OK);assert(page==OPTIONS);
    press(RIGHT);assert(triggers);capture("settings.rgb");
    press(GAS);press(OK);assert(english);capture("english.rgb");press(OK);
    press(GAS);press(OK);assert(gyro==1);
    int16_t sensor[6]={0,0,8192,0,6000,0};
    fuse(sensor,.09f);assert(steering>0);
    sensor[0]=-4096;sensor[2]=7094;sensor[4]=0;
    for(int i=0;i<20;i++)fuse(sensor,.05f);
    assert(steering>.95f);press(RESET);assert(!steering);
    sensor[0]=4096;for(int i=0;i<20;i++)fuse(sensor,.05f);
    assert(steering<-.95f);press(RIGHT);assert(gyro==2);
    press(RIGHT);assert(!gyro);press(QUIT);
    press(OK);assert(page==MODES);capture("modes.rgb");press(OK);
    assert(page==TRACKS);capture("tracks.rgb");press(OK);assert(page==RACE);
    assert(controls(keyBit(16)|keyBit(52),false)==(GAS|LEFT));
    assert(controls(keyBit(54),true)==(GAS|RIGHT));
    assert(controls(keyBit(39)|keyBit(30),false)==(GAS|LEFT));
    assert(controls(keyBit(53),false)==BRAKE);
    assert(controls(keyBit(41),false)&BRAKE);
    assert(controls(keyBit(14),false)&BRAKE);
    int raw=keyBit(16)|keyBit(39)|keyBit(54);
    assert(controls(raw&~keyBit(39),false)==(GAS|RIGHT));
    car.speed=3;update(controls(keyBit(14),true),0,.1f);assert(car.speed<2);reset();
    for(int i=1;i<=6;i++){press(VIEW);assert(car.view==i%6);}
    triggers=0;assert(!controls(0,true));assert(!(controls(OK,false)&BRAKE));
    assert(dial.x==191&&dial.y==1&&dial.w==43&&dial.h==37);
    assert(tire.x==3&&tire.y==118);
    assert(car.gear==10&&car.lamps);
    capture("start.rgb");
    car.look=.92f;capture("side.rgb");
    car.look=PI-.43f;capture("nose.rgb");
    car.view=3;car.look=PI-.24f;capture("driver.rgb");
    car.look=1.5f;capture("window.rgb");
    car.look=0;capture("rear.rgb");
    unsigned red=redPixels(80,125);
    car.keys=BRAKE;capture("brake.rgb");
    assert(redPixels(80,125)>red+50);
    for(int i=0;i<180;i++){
        car.look=i*PI/90;render();
    }
    update(LIGHTKEY,LIGHTKEY,.01f);assert(!car.lamps);
    reset();update(VIEW,VIEW,.05f);capture("wide.rgb");
    camera=0;reset();
    for(int i=0;i<70;i++)update(GAS,0,.05f);
    fprintf(stderr,"Acceleration 3.5s: %.2f m/s x %.2f\n",car.speed,car.x);
    assert(car.speed>14&&car.x<40);
    assert(car.gear>=2&&car.rpm>2&&car.boost>0);
    Car straight=car;
    assert(absf(car.slide)<.001f&&car.wheelspin==0&&car.score==0);
    for(int i=0;i<20;i++)update(GAS|LEFT,0,.05f);
    fprintf(stderr,"Power drift 1s: slide %.3f speed %.2f DP %.1f\n",car.slide,car.speed,car.score);
    assert(car.slide<-.35f&&car.lock>0&&car.score>0&&car.speed>11&&cursor>0);
    capture("power.rgb");
    reset();car=straight;
    for(int i=0;i<10;i++)update(GAS|LEFT|HAND,0,.05f);
    fprintf(stderr,"Drift %.2f score %.2f\n",car.slide,car.score);
    assert(absf(car.slide)>.25f&&car.score>0);
    assert(car.wear>0);
    capture("drift.rgb");
    update(PAUSE,PAUSE,.05f);float saved=car.x;
    update(GAS,0,.1f);assert(car.x==saved);
    page=LESSON;
    for(row=0;row<5;row++){
        render();
        uint16_t src[112*63];
        assert(fetch(8+24*sizeof groups+guidePixelsOffset+row*sizeof src,src,sizeof src));
        for(int i=0;i<63;i++)assert(!memcmp(frame[28+i]+64,src+112*i,224));
    }
    row=0;
    for(track=0;track<NTRACKS;track++){
    page=TRACKS;render();if(track==5)capture("tracklist.rgb");
    for(int j=0;j<3;j++){
        uint16_t src[72*40];
        int id=cycle(track,j-1,NTRACKS);
        assert(fetch(BASE_SIZE+NTRACKS*RECORD_BYTES+(id+1)*sizeof src,src,sizeof src));
        for(int i=0;i<40;i++)assert(!memcmp(frame[36+i]+4+79*j,src+72*i,144));
    }
    page=RACE;
    reset();
    assert(loaded&&raceData.nc<=72&&raceData.nb<=64);
    if(track>=4){
        assert(raceData.nt<=800&&raceData.nv<=420);
        for(int i=0;i<raceData.nt;i++){
            unsigned f=raceData.faces[i];
            assert((f&511)<raceData.nv&&((f>>9)&511)<raceData.nv&&((f>>18)&511)<raceData.nv);
            assert((f>>27)<3&&((f>>27)!=0)==(i>=raceData.nt-48));
        }
    }
    char filename[32];sprintf(filename,"start%02d.rgb",track);capture(filename);
    int paved=0;
    float low=1000,high=-1000,steep=0;
    for(int i=0;i<200;i++){
        car.x=path[i*2]/32.f;car.z=path[i*2+1]/32.f;
        assert(absf(car.x)<raceData.xmax&&absf(car.z)<raceData.zmax);
        paved+=surfaceAt((int)(768+car.x*raceData.sx),(int)(384+car.z*raceData.sz))<8;
        car.look=i*.0314f;
        if(track>=4)car.yaw=heading(path[2*i+2]-path[2*i],path[2*i+3]-path[2*i+1]);
        update(0,0,.02f);render();
        low=minf(low,carY);high=maxf(high,carY);
        if(track>=4&&absf(grade)>steep){
            steep=absf(grade);
            float look=car.look,yaw=car.yaw;
            car.look=0;car.yaw=heading(path[2*i+2]-path[2*i],path[2*i+3]-path[2*i+1]);
            sprintf(filename,"slope%02d.rgb",track);capture(filename);
            car.look=look;car.yaw=yaw;
        }
        if(i==82&&track==1)capture("bend.rgb");
    }
    printf("%s %d/200 paved, %d laps, altitude %.2f..%.2f m\n",tracks[track],paved,car.laps,low,high);
    assert(paved==200&&car.laps>=1);
    if(track==15)assert(high-low>60);
    if(track==5)assert(high-low>5);
    if(track==5||track==15){
        reset();
        int slopes=0;
        for(int i=0;i<200;i++){
            float x=path[2*i]/32.f,z=path[2*i+1]/32.f;
            float dx=path[2*i+2]/32.f-x,dz=path[2*i+3]/32.f-z;
            float h=height(x,z);
            for(int j=1;j<=16;j++){
                float next=height(x+dx*j/16,z+dz*j/16);
                assert(sq(next-h)*256<.09f*(dx*dx+dz*dz));
                h=next;
            }
            car.x=x;car.z=z;car.yaw=heading(dx,dz);car.speed=10;car.started=1;
            update(0,0,.05f);
            if(absf(grade)>.08f){
                assert(grade>0?car.speed<9.95f:car.speed>10);
                Car saved=car;
                car.x=x;car.z=z;car.yaw=wrap(car.yaw+PI);car.speed=10;
                update(0,0,.05f);
                assert(grade>0?car.speed<9.95f:car.speed>10);
                assert((car.speed-10)*(saved.speed-10)<0);
                car=saved;slopes++;
            }
        }
        assert(slopes>0);
        printf("PASS coasting uphill and downhill at %d positions\n",slopes);
    }
    assert(paved>=195);
    assert(car.laps==1);
    char sync[18];memcpy(sync,position(),18);peerTTL=0;
    for(int i=0;i<17;i++)linkByte(sync[i]);
    assert(peerTTL>0&&absf(peerX-car.x)<.021f&&absf(peerZ-car.z)<.021f);
    }
    track=1;mode=BATTLE;reset();capture("chase.rgb");
    model=1;assert(loadCar());mode=PRACTICE;reset();car.look=.64f;capture("miata.rgb");
    tune[WING]=1;tune[RIM]=1;tune[TURBO]=2;tune[CAMBER]=2;tune[LOWER]=2;
    assert(loadCar());car.look=1.3f;car.view=3;capture("tuned.rgb");
    car.look=0;car.view=4;capture("spoiler.rgb");car.view=5;capture("bumper.rgb");
    for(model=0;model<2;model++)for(int i=0;i<180;i++){
        tune[RIM]=i%6;if(!i)assert(loadCar());else assert(fit(RIM));car.view=3;car.look=i*PI/90;render();
    }
    page=GARAGE;int checked=0;
    for(model=0;model<24;model++){
        stock(model);assert(loadCar());section=row=0;car.look=PI-.85f;
        aimX=aimZ=0;aimY=.42f;aimRange=5.1f;aimPitch=.15f;
        for(int i=1;i<TUNE_COUNT;i++)if(tune[i])assert(tune[i]<choices(i));
        if(model==17)assert(fitted[WING].flags==1&&tune[LIVERY]&&tune[CAMBER]==5);
        if(model==4||model==5||model==10||model==16)assert(tune[LIVERY]);
        char name[32];sprintf(name,"model%02d.rgb",model);capture(name);
        checkPoints();
        section=3;tuning=2;selectPoint(40);settle();
        sprintf(name,"wheel%02d.rgb",model);capture(name);
        for(int side=0;side<2;side++){
            tune[DRIVE_SIDE]=side;
            settle();
            V hub=mountPoint(40),dash=mountPoint(41);
            assert((side?hub.x:-hub.x)>.30f&&dash.z-hub.z>.24f);
            for(int j=0;j<choices(STEERING);j++){
                tune[STEERING]=j;assert(fit(STEERING));render();
                if(!model){sprintf(name,"rim%d_%02d.rgb",side,j);capture(name);}
            }
        }
        tune[DRIVE_SIDE]=tune[STEERING]=0;assert(fit(STEERING));
        tuning=section=row=0;
        assert(groups[RIM].size==38&&groups[DECAL].size==DECAL_COUNT+1&&DECAL_COUNT>672);
        for(int j=1;j<SLOTS;j++){
            if(j==INTAKE||(model&&j>=RIM&&j!=KIT&&j!=LIVERY&&j!=MOTOR))continue;
            section=j>=MOTOR?4:0;prepareScene();
            for(int i=0;i<choices(j);i++){
                if(j==DECAL)layers[selected].id=i;else tune[j]=i;
                changePart(j);assert(loaded);checked++;
                if(j==MOTOR){
                    for(int n=0;n<choices(INTAKE);n++){
                        tune[INTAKE]=n;changePart(INTAKE);assert(loaded);checked++;
                    }
                }
                if(j!=DECAL||!(i%30))render();
            }
            if(j==DECAL)layers[selected].id=0;
            tune[j]=0;changePart(j);assert(loaded);
        }
    }
    printf("Verified %d garage choices\n",checked);
    page=RACE;
    for(model=0;model<24;model++){
        stock(model);assert(loadCar());prepareScene();assert(loaded);
        for(int sign=-1;sign<=1;sign+=2){
            reset();car.speed=16;
            for(int i=0;i<30;i++){
                car.x=34;car.z=-40;
                update(GAS|(sign<0?LEFT:RIGHT),0,.05f);
            }
            assert(car.slide*sign>.36f&&car.slide*sign<.81f&&car.score>0&&car.speed>10);
            for(int i=0;i<24;i++){
                car.x=34;car.z=-40;update(0,0,.05f);
            }
            assert(absf(car.slide)<.06f&&absf(car.spin)<.15f);
        }
    }
    printf("PASS power drift and recovery, 24 stock cars in both directions\n");
    page=GARAGE;car.look=PI-.85f;
    model=0;assert(loadCar());tuning=1;section=0;selectPoint(1);press(OK);press(RIGHT);settle();
    assert(order[row]==KIT&&tune[4]);capture("kit.rgb");
    press(OK);press(TAB);press(TAB);settle();capture("wheels.rgb");press(TAB);settle();capture("interior.rgb");
    press(TAB);settle();capture("motor.rgb");
    assert(choices(MOTOR)==4&&choices(INTAKE)==3);
    press(OK);press(RIGHT);assert(choices(INTAKE)==2&&loaded);press(QUIT);
    assert(choices(INTAKE)==3&&limitRPM()==7500);
    tune[ECU]=5;assert(limitRPM()==8500);tune[ECU]=0;
    press(TAB);press(OK);press(RIGHT);settle();capture("livery.rgb");
    press(OK);press(HAND);assert(row==59);press(OK);assert(tuning==3);
    press(RIGHT);press(BRAKE);press(RIGHT);press(LIGHTKEY);
    assert(selected==1&&layers[1].size==17&&layers[0].id==1);
    press(GAS);press(RIGHT);assert(layers[1].id==2);
    press(BRAKE);press(BRAKE);press(RIGHT);settle();capture("layers.rgb");
    press(OK);press(OK);press(RESET);assert(!layers[1].id);press(QUIT);assert(layers[1].id==2);
    press(QUIT);press(RIGHT);assert(!layers[0].id);press(LEFT);assert(layers[0].id==1&&layers[1].id==2);
    for(int i=0;i<100;i++){update(LOOKR,0,.04f);render();if(i==40)capture("room.rgb");}
    press(LIGHTKEY);assert(tuning==3);
    int preset=tune[LIVERY];
    press(HAND|PAUSE);assert(!tune[LIVERY]);press(PAUSE);assert(tune[LIVERY]==1);
    press(HAND|RIGHT);assert(layers[1].id==83);
    press(HAND|BRAKE);assert(selected==2&&layers[2].id==83&&!layers[1].id);
    press(QUIT);assert(tune[LIVERY]==preset&&layers[1].id==2&&!layers[2].id);
    press(OK);press(HAND|PAUSE);
    for(int i=0;i<4;i++)press(HAND|RIGHT);
    assert(layers[2].id==423);
    for(int i=0;i<5;i++)press(BRAKE);
    press(LEFT);settle();assert(layers[2].side==3);capture("roof.rgb");
    press(QUIT);press(OK);press(RESET);
    for(int i=0;i<4;i++)press(HAND|RIGHT);
    press(BRAKE);press(HAND|RIGHT);press(HAND|RIGHT);
    press(BRAKE);press(HAND|LEFT);press(HAND|LEFT);
    press(VIEW);press(RESET);press(VIEW);press(RESET);
    press(LEFT);assert(layers[0].id==DECAL_COUNT);
    press(BRAKE);press(BRAKE);press(HAND|RIGHT);press(HAND|RIGHT);
    settle();capture("design.rgb");press(OK);
    assert(!layers[1].id&&layers[2].id==423);
    page=RACE;
    prepareScene();reset();assert(car.laps==0&&!car.paused);
    car.look=PI/2;capture("vinylrace.rgb");
    unsigned design=crc32_le(0,(uint8_t*)frame,sizeof frame);
    layers[0].hidden=layers[2].hidden=1;render();
    assert(design!=crc32_le(0,(uint8_t*)frame,sizeof frame));
    layers[0].hidden=layers[2].hidden=0;reset();
    tune[CHARM]=7;tune[RING]=1;assert(fit(CHARM)&&fit(RING));
    gyroMode(1);steering=.72f;update(GAS,0,.15f);assert(car.steer>.7f);
    update(LEFT,0,.15f);assert(car.steer<0);gyroMode(0);
    assert(absf(damage.swing[0][1].angle)>.01f&&absf(damage.swing[1][1].angle)>.01f);
    reset();hit(0,-1,1,1.7f);assert(!damage.crush[0]);
    hit(0,-1,1,6);assert(damage.crush[0]>0&&!damage.missing);
    car.look=PI-.4f;car.view=3;capture("dent.rgb");
    reset();car.x=112.1f;car.yaw=PI/2;car.speed=21;
    update(0,0,.01f);assert((damage.missing&16)&&damage.piece[0].slot==4);
    float was=damage.piece[0].x;
    update(0,0,.1f);assert(damage.piece[0].x!=was);
    press(PAUSE);float age=damage.piece[0].age;
    update(0,0,.1f);assert(damage.piece[0].age==age);
    press(RESET);assert(!damage.missing&&!damage.crush[0]);
    hit(0,-1,1,20);car.look=PI-.65f;
    for(int j=0;j<40;j++)dynamics(3,0,.01f);
    capture("crash.rgb");
    hit(0,1,-1,20);assert(damage.missing&32);
    hit(1,0,1,16);assert(damage.crush[2]&&!(damage.crush[3]));
    reset();
    printf("PASS gyro, keyboard override, pendulums, impact zones, detached geometry, pause and repair\n");
    mode=LINK;peerTTL=0;
    char msg[18];memcpy(msg,position(),18);
    for(int i=0;i<17;i++)assert(linkByte(msg[i]));
    assert(peerTTL>0&&absf(peerX-car.x)<.006f&&absf(peerZ-car.z)<.006f);
    update(0,0,1);assert(peerTTL<=0);
    msg[3]=msg[3]=='a'?'b':'a';
    for(int i=0;i<17;i++)linkByte(msg[i]);
    assert(peerTTL<=0);
    mode=PRACTICE;
    for(int i=0;i<5000;i++){
        update(GAS|((i%150<62)?LEFT:RIGHT)|((i%61<13)?HAND:0),0,.05f);
        assert(absf(car.x)<116&&absf(car.z)<58);
    }
    printf("PASS render at %d route points, both cars, orbit, menu, mixed controls, acceleration, slide, pause, gates and bounds\n",200*NTRACKS);
}
