struct Record{
    int step,shocks,pay,danger,marks[5];
    bool paper,stopped;
    float time,charge,writing,lift;
}rec;
bool recPaper(){return rec.paper;}
bool holdVoice(){return page==Tape&&rec.stopped;}
void beginSalvage(){
    rec={};rec.pay=reward[r.day-1];enter(Alley);music(28);speak(84);
}
void recordStep(int i){
    rec.step=i;rec.paper=false;rec.stopped=false;rec.writing=0;menu=2;
    speak(87+i);
}
void finishSalvage(bool success){
    r.robots|=1<<(r.day-1);
    if(success)r.cash+=rec.pay;
    else rec.pay=0;
    r.profit=rec.pay;r.phase=4;save();speak(success?93:-1);music(28);enter(Result);
}
void salvage(unsigned t,float dt){
    rec.lift=clamp(rec.lift+(rec.paper?1:-1)*dt*5,0.f,1.f);
    if(page==Result){if(t&ok)goDay();return;}
    if(page==Alley){
        if(dx(t)||dy(t))menu^=1;
        if(t&ok){
            if(menu){goDay();return;}
            enter(Tape);recordStep(0);
        }
        return;
    }
    if(rec.step==0){
        if(!channels[1].size||t&ok)recordStep(1);
        return;
    }
    rec.charge-=dt;
    if((t&Jump)&&!rec.paper&&rec.charge<=0){
        rec.charge=4;rec.danger=roll(4)*100;play(86);
        if(++rec.shocks>3)rec.pay=max(100,rec.pay-reward[r.day-1]/2);
    }
    if(t&(Brake|Gas|Map)){rec.paper=!rec.paper;play(13);}
    if(!rec.paper&&t&Hand&&channels[1].size){rec.stopped=!rec.stopped;play(25);}
    if(!rec.stopped&&(rec.time+=dt)>=10){
        rec.time-=10;rec.danger+=100+roll(51);
    }
    if(rec.paper){
        if((rec.writing+=dt)>=1){rec.danger+=1+roll(10);rec.writing--;}
        menu=wrap(menu+dx(t),3);
        if(t&Start){
            if(channels[1].size){error("WAIT FOR THE END OF THE PROMPT");return;}
            rec.marks[rec.step-1]=menu+1;play(30);
            if(rec.step==5){finishSalvage(true);return;}
            recordStep(rec.step+1);
        }
    }
    music(28,rec.danger>=750?94+r.day:-1);
    if(rec.danger>=1200)scare(r.day-1);
}
void drawSalvage(){
    int i=r.day-1;
    backdrop(poses[i*3+(rec.danger>500?2:rec.danger>250?1:0)]);
    if(page==Alley){
        sprite(2933,119,49);sprite(2934,119,68);
        image(420,85,menu?47:66,6,4);image(2946,220,4);
    }else if(page==Result){
        stripe(24,r.profit?"SALVAGE COMPLETE":"YOU LOST THE SALVAGE");
    }else if(rec.step==0)image(2946,220,4);
    else if(rec.lift>0){
        int top=int((1-rec.lift)*135);
        image(2888,18,top);
        for(int j=0;j<5;j++){
            int y=top+35+j*14+(j>2);
            if(rec.marks[j])mid(1462,8,8,112+(rec.marks[j]-1)*25,y);
            if(j==rec.step-1)border(108+menu*25,y-4,9,9,white);
        }
        tiny(103,top+107,"NO  YES   UNSURE",ink);
    }else{
        if(rec.charge>3.76f)fill(0,0,W,H,white);
        mid(rec.stopped?787:788,11,11,11,122);mid(1591,11,11,24,122);
        if(rec.charge>0)bar(19,129,11,2,int(400-100*rec.charge),400,sky);
        sprite(3037,118,127);
        if(!channels[1].size&&int(age*3)%2)tiny(101,114,"DOCUMENT");
    }
    if(!rec.paper){image(3036,169,124);smallNum(237,124,page==Result?r.profit:rec.pay,white,true);}
}
