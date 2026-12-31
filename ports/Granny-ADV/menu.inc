FILE* exhibit;
Clip gunPose;
u16 stance[2][14*28+2];
int dropdown=-1;
int qualityIndex(){return opt.quality&4?1:(opt.quality&1)*2;}
const char* qualityName(int i){return i==0?tr("НИЗ","LOW"):i==1?tr("СРЕД","MEDIUM"):tr("ВЫС","HIGH");}
constexpr u16 chalk=0xef5b,blood=0xb082;
int artCache=-1,exhibitKey=-1;
float spin;
bool init(){
    opt={u8(systemLocale()==1),2,0,0,0,1,1,3,1};
    FILE* f=fopen(BASE "state.sav","rb");
    bool haveSave=readAt(f,0,memory,1024);if(!haveSave)saveError=true;
    if(f)fclose(f);
    f=fopen(BASE "nav.bin","rb");bool ok=readAt(f,0,&nav,sizeof nav);if(f)fclose(f);
    if(ok&&haveSave)restore(memory);
    art=fopen(BASE "art.bin","rb");world=fopen(BASE "world.bin","rb");
    actors=fopen(BASE "actors.bin","rb");audio=fopen(BASE "audio.bin","rb");
    models=fopen(BASE "models.bin","rb");textures=fopen(BASE "textures.bin","rb");
    motion=fopen(BASE "motion.bin","rb");exhibit=fopen(BASE "exhibit.bin","rb");
    views=fopen(BASE "views.bin","rb");cuts=fopen(BASE "cuts.bin","rb");
    clothing=fopen(BASE "skin.bin","rb");
    if(!readAt(art,uiGun*8,&gunPose,8)||gunPose.size<28)return false;
    for(int i=0;i<2;i++)if(!block(art,uiStance+i,stance[i],sizeof stance[i]))return false;
    if(!readAt(clothing,0,&skinFaces,4)||skinFaces>1730||!readAt(clothing,4,seam,skinFaces*6))return false;
    return ok&&art&&world&&actors&&models&&textures&&motion&&exhibit&&views&&cuts&&readAt(audio,0,clips,sizeof clips);
}
void bg(int id){
    if(page>=0||artCache!=id){
        page=-1;artCache=id;
        if(!block(art,id,memory,sizeof memory)){failed=true;return;}
    }
    memcpy(screen,memory,sizeof screen);
}
void stamp(int id,int x,int y,float angle=0,float alpha=1){
    auto p=&depth[0][0];
    if(id==uiStance||id==uiStance+1)p=stance[id-uiStance];
    else if(!block(art,id,depth,sizeof depth)){failed=true;return;}
    int w=p[0],h=p[1];p+=2;
    if(w>240||h>135||w*h>32398)return;
    if(x==-1)x=(W-w)/2;
    float cs=cosf(angle),sn=sinf(angle);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int u=i,v=j;
        if(angle){
            u=int(w*.5f+(i-w*.5f)*cs-(j-h*.5f)*sn);
            v=int(h*.5f+(i-w*.5f)*sn+(j-h*.5f)*cs);
            if(unsigned(u)>=w||unsigned(v)>=h)continue;
        }
        u16 c=p[v*w+u];
        if(c&&unsigned(y+j)<H&&unsigned(x+i)<W){
            if(alpha<1){u16 a=flip(c);c=flip((int((a>>11)*alpha)<<11)|(int(((a>>5)&63)*alpha)<<5)|int((a&31)*alpha));}
            screen[y+j][x+i]=c;
        }
    }
}
struct Cut{u32 frames;float duration;};
struct Shot{V eye;float yaw,pitch,roll,room;};
float shotDuration;
void cinema(int id,float time,bool repeat){
    Clip c;Cut info;Shot s={};
    if(!readAt(cuts,id*8,&c,8)||!readAt(cuts,c.offset,&info,8)||!info.frames||info.duration<=0){failed=true;return;}
    shotDuration=info.duration;
    float f=time/info.duration;f=repeat?f-int(f):min(f,1.f);
    int k=int(f*(info.frames-1)),size=id>=215?24:28;
    if(!readAt(cuts,c.offset+8+k*size,&s,size)){failed=true;return;}
    if(id>=215){
        if(id==215)stamp(15,107,48,s.yaw);
        else stamp(27+id-216,(id==216?91:id==219?68:id==220?106:45)+int(s.eye.x*.14f),id==220?53:38-int(s.eye.y*.14f),s.yaw,s.eye.z);
        return;
    }
    camera(s.eye,s.yaw,s.pitch,112);cam.rc=cosf(s.roll);cam.rs=sinf(s.roll);
    house(int(s.room));
    if(g.opt.level||mode==Gallery){
        int skin=g.opt.theme*6;
        if(id==212||id==214)actor(skin,int(time*3),{-.6f,-.72f,16.9f},0);
        if(id==214)actor(50,0,{-.42f,.65f,17.92f},0,.85f);
        if(id==134)actor(skin+1,int(time*12),{26.7f,2.4f,-26.6f+time*.65f},pi);
        if(id==146)actor(skin+1,int(time*12),{8.f+time*.34f,1.4f,0},pi*.5f);
        if(id==165||id==166)actor(skin+4,int(time*4),{.4f,7.44f,-2.8f},0);
    }
    lighting();
}
int wrap(int x,int n){return (x%n+n)%n;}
int total(){return tab==0?MeshCount:tab==1?Texture2DCount:tab==2?AnimationClipCount:32;}
void handle(unsigned t,unsigned keys,float dt){
    int move=int(bool(t&Brake))-int(bool(t&Gas)),dir=int(bool(t&Right))-int(bool(t&Left));
    bool ok=t&(Action|Hand|Start),cancel=t&Pause;
    if(t&&(mode==Title||mode==Setup||mode==Paused||mode==Leave||mode==Confirm))play(6);
    switch(mode){
    case Title:
        menu=wrap(menu+move+dir,4);
        if(cancel)menu=3;
        if(ok){
            if(menu==0)enter(Setup);
            else if(menu==1&&g.live){resetTransient();enter(Game);}
            else if(menu==1){back=Title;enter(Help);}
            else if(menu==2){tab=3;indexID=0;spin=pi;enter(Gallery);}
            else{
#ifdef __XTENSA__
                software_reset();
#endif
            }
        }break;
    case Setup:{
        if(dropdown>=0){
            dropdown=wrap(dropdown+move+dir,menu==1?5:menu==2?4:3);
            if(ok){
                if(menu==1)opt.level=dropdown;
                else if(menu==2)opt.theme=dropdown;
                else opt.quality=(opt.quality&2)|(dropdown==1?4:dropdown/2);
            }
            if(ok||cancel)dropdown=-1;
            break;
        }
        menu=wrap(menu+move,11);int d=dir?dir:ok?1:0;
        if(cancel||(menu==10&&ok)){store();enter(Title);break;}
        if(menu==0&&ok){store();enter(g.live?Confirm:Info,g.live?1:0);break;}
        if(ok&&(menu==1||menu==2||menu==8)){dropdown=menu==1?opt.level:menu==2?opt.theme:qualityIndex();break;}
        if(d)switch(menu){
            case 1:opt.level=wrap(opt.level+d,5);break;
            case 2:opt.theme=wrap(opt.theme+d,4);break;
            case 3:opt.dark^=1;break;
            case 4:opt.extra^=1;break;
            case 5:opt.music^=1;break;
            case 6:opt.fx^=1;break;
            case 7:opt.quality^=2;break; // bit 1 disables the injured gait
            case 8:{int q=wrap(qualityIndex()+d,3);opt.quality=(opt.quality&2)|(q==1?4:q/2);break;}
            case 9:opt.en^=1;break;
        }
        break;}
    case Confirm:case Leave:
        if(dir||move)menu^=1;
        if(cancel||(ok&&menu))enter(mode==Leave?Paused:Setup);
        else if(ok){
            if(mode==Leave){store();enter(Title,1);}
            else enter(Info);
        }break;
    case Info:if(cancel)enter(Setup);else if(ok)startGame();break;
    case Day:
        if(age>2||ok){
            cutID=107+(g.day-1)%3;shotDuration=13;
            enter(ok?Game:Opening);
        }break;
    case Opening:if(ok||cancel||age>=shotDuration){
        enter(Game);if(g.day==1&&!ok&&!cancel)say("",uiMessage+opt.en*4+2);
    }break;
    case Outro:if(ok||cancel||age>=shotDuration)enter(End);break;
    case Paused:
        menu=wrap(menu+move,4);
        if(menu<2&&dir)menu^=1;
        if(cancel||(menu==0&&ok))enter(Game);
        else if(t&SaveGame){enter(Game);saveNow();}
        else if(t&Map){enter(Game);guide();}
        else if(t&Use){back=Paused;enter(Help);}
        else if(menu==1&&ok)enter(Leave,1);
        else if(menu==2&&(dir||ok))opt.music^=1;
        else if(menu==3&&(dir||ok))opt.speed=1+wrap(opt.speed-1+(dir?dir:1),5);
        break;
    case Help:if(ok||cancel)enter(back,back==Title?1:0);break;
    case Hit:
        if(age>1.65f){if(g.day==5)finish(0);else{drop();g.day++;wake();}}break;
    case End:if(ok||cancel)enter(Title);break;
    case Gallery:
        if(cancel){enter(Title,2);break;}
        if(move||t&Map){tab=wrap(tab+(move?move:1),4);indexID=tab==0?115:tab==2?178:0;age=0;}
        if(dir||ok||t&(PrevWeapon|NextWeapon)){
            indexID=wrap(indexID+dir+int(ok)+10*(int(bool(t&NextWeapon))-int(bool(t&PrevWeapon))),total());age=0;
        }
        spin+=dt*((keys&LookLeft)?-2.f:(keys&LookRight)?2.f:.32f);
        break;
    default:break;
    }
}
void title(){
    bg(uiTitle+opt.theme);
    stamp(uiSlot+opt.en*2+bool(g.live),10,57);
    constexpr int mid[]={39,67,94,120};
    border(8,mid[menu]-13,55,26,chalk);
    stamp((int(age*1.1f)%8==7)?14:13,154,111);
    if(opt.theme==1)stamp(16+(int(age)&1),132,11);
    if(saveError)text(3,126,"STATE.SAV?",scarlet);
}
void settings(){
    bg(uiSetup+opt.theme+opt.en*4);
    center(51,levelName(opt.level),ink,33);center(20,themeName(opt.theme),ink,95);
    center(51,qualityName(qualityIndex()),ink,199);
    text(219,89,opt.en?"EN":"RU",chalk);
    constexpr int rect[][4]={{166,112,70,21},{3,45,69,19},{62,14,75,19},{152,15,17,17},
        {202,15,17,17},{86,46,17,17},{217,66,17,17},{133,46,17,17},{171,45,65,19},{216,86,18,14},{5,112,51,21}};
    bool checks[]={bool(opt.dark||opt.level==4),bool(opt.extra||opt.level>=3),bool(opt.music),bool(opt.fx),!(opt.quality&2)};
    for(int i=0;i<5;i++)if(checks[i])stamp(uiCheck,rect[3+i][0]+3,rect[3+i][1]+4);
    auto r=rect[menu];border(r[0],r[1],r[2],r[3],gold);
    stamp(uiLevel+5*opt.en+opt.level,64,65);
    Clip rec;Cut q;float a=0;
    if(readAt(cuts,215*8,&rec,8)&&readAt(cuts,rec.offset,&q,8)&&q.frames)
        readAt(cuts,rec.offset+20+24*(int(age*18)%q.frames),&a,4);
    stamp(15,17,72,a);
    if(dropdown>=0){
        int x=r[0]+2,y=r[1]+17,w=r[2]-4,n=menu==1?5:menu==2?4:3;
        fill(x,y,w,n*12,0xffff);
        for(int i=0;i<n;i++){
            if(i==dropdown)fill(x,y+12*i,w,12,0x52ac);
            center(y+2+12*i,menu==1?levelName(i):menu==2?themeName(i):qualityName(i),i==dropdown?0xffff:ink,x+w/2);
        }
    }
}
void header(const char* s){fill(0,0,W,16,0x0841);center(4,s,chalk);fill(0,15,W,1,blood);}
void staticMenu(){
    if(mode==Title){title();return;}
    if(mode==Setup){settings();return;}
    if(mode==Paused||mode==Leave){
        memcpy(screen,memory,sizeof screen);shade(0,0,W,H);
        if(mode==Paused){
            stamp(uiPause+opt.en,27,12);
            if(opt.music)stamp(uiCheck,140,32);
            fill(72,69,96,3,dim);fill(72,69,24*(opt.speed-1),3,chalk);
            fill(69+(opt.speed-1)*24,65,7,11,0xffff);
            constexpr int boxes[][4]={{141,90,60,22},{39,90,60,22},{137,28,17,17},{65,62,110,17}};
            auto b=boxes[menu];border(b[0],b[1],b[2],b[3],gold);
            center(125,tr("F ПОМОЩЬ   P ЗАПИСЬ   TAB ПУТЬ","F HELP   P SAVE   TAB HINT"),chalk);
            return;
        }
    }else fill(0,0,W,H,0);
    if(mode==Day){
        stamp(uiDays+g.day-1,-1,g.day==5?86:98,0,min(1.f,age*2));
    }else if(mode==Info)bg(uiInfo+opt.en);
    else if(mode==Help){
        header(label(14));
        for(int i=0;i<8;i++)center(26+i*11,hintLine(i),chalk);
        center(122,"< ENTER >",dim);
    }else if(mode==Confirm||mode==Leave){
        stamp(uiQuestion+opt.en*2+(mode==Leave),23,29);
        fill(menu?151:53,96,36,1,chalk);
    }else if(mode==End){
        if(g.outcome&&!g.opt.level)stamp(uiPractice+opt.en,-1,16);
        else stamp(uiEnd+bool(g.outcome),-1,51);
    }
}
void gallery(){
    artCache=actorOff=-1;
    fill(0,0,W,H,0x1082);char name[33]={};
    camera({0,0,-2.4f},0,0,120);
    if(tab==3){
        bool granny=indexID<24;
        actor(indexID,int(age*10),granny?V{0,-2.3f,3.55f}:V{0,-.8f,1},spin,granny?1:2.6f);
        static const char* title[]={"IDLE","WALK","HIT","ARROW","LOOK","BED","SPIDER","BITE","RAVEN","FLY","RAT","MOTHER","SPIDER MOM","ATTACK"};
        strcpy(name,title[granny?indexID%6:indexID-18]);
    }else{
        FILE* file=tab==0?models:tab==1?textures:motion;Clip rec;
        if(!readAt(file,indexID*8,&rec,8)||!readAt(file,rec.offset,name,32)){failed=true;return;}
        if(tab==1){
            if(!readAt(file,rec.offset+36,screen,sizeof screen))failed=true;
        }else{
            int id=indexID+(tab==0?AnimationClipCount:0);Clip c,info;
            if(!readAt(exhibit,id*8,&c,8)||!readAt(exhibit,c.offset,&info,8)){failed=true;return;}
            if(info.size&&info.offset<=32768){
                int off=c.offset+8+(int(age*10)%info.size)*info.offset;
                drawPose(exhibit,off,info.offset,{0,0,0},spin,tab==0?1:2);
            }else if(tab==2)cinema(indexID,age,true);
        }
    }
    fill(0,0,W,13,0);center(3,label(20+tab),chalk);num(4,3,indexID+1);num(210,3,total(),dim);
    fill(0,120,W,15,0);center(124,name,chalk);
}
void bloodOverlay(int id,int amount){
    if(!block(art,uiBlood+id,depth,sizeof depth)){failed=true;return;}
    auto mask=reinterpret_cast<u8*>(depth);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int a=(*mask++*amount)>>8;if(!a)continue;
        u16 c=flip(screen[y][x]);int k=256-a;
        screen[y][x]=flip((((c>>11)*k+24*a)>>8)<<11|((((c>>5)&63)*k)>>8)<<5|((c&31)*k>>8));
    }
}
void hud(){
    if(g.hidden){fill(0,0,W,33,0);fill(0,102,W,33,0);}
    if(!g.hidden){shade(118,65,4,4);fill(119,66,2,2,0xffff);}
    bool low=g.crouch||g.hidden;stamp(uiStance+low,5,low?10:3);
    if(g.held==15||g.held==gun)num(225,6,g.ammo,0xffff);
    if(focus>=0&&!(notice>0&&noticeArt>=uiNeed)){
        if(focus<NI)stamp(uiItem+opt.en*35+(fullGun(focus)?gun:focus),-1,g.pitch<-.42f?20:79);
        else{center(84,target(focus),0,121);center(83,target(focus),0xffff);}
    }
    if(notice>0||trapTime>0){
        const char* line=trapTime>0?tr("E - ОСВОБОДИТЬСЯ","E - BREAK FREE"):msg;
        if(!trapTime&&noticeArt>=0)stamp(noticeArt,-1,noticeArt>=uiNeed?79:3);
        else{center(8,line,0,121);center(7,line,0xffff);}
    }
    if(routeTarget>=0){
        if(guidedItem>=0&&g.items[guidedItem]>=0)routeTarget=g.items[guidedItem];
        int next=route(g.loc,routeTarget,true);
        if(next>=0){
            V v=(next==g.loc?destination():portal(g.loc,next))-g.pos;
            float a=atan2f(v.x,v.z)-g.yaw;
            float angle=atan2f(sinf(a),cosf(a));
            int x=120+int(clamp(angle,-1.7f,1.7f)*58);
            shade(71,119,102,15);center(123,target(60+g.route),chalk);
            for(int j=0;j<5;j++)fill(x-j,111-j,1+j*2,1,gold);
        }
    }
    if(saveError)text(180,23,"SAVE?",scarlet);
}
void gameView(){
    artCache=-1;
    float bob=moving?.07f*sinf(stepTime*12.82f):0;
    if(moving&&g.day>=3&&!(g.opt.quality&2)&&!g.crouch)bob-=.17f*max(0.f,sinf(stepTime*12.82f));
    float h=g.hidden?.7f:g.crouch?1.58f:3.34f;
    camera(g.pos+V{0,h+bob,0},g.yaw,g.pitch,112);
    if(mode==Hit&&!attacker){
        camera(g.foe+V{sinf(aiYaw)*2.65f,3.85f,cosf(aiYaw)*2.65f},aiYaw+pi,.08f,120);
    }
    house();
    if(mode==Hit){
        if(!attacker)actor(g.opt.theme*6+2,min(13,int(age*9)),g.foe,aiYaw);
        else {
            camera({0,0,0},0,0,110);
            actor(attacker==1?31:25,min(13,int(age*12)),{0,-1,3.8f-min(1.f,age)*1.8f},pi,4);
        }
        if(age>.6f)bloodOverlay(attacker?1:0,min(256,int((age-.6f)*900)));
        if(age>1.18f){shade(0,0,W,H);fill(0,0,W,int((age-1.18f)*290),0);}
        return;
    }
    auto visible=[](V p){auto v=cam.view(p);return v.z>-.7f&&v.z<20&&fabsf(v.x)<v.z*1.2f+1.6f;};
    for(int i=0;i<NI;i++)if(g.items[i]>=0){
        auto& b=bodies[i];V p=b.floor;
        if(!visible(p))continue;
        if(!b.sampled){b.surface=surfaceAt(p);b.sampled=true;}
        p.y+=(b.flying?b.lift:b.surface)+.009f;
        auto f=frames[32+i];
        if(fullGun(i))drawPose(art,gunPose.offset,gunPose.size,p,b.yaw,2.4f,false,true,b.roll,b.floor.y+b.surface);
        else drawPose(actors,f.off,f.size,p,b.yaw,1.35f,false,true,b.roll,b.floor.y+b.surface);
    }
    if(g.trap>=0)actor(51,0,centerOf(g.trap)+V{0,.12f,0},0,2);
    auto creature=[](int id,int loc,float height,float scale){
        V p=centerOf(loc)+V{0,height,0};if((p-g.pos).len()<13)actor(id,int(clockTime*10),p,atan2f(g.pos.x-p.x,g.pos.z-p.z),scale);
    };
    creature(g.events&bit(9)?27:26,10,1.25f,2);
    creature(g.events&bit(10)?24:25,416,0,2.4f);
    creature(29,705,0,4.4f);
    if(g.opt.level&&visible(g.beast))actor(30,g.beastRest?0:int(clockTime*11),g.beast,atan2f(g.pos.x-g.beast.x,g.pos.z-g.beast.z),4);
    if(g.opt.theme==3)creature(28,363,.04f,1.8f);
    if(g.opt.level&&visible(g.foe+V{0,2,0})){
        int act=g.stun?3:g.hidden&&g.seen?5:chasing||g.enemy!=g.goal?1:g.hunt?4:0;
        actor(g.opt.theme*6+act,int(clockTime*(act==1?12:5)),g.foe,aiYaw);
    }
    lighting();
    if(g.held>=0&&!g.hidden){
        camera({0,0,0},0,0,112);
        if(g.held==gun)drawPose(art,gunPose.offset,gunPose.size,{1.1f,-.82f+bob,2.6f},-.31f,2.6f);
        else actor(32+g.held,0,{1.9f,-1.05f+bob,2.55f},-.65f,1.34f);
    }
    if(trapTime>0)bloodOverlay(2,180);
    hud();
}
void paint(){
    if(mode==Game||mode==Hit)gameView();
    else if(mode==Opening||mode==Outro)cinema(cutID,age,false);
    else if(mode==Gallery)gallery();
    else staticMenu();
}
