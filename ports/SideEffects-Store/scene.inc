// World coordinates use the single-player table and both chair rigs in level3.
void pointer(int x,int y){sprite(x,y,art.cursor[0],11,14);}
int pillMesh(int id){return id<3?id+1:34+id-3;}
void shadow(int x,int y,int w,int h){
    for(int j=-h;j<=h;j++){
        int r=w-(j*j*w)/(h*h+1);
        shade(x-r,y+j,2*r,1);
    }
}
void lamp(int x,int y,int r,u16 c){
    for(int j=-r;j<=r;j++){
        int w=int(sqrtf(float(r*r-j*j)));
        fill(x-w,y+j,2*w+1,1,c);
    }
}
void vitals(int who,int x,int y,bool large){
    auto& p=patient[who];
    int step=large?10:7,w=step*6+5,h=large?26:19;
    fill(x-w/2-3,y-3,w+6,h+7,0x1084);
    border(x-w/2-3,y-3,w+6,h+6,0x3a29);
    fill(x-w/2,y,w,h,0x0842);
    for(int row=0;row<2;row++){
        int count=row?min(p.resMax,6):p.hpMax;
        int life=row?p.res:p.hp;
        for(int i=0;i<count;i++){
            int xx=x+(2*i-count+1)*step/2,yy=y+(large?7:5)+row*step;
            u16 color=i<life?(row?0xb33e:0x47c8):0x2125;
            if(large&&i<life)icon(xx-4,yy-4,row);
            else{
                fill(xx-2,yy-1,5,2,color);fill(xx-1,yy+1,3,1,color);
                fill(xx,yy+2,1,1,color);
                if(!row)fill(xx,yy-1,1,1,ink);
            }
        }
    }
    if(p.resMax>6){fill(x-w/2,y+h/2,w,h/2,ink);num(x-12,y+h/2,p.res,purple);text(x,y+h/2,"/");num(x+7,y+h/2,p.resMax);}
    if(p.cure||p.invert)text(x-w/2+1,y+1,p.cure?"+":"V",p.cure?mint:purple);
    fill(x-w/2-1,y+h+2,w+2,1,who==turn?0x570c:0x9025);
}
void machines(const Camera& cam){
    for(int who=0;who<2;who++){
        auto& p=patient[who];float z=who?.8f:-1.02f;
        // Leads from the machine to the wrist. Keep them on the table plane.
        for(int j=0;j<=60;j++){
            float t=j/60.f;
            auto q=cam.project(2.03f-.64f*t,2.77f,z+(who?-1:1)*(.18f+.36f*sinf(t*4.3f)));
            int x=int(q.x),y=int(q.y);
            if(unsigned(x)>=W||unsigned(y)>=H||depth[y][x]>depthScale*q.z/cam.f+6)continue;
            fill(x,y,2,2,0x0842);fill(x,y,1,1,0x320a);
        }
        auto led=[&](float x,float offset,u16 color,int w,int h){
            Point pos=cam.project(x,3.14f,z+offset);
            fill(int(pos.x)-w/2,int(pos.y)-h/2,w,h,color);
        };
        for(int j=-24;j<=24;j++)led(1.99f,j*.022f,who?0x9906:0x458c,2,2);
        for(int row=0;row<2;row++){
            float x=row?2.18f:2.51f;
            int count=row?min(p.resMax,6):p.hpMax,life=row?p.res:p.hp;
            for(int j=-22;j<=22;j++)led(x,j*.023f,0x0842,9,3);
            for(int j=0;j<count;j++){
                float d=(j-(count-1)*.5f)*.16f;
                u16 c=j>=life?0x2125:row?0xb33e:0x47c8;
                led(x,d,c,4,2);led(x-.03f,d-.029f,c,2,2);
            }
        }
        auto pos=cam.project(2.13f,3.16f,z-.6f);
        if(p.cure||p.invert)text(int(pos.x),int(pos.y),p.cure?"+":"V",p.cure?mint:purple);
        if(p.resMax>6)num(int(pos.x)+8,int(pos.y),p.res,purple);
    }
}
void tracker(int who,int x,int y){
    if(!enabled(Quest))return;
    fill(x-24,y-6,48,13,0x1062);border(x-24,y-6,48,13,0x5328);
    for(int i=0;i<3;i++){
        int xx=x-22+11*i;
        icon(xx,y-4,2+goal[i]);
        if(i<patient[who].progress)fill(xx,y,9,2,mint);
        if(i==patient[who].progress)border(xx-1,y-5,11,11,paper);
    }
    border(x+11,y-5,12,11,edge);icon(x+12,y-4,0);
}
void holder(int who,int x,int y,int step,bool focusMode=false){
    int width=step*5+7,h=int(step*(who&&!focusMode?.47f:.68f));
    auto& p=patient[who];
    shadow(x,y+3,width/2+3,h);
    draw(22,0,x,y,width,0,who&&!focusMode?.41f:1.05f,21000,.82f);
    border(x-width/2,y-h,width,2*h+1,0x534a);
    for(int i=0;i<5;i++){
        int xx=x+(i-2)*step;
        bool sel=focusMode&&i==(who?target:slot);
        border(xx-step/2+2,y-h+3,step-3,2*h-5,sel?white:0x73ac);
        if(i>=p.count)continue;
        int id=p.items[i].id;
        shadow(xx,y+2,step/3,step/5);
        tool(id,xx,y-(sel?3:0),sel?step:step-4,.36f+(sel?.33f*sinf(clockSec*2):0));
        if(focusMode&&id==Swap)num(xx-12,y-15,p.items[i].lives,mint);
        if(sel)pointer(xx+4,y+3);
    }
}
Point placePill(const Camera& cam,int slotID){
    // Positions survive removal of a pill. Mirror and rotate the scatter per deal.
    constexpr int8_t spots[][2]={{-25,10},{8,-7},{23,19},{-10,-19},{-3,4},{30,-5},
        {-29,-7},{9,17},{-15,-4},{0,-18},{24,6},{-24,-19},{12,5}};
    int sx,sy;
    if(slotID<13&&!(layout&256)){sx=spots[slotID][0];sy=spots[slotID][1];}
    else{sx=(slotID%6)*12-30;sy=(slotID/6)*12-18;}
    if(layout&1)sx=-sx;
    if(layout&2)sy=-sy;
    int jitter=(layout&255)*(slotID+1);
    sx+=jitter%3-1;sy+=(jitter/3)%3-1;
    // Unproject to the surface, then use that same position in both cameras.
    float v=(sy-2.5f)/tableCam.f;
    float z=(tableCam.height-2.85f)*(tableCam.cp-v*tableCam.sp)/(tableCam.sp+v*tableCam.cp)+tableCam.z;
    float x=sx/tableCam.project(0,2.85f,z).z;
    return cam.project(x,2.85f,z);
}
void scattered(const Camera& cam,bool active){
    for(int i=0;i<total;i++){
        auto& pill=pills[i];
        if(i==chosen&&(mode==Swallow||(mode==Effect&&used==Clamp)))continue;
        bool sel=active&&i==chosen;
        auto pos=placePill(cam,pill.place);
        int x=int(pos.x),y=int(pos.y);
        float size=min(10.f,pos.z*(pill.type%3==1?.202f:.27f));
        shadow(x+1,y+2,int(size*.63f),2);
        float angle=(pill.place*37+layout)*.41f;
        if(mode==Drop&&pill.type==dropType){
            float t=clamp(age*1.72f-.035f*(pill.place%6),0.f,1.f);
            x=120+int((x-120)*t);y=int(-18+(y+18)*t-4*fabsf(sinf(15.71f*t))*(1-t));
            angle+=5*t;
        }
        if(sel){
            int r=int(size*.62f)+2;
            for(int j:{-1,1})for(int k:{-1,1}){
                fill(x+j*r-(j>0?2:0),y+k*r,3,1,paper);
                fill(x+j*r,y+k*r-(k>0?2:0),1,3,paper);
            }
        }
        draw(pillMesh(pill.type),0,x,y,size+(sel?2:0),.12f,.1f,30500,sel?2.16f:1.85f,angle);
        if(pill.known&1){
            lamp(x,y,4,pill.bad?0xe104:0xfd26);
            fill(x-2,y-1,1,1,ink);fill(x+2,y-1,1,1,ink);
            fill(x-1,y+(pill.bad?1:2),3,1,ink);fill(x-2,y+(pill.bad?2:1),1,1,ink);fill(x+2,y+(pill.bad?2:1),1,1,ink);
        }
        if(pill.mult>1)text(x-2,y-11,"X",gold);
    }
    if(active){
        auto pr=placePill(cam,pills[chosen].place);
        pointer(int(pr.x)+3,int(pr.y)+3);
    }
}
float reaction(){
    float pose=fmodf(clockSec*4,265);
    if(mode==Dispense||mode==Drop)return 0;
    if(mode==Bag||mode==Trade)return 425+fmodf(age,5.f)*3.8f;
    if(mode==Swallow&&recipient)pose=266+min(12.99f,age*10);
    if(mode==Result&&recipient&&delta<0&&patient[1].hp)pose=280+min(26.99f,age*8);
    if((mode==Over||mode==Result)&&!patient[1].hp)pose=308+deathAnim*12+(mode==Over?11.f:min(11.f,age*9));
    if(mode==Effect){
        int type=used==Spider?0:used==Clamp?1:used==Lobotomy?2:used==Pliers?3:used==Shock?4:-1;
        if(type>=0&&recipient)pose=344+16*type+min(15.f,age*15);
        if(used==Spider)pose=turn?344+min(15.f,age*30):445+clamp(age*30-15,0.f,15.f);
    }
    return pose;
}
void closeUp(int who,float pose){
    room(lens(.5f,4.7f,.73f,.02f,-.27f,160));
    showMutation=who;
    draw(0,pose,120,175,105,.32f*sinf(age*2.7f),-.08f,12000,1.12f);
    showMutation=-1;
}
void symptoms(){
    float t=clockSec-visionAt;
    if(t>=2.6f||speed)return;
    int amount=int((vision>=3?9:6)*(1-t/2.6f));
    if(!amount)return;
    // LCD variants of double vision, wobble and hue shift. Use only a scanline.
    u16 line[W];
    for(int y=0;y<H;y++){
        auto row=screen[y];
        if(vision%3==0){
            for(int x=W-1;x>=amount;x--)
                row[x]=flip((flip(row[x])&0x7ff)|(flip(row[x-amount])&0xf800));
        }else if(vision%3==1){
            int d=int(amount*sinf(y*.12f+t*6));
            memcpy(line,row,sizeof line);
            for(int x=0;x<W;x++)row[x]=line[clamp(x+d,0,W-1)];
        }else{
            for(int x=0;x<W;x++){
                int c=flip(row[x]);
                int shift=(((c&31)-(c>>11))*amount)/10;
                row[x]=flip(c+shift*2047);
            }
        }
    }
}
float cameraLift,lean;
void table(bool far,bool active){
    float t=cameraLift*cameraLift*(3-2*cameraLift);
    float x=(.12f*sinf(clockSec*.87f)+lean)*t;
    Camera cam=lens(x,5.78f-1.36f*t,-2.37f-.73f*t,.971f-.765f*t,-x*.205f,130+33*t);
    if(mode==Dispense)cam=lens(0,4.65f,-2.09f,.302f,0,144);
    room(cam);
    seated(cam,1,reaction());
    seated(cam,0,0,true);
    auto rear=cam.project(0,2.78f,1.62f);
    holder(1,int(rear.x),int(rear.y)-4,far?13:12);
    tracker(1,int(rear.x),int(rear.y)+9-int(t*2));
    auto front=cam.project(0,2.78f,-1.7f);
    if(front.y<160){
        holder(0,int(front.x),int(front.y)-4,17);
        tracker(0,int(front.x),int(front.y)-21);
    }
    machines(cam);
    scattered(cam,active);
}
void ticket(){
    float t=clamp(age/1.6f,0.f,1.f);t=t*t*(3-2*t);
    room(lens(-1.73f+.52f*t,4.93f-.93f*t,-9.83f+4.13f*t,.19f-.04f*t,.175f*(1-t),181),Reception);
    if(age<1.6f)return;
    fill(41,15,144,82,0x0843);border(40,14,146,84,0x42eb);
    for(int y=16;y<97;y+=3)fill(42,y,142,1,0x10c4);
    fill(49,102,127,5,0x1083);
    lamp(112,118,11,0x1063);lamp(112,117,9,0x7903);lamp(112,115,8,0xe965);
}
