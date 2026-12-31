// PC SCM instructions are fetched by byte offset from the original file.
// Only the post-cutscene INTRO thread and INT contact thread are interpreted.
// INTRO1/2 use explicit adapters below, not general script execution.
struct Logic {char magic[4];u32 offsets[136];u8 argc[3072];float coords[12],tags[100][3],garage[11][3];} logic;
struct Thread {
    int pc,base,stack[8],depth,delay,fade;
    bool condition,contact;int remaining,extra;
    int locals[180],globals[512];
} vm;
enum Stage {INTRO,HOME,BIKES,UNDERPASS,GROVE,RYDER,PICADOR,BARBER,HAIR,PIZZA,MEAL,BACK,
             SWEET,GREENWOOD,IDLEWOOD,TAG1,TAG2,EAST,TAG3,TAG4,TAG5,RETURN,FREE,
             HOOD,BDUP,DEALER,DEN,CLEAR_DEN,HOMEWARD,
             DRIVE_THRU,ORDER,TAIL,DROP_CREW,DROP_SMOKE,NINES,EMMET,RANGE1,RANGE3,RANGE5,TANK,
             LEAVE_RANGE,SMOKE_HOME,BINCO,CHANGE,EXIT_STORE,
             DRIVE_BY,ROLLIN,WAVE1,WAVE2,WAVE3,WAVE4,RESPRAY,GETAWAY,
             SWEETS_GIRL,SEVILLE,SIEGE,FOUR_DOORS,BOARDING,ESCAPE,
             CESAR,WILLOW,SAVANNA,UNITY,BET,BOUNCE,
             OG_LOC,LSPD,FREDDY,PCJ,BIKE_CHASE,VAGOS,BURGER,
             RUNNING,JEFFERSON,RUNNER};
Stage stage;
Point goal;
float spray;
int tagCount;
bool spraying(){return stage==TAG1||stage==TAG2||(stage>=TAG3&&stage<=TAG5);}
int scriptSteps;
u8 page[2048];
int pageStart=-2048;
struct Arg {int value;int* dest;float real()const{float f;memcpy(&f,&value,4);return f;}};
struct Command {u16 op;bool inverse;Arg a[12];};
int readInt(const u8* s,int n){
    if(n==1)return int8_t(*s);
    if(n==2)return int16_t(s[0]|(s[1]<<8));
    int x;memcpy(&x,s,4);return x;
}
Command decode(int& pc){
    Command c{};
    if(pc<0||pc>3079597){fault="SCM ADDRESS";return c;}
    if(pc<pageStart||pc+128>pageStart+2048){
        pageStart=pc&~511;
        if(!readAt(script,pageStart,page,min(2048,3079599-pageStart))){fault="MAIN.SCM";return c;}
    }
    const u8* p=page+pc-pageStart;
    int w=readInt(p,2);p+=2;c.op=w&32767;c.inverse=w&32768;
    if(c.op>=sizeof logic.argc||logic.argc[c.op]>12){fault="SCM OPCODE";return c;}
    int n=c.op==0x4f?12:logic.argc[c.op];
    for(int i=0;i<n;i++){
        auto& a=c.a[i];
        int t=*p++;
        if(!t&&c.op==0x4f)break;
        if(t==9){p+=8;continue;}
        if(t==14){
            int count=*p++;
            if(count>63){fault="SCM STRING";return c;}
            p+=count;continue;
        }
        if(t==2||t==3){
            int k=readInt(p,2);p+=2;
            if(t==3&&unsigned(k)<180)a.dest=vm.locals+k;
            // SWEET4 spawn constants use the mission's extended local bank.
            if(t==3&&c.op==7&&i==0&&k>=180&&k<550)continue;
            if(t==2&&c.op==5&&!i&&k>=27572&&k<=27580)continue;
            if(t==2&&c.op==0x18a&&i==3&&k==26632)continue; // SWEET4 blip handle
            if(t==2&&unsigned(k)<2048&&!(k&3))a.dest=vm.globals+k/4;
            if(a.dest)a.value=*a.dest;
            else if(k==5384)a.value=vm.extra;
            else if(k!=21412){fault="SCM VARIABLE";return c;}
        }else if(t==1||t==4||t==5||t==6){
            int len=t==4?1:t==5?2:4;
            a.value=readInt(p,len);p+=len;
        }else{fault="SCM TYPE";return c;}
    }
    pc=pageStart+int(p-page);
    return c;
}
Command instruction(int index,int offset,int expected){
    int addr=logic.offsets[index]+offset;
    auto c=decode(addr);
    if(c.op!=expected)fault="SCM VERSION";
    return c;
}
void setContact(int progress){
    vm={};
    vm.globals[1792/4]=progress;
    memcpy(vm.globals+1836/4,logic.coords,12);
    memcpy(vm.globals+1860/4,logic.coords+3,12);
    memcpy(vm.globals+568/4,logic.coords+6,12);
    memcpy(vm.globals+1848/4,logic.coords+9,12);
    vm.globals[1808/4]=max(0,progress-2);
    vm.pc=progress>=2?62090:61791;
    stage=progress==7?SWEETS_GIRL:progress==6?DRIVE_BY:progress==5?NINES:progress==4?DRIVE_THRU:progress==3?HOOD:progress==2?SWEET:progress?RYDER:HOME;
    int idx=progress>=2?9:progress*3;
    goal={logic.coords[idx],logic.coords[idx+1]};
    if(progress==8)stage=CESAR;
    if(progress>=9){
        stage=progress==9?OG_LOC:RUNNING;
        vm.pc=63503;vm.globals[1816/4]=progress-9;
        for(int i=0;i<3;i++)vm.globals[1872/4+i]=instruction(0,9823+10*i,5).a[1].value;
        memcpy(&goal,vm.globals+1872/4,sizeof goal);
    }
}
void startHood();
void startSweet(int);
void startBy();
void startSeville();
void startLS(int);
void launch(int index){
    if(index==19||index==27||index==28){startLS(index);return;}
    if(index==18){startSeville();return;}
    if(index==17){startBy();return;}
    if(index==15||index==16){startSweet(index);return;}
    if(index==14){startHood();return;}
    if(index<11||index>13){fault="SCM MISSION";return;}
    bool bike=index==11,sweet=index==13;
    auto pos=instruction(index,bike?6240:sweet?2785:1755,0xa1);
    auto dir=instruction(index,bike?6260:sweet?2805:1775,0x173);
    auto car=instruction(index,bike?2809:sweet?1498:1519,0xa5);
    auto ang=instruction(index,bike?2840:sweet?1537:1552,0x175);
    if(fault)return;
    warp(pos.a[1].real(),pos.a[2].real(),pos.a[3].real());
    yaw=-dir.a[1].real()*deg;
    park(car.a[0].value,car.a[1].real(),car.a[2].real(),car.a[3].real(),-ang.a[1].real()*deg);
    stage=bike?BIKES:sweet?GREENWOOD:PICADOR;goal={carX,carY};spray=0;
    notice(bike?"BIG SMOKE / SWEET AND KENDL":sweet?"TAGGING UP TURF":"RYDER",3);
}
void dispatch(int ms){
    vm.locals[32]+=ms;vm.locals[33]+=ms;
    vm.fade=max(0,vm.fade-ms);
    vm.delay=max(0,vm.delay-ms);
    if(vm.delay)return;
    for(int budget=0;budget<256&&!fault;budget++){
        auto c=decode(vm.pc);if(fault)return;
        scriptSteps++;
        auto a=c.a;
        int x=a[0].value,y=a[1].value;
        auto test=[&](bool v){
            vm.condition=(!vm.remaining||vm.condition)&&(v!=c.inverse);
            if(vm.remaining)vm.remaining--;
        };
        auto jumpTo=[&](){vm.pc=x<0?vm.base-x:x;};
        switch(c.op){
        case 0x01:vm.delay=x;return;
        case 0x02:jumpTo();break;
        case 0x04:case 0x06:if(a[0].dest)*a[0].dest=y;else fault="SCM WRITE";break;
        case 0x19:case 0x1b:test(x>y);break;
        case 0x38:case 0x39:test(x==y);break;
        case 0x4d:if(!vm.condition)jumpTo();break;
        case 0x4e:
            if(vm.contact){setContact(0);notice("GO TO CJ'S HOUSE");}
            else fault="SCM THREAD";
            return;
        case 0x4f:if(x==61791)vm.contact=true;break;
        case 0x50:
            if(vm.depth>=8){fault="SCM STACK";return;}
            vm.stack[vm.depth++]=vm.pc;jumpTo();break;
        case 0x51:
            if(!vm.depth){fault="SCM RETURN";return;}
            vm.pc=vm.stack[--vm.depth];break;
        case 0xa1:case 0x362:warp(a[1].real(),a[2].real(),a[3].real());break;
        case 0xa5:
            park(x,a[1].real(),a[2].real(),a[3].real(),0);
            if(a[4].dest)*a[4].dest=x;
            goal={carX,carY};break;
        case 0xbc:case 0x3e5:if(!driving)notice("F / GET ON THE BMX");break;
        case 0xc0:minutes=x*60+y;break;
        case 0xd6:vm.condition=true;vm.remaining=x+1;break;
        case 0xdb:test(driving&&active.id==y);break;
        case 0xdf:test(driving);break;
        case 0xfe:case 0xff:
            test(room<0&&(c.op!=0xff||!driving)&&fabsf(px-a[1].real())<=a[4].real()&&
                 fabsf(py-a[2].real())<=a[5].real()&&fabsf(pz-a[3].real())<=a[6].real());break;
        case 0x109:money+=y;break;
        case 0x112:test(health<=0);break;
        case 0x119:test(active.id!=x);break;
        case 0x16a:vm.fade=x;break;
        case 0x16b:test(vm.fade>0);break;
        case 0x173:yaw=-a[1].real()*deg;break;
        case 0x175:heading=-a[1].real()*deg;break;
        case 0x186:goal={carX,carY};break;
        case 0x223:health=y;break;
        case 0x247:vehicle(active,x);break;
        case 0x248:test(active.id==x);break;
        case 0x256:case 0x3ee:test(health>0&&room<0);break;
        case 0x2a7:case 0x2a8:goal={a[0].real(),a[1].real()};break;
        case 0x417:{
            launch(x);int scene=x>=27?19+2*(x-27):x>=17?x-2:x==11?2:x>=15?8+2*(x-15):x-8;
            if(!fault)playScene(scene,scene+(x==11));
            return;
        }
        case 0x48f:ammo=0;armed=false;memset(rounds,0,sizeof rounds);break;
        // Presentation, unsupported world systems and scheduler hints. These
        // carry no return values on this thread. Never skip unknown branches.
        case 0xba:case 0xbe:case 0xd8:case 0x15f:case 0x160:
        case 0x164:case 0x169:case 0x18b:case 0x1b4:case 0x1b6:case 0x1b7:
        case 0x1c3:case 0x1e8:case 0x249:case 0x2a3:case 0x2b9:case 0x2eb:
        case 0x330:case 0x373:case 0x395:case 0x3a4:case 0x3d5:case 0x3e6:
        case 0x3f0:case 0x40d:case 0x41d:case 0x459:case 0x4bb:case 0x5d3:
        case 0x629:case 0x687:case 0x76c:case 0x776:case 0x792:case 0x7e0:
        case 0x7fb:case 0x91e:case 0x925:case 0x9ba:case 0xa0b:break;
        default:fault="SCM UNIMPLEMENTED";return;
        }
    }
}
void intro(){
    setContact(0);stage=INTRO;
    vm.base=logic.offsets[2];
    // Continue at the real post-cinematic branch, with the caller's return address.
    vm.pc=vm.base+6817;vm.stack[vm.depth++]=vm.base+18;
    dispatch(0);
}
Point destination(int m,int pc,int op,int first){
    auto c=instruction(m,pc,op);
    return {c.a[first].real(),c.a[first+1].real()};
}
int nearestTag(Point q){
    float best=1e9f;int result=0;
    for(int k=0;k<100;k++){
        auto t=logic.tags[k];float d=sq(q.x-t[0])+sq(q.y-t[1]);
        if(d<best){best=d;result=k;}
    }
    return result;
}
void tagTarget(Stage next,int pc){
    stage=next;goal=destination(13,pc,0x18a,0);
    auto t=logic.tags[nearestTag(goal)];goal={t[0],t[1]};spray=0;
}
void paint(int k){
    if(!got(1800+k)){take(1800+k);tagCount++;ding=.2f;}
}
#include "hood.inc"
void sweetMission(float,unsigned,unsigned);
void byMission(float);
void sevilleMission(float);
void losSantos(float,unsigned);
void mission(float dt,unsigned tap,unsigned keys){
    if(stage==CESAR||stage==OG_LOC||stage==RUNNING){dispatch(int(dt*1000));return;}
    if(stage>=WILLOW){losSantos(dt,tap);return;}
    if(stage>=SEVILLE){sevilleMission(dt);return;}
    if(stage>=ROLLIN&&stage<=GETAWAY){byMission(dt);return;}
    if(stage>=ORDER&&stage<=EXIT_STORE&&stage!=NINES){sweetMission(dt,tap,keys);return;}
    if(stage>=BDUP&&stage<=HOMEWARD){hoodMission(dt);return;}
    if(room>=0){
        if(tap&Action){
            int kind=doors[room].kind;
            if(kind==5&&stage==HAIR){
                money=max(0,money-25);stage=PIZZA;goal={2105.32f,-1806.49f};notice("CUT DONE / I TO LEAVE");
            }else if(kind==6||kind==9||kind==10||kind==16){
                if(money>0){money--;health=100;notice("HEALTH RESTORED");}
                if(stage==MEAL){stage=BACK;goal=destination(12,12516,0x18a,0);notice("TAKE RYDER HOME");}
            }
        }
        return;
    }
    if(stage==INTRO||stage==HOME||stage==RYDER||stage==SWEET||stage==HOOD||stage==DRIVE_THRU||stage==NINES||stage==DRIVE_BY||stage==SWEETS_GIRL){
        dispatch(int(dt*1000));return;
    }
    float d=range(goal.x,goal.y);
    if(stage==BIKES&&driving&&active.id==481){
        stage=UNDERPASS;goal=destination(11,7234,0xfe,1);notice("RIDE TO THE UNDERPASS");
    }else if(stage==UNDERPASS&&d<120&&fabsf(pz-23)<20){
        stage=GROVE;goal=destination(11,11494,0xfe,1);ding=.25f;notice("BACK TO GROVE STREET");
    }else if(stage==GROVE&&d<20&&fabsf(pz-13)<5){
        auto award=instruction(11,18224,0x998);
        respect+=award.a[0].value;stars=0;setContact(1);ding=.25f;notice("RESPECT +3 / FIND RYDER",4);
    }else if(stage==PICADOR&&driving&&active.id==600){
        stage=BARBER;goal=destination(12,2374,0xfe,1);notice("DRIVE TO THE BARBER");
    }else if(stage==BARBER&&d<225&&!driving){
        stage=HAIR;goal={2070.86f,-1793.84f};notice("I ENTER / E HAIRCUT");
    }else if(stage==PIZZA&&d<64&&!driving){
        stage=MEAL;notice("I ENTER / E BUY FOOD");
    }else if(stage==BACK&&d<144&&driving&&active.id==600){
        setContact(2);ding=.3f;notice("RYDER / FIND SWEET",4);
    }else if(stage==GREENWOOD&&driving&&active.id==492){
        stage=IDLEWOOD;goal=destination(13,2742,0x18a,0);
    }else if(stage==IDLEWOOD&&d<180){
        paint(nearestTag(destination(13,3688,0x7a6,0)));
        tagTarget(TAG1,6254);notice("ON FOOT / HOLD E TO SPRAY");
    }else if(stage==EAST&&d<225){
        tagTarget(TAG3,8361);
    }else if((spraying()||stage==FREE)&&!driving){
        int k=nearestTag(spraying()?goal:Point{px,py});auto t=logic.tags[k];
        if(range(t[0],t[1])<25&&fabsf(t[2]-pz)<6&&(keys&Action)){
            spray+=dt;
            if(spray>1.3f){
                paint(k);spray=0;
                if(stage==TAG1)tagTarget(TAG2,6281);
                else if(stage==TAG2){stage=EAST;goal=destination(13,7298,0x18a,0);}
                else if(stage==TAG3){crime(1);tagTarget(TAG4,8388);}
                else if(stage==TAG4)tagTarget(TAG5,10686);
                else if(stage==TAG5){stage=RETURN;goal=destination(13,12753,0x18a,0);}
            }
        }else spray=0;
    }else if(stage==RETURN&&d<100){
        money+=instruction(13,14819,0x109).a[1].value;
        respect+=instruction(13,14815,0x998).a[0].value;
        stars=0;setContact(3);ding=.3f;notice("TAGGING UP TURF / +200",4);
    }
}
