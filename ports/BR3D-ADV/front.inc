// Menu scene: the mesh, sprite sheet and a larger label cache share one bank.
constexpr u16 white=0xffff,cream=0xffbc,selected=0xff28;
u16 intensity(u16 rgb,int k){
    unsigned n=std::clamp(k,0,32);
    return (((rgb&0xf81f)*n>>5)&0xf81f)|(((rgb&0x07e0)*n>>5)&0x07e0);
}
void fade(int k){
    if(k>=32)return;
    for(auto& row:screen)for(auto& c:row)c=flip(intensity(flip(c),k));
}
const u8* label(int id){
    static FILE* file;
    static u8 cache[4][1024];
    static unsigned bankNumber,tag[24],hand;
    if(bankNumber!=world::bankChanges){
        bankNumber=world::bankChanges;memset(tag,0,sizeof tag);hand=0;
    }
    bool menuBank=world::currentBank==2;
    unsigned count=menuBank?24:4;
    unsigned index=prefs.lang*ui::COUNT+id;
    unsigned slot=0;
    while(slot<count && tag[slot]!=index+1)++slot;
    bool load=slot==count;
    if(load)slot=hand++%count;
    u8* p=menuBank?art.bank+world::labelsAt+1024*slot:cache[slot];
    if(load){
        if(!file)file=fopen(DATA_DIR "LANG.BIN","rb");
        if(!file || fseek(file,index*1024,SEEK_SET) || fread(p,1,1024,file)!=1024 ||
           (p[2]!=1 && p[2]!=2) || p[0]*p[1]*p[2]>8160){
            error="BAD LANG.BIN";memset(p,0,4);
        }
        tag[slot]=index+1;
    }
    return p;
}
void word(int id,int x,int y,u16 color=white,bool left=false,int reveal=240){
    const u8* p=label(id);
    int w=p[0],h=p[1],b=p[2];
    if(!left)x-=w/2;
    u16 ink[]={0,flip(intensity(color,12)),flip(intensity(color,23)),flip(color)};
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        if(unsigned(x+i)>=240 || unsigned(y+j)>=135 || i>=reveal)continue;
        int bit=(j*w+i)*b;
        int v=(p[4+(bit>>3)]>>(8-b-(bit&7)))&((1<<b)-1);
        if(v)screen[y+j][x+i]=ink[b==1?3:v];
    }
}
void sprite(ui::Sprite s,int x,int y,float radians=0){
    const u8* data=art.bank+world::graphicsAt+s.at;
    int sn=int(sinf(radians)*1024),cs=int(cosf(radians)*1024);
    for(int j=0;j<s.h;j++)for(int i=0;i<s.w;i++){
        int a=i,b=j;
        if(radians){
            int dx=i-s.w/2,dy=j-s.h/2;
            a=(dx*cs+dy*sn+512)/1024+s.w/2;
            b=(dy*cs-dx*sn+512)/1024+s.h/2;
        }
        if(unsigned(a)>=unsigned(s.w) || unsigned(b)>=unsigned(s.h) ||
           unsigned(x+i)>=240 || unsigned(y+j)>=135)continue;
        int pos=b*s.w+a;
        u16 c=(s.at==ui::logo.at || s.at==ui::splash.at)?intensity(white,(data[pos]+4)/8):
              reinterpret_cast<const u16*>(data)[pos];
        if(c)screen[y+j][x+i]=flip(c);
    }
}
void choose(int id,int x,int y,bool on){
    int w=label(id)[0];
    if(on){
        if(world::currentBank==2)sprite(ui::pointer,x-w/2-13,y-1);
        else rect(x-w/2-6,y+2,2,5,selected);
        rect(x+w/2+4,y+2,2,5,selected);
    }
    word(id,x+1,y+1,0);word(id,x,y,on?selected:white);
}
void page(State s,int at=0){enter(s);focus=at;}
void frontUpdate(unsigned tap,float dt){
    bool ok=tap&(Start|Hand),back=tap&(Pause|PrevWeapon);
    int h=bool(tap&Right)-bool(tap&Left),v=bool(tap&Brake)-bool(tap&Gas);
    if(state==Intro){
        if(tap || age>=11.2f){page(Title);audioStart(40);}
        return;
    }
    if(rebinding)return;
    if(tap)audioStart(ok||back?38:37);
    if(state==Credits){
        age=max(0.f,age+float(h+v)*6);
        if(ok||back||age>=129.7f)page(Title,3);
        return;
    }
    if(state==Title){
        game.random(2);
        if(back){page(ExitGame,1);return;}
        if(tap&TimeKey){resumeState=Title;enter(Help);return;}
        if(tap&Action){cursor=0;enter(Records);return;}
    }else if(back){
        if(state==Video || state==Language || state==Controller){
            save();page(Settings,state==Video?0:state==Language?1:2);
        }else if(state==Bindings){save();page(Controller);}
        else page(Title,state==Settings?2:state==ExitGame?4:1);
        return;
    }
    if(state==Multiplayer){
        if(h)localPlayers=2+(localPlayers-2+h+3)%3;
        if(ok){modeIndex=Local;begin();}
        return;
    }
    if(state==ExitGame){
        if(h||v)focus^=1;
        if(ok){if(focus)page(Title,4);else{save();exitRequested=true;}}
        return;
    }
    if(state==Language){
        if(h)focus=(focus+9)%18;
        if(v)focus=9*(focus/9)+(focus%9+v+9)%9;
        if(ok){
            if(focus<ui::languages)prefs.lang=focus;
            save();page(Settings,1);
        }
        return;
    }
    int n=state==Title?5:state==Settings?4:state==Video?8:state==Controller?3:11;
    if(state!=Video)v+=h;
    focus=(focus+v+n)%n;
    if(!ok && !(state==Video && h))return;
    switch(state){
    case Title:
        if(!focus){audioStart(39);modeIndex=Classic;begin();}
        else if(focus==1)page(Multiplayer);
        else if(focus==2)page(Settings);
        else if(focus==3)page(Credits);
        else page(ExitGame,1);
        break;
    case Settings:
        if(!focus)page(Video);
        else if(focus==1)page(Language,prefs.lang);
        else if(focus==2)page(Controller);
        else page(Title,2);
        break;
    case Video:
        switch(focus){
        case 0:
            if(ok)muted=!muted;
            else {muted=false;prefs.volume=std::clamp(int(prefs.volume)+h,0,10);}
            break;
        case 1:music=!music;break;
        case 2:prefs.window^=1;break;
        case 3:highContrast=!highContrast;break;
        case 4:prefs.grey^=1;break;
        case 5:fast=!fast;break;
        case 6:prefs.hud^=1;break;
        case 7:if(ok){save();page(Settings);}break;
        }
        break;
    case Controller:
        if(!focus)page(Bindings);
        else if(focus==1){resumeState=Title;enter(Help);}
        else page(Settings,2);
        break;
    case Bindings:
        if(focus<9)rebinding=true;
        else if(focus==9)memcpy(prefs.keys,defaults,sizeof defaults);
        else {save();page(Controller);}
        break;
    default:break;
    }
}
void roll(){
    static FILE* file;
    if(!file)file=fopen(DATA_DIR "ROLL.BIN","rb");
    int first=int(age*(ui::rollHeight+135)/129.3f)-135;
    int top=max(0,first),end=min(ui::rollHeight,first+121);
    auto* bits=reinterpret_cast<u8*>(world::scratch);
    if(end>top){
        unsigned size=30*(end-top);
        if(!file || fseek(file,30*(prefs.lang*ui::rollHeight+top),SEEK_SET) || fread(bits,1,size,file)!=size){
            error="BAD ROLL.BIN";return;
        }
        for(int y=top;y<end;y++)for(int x=0;x<240;x++)
            if(bits[30*(y-top)+x/8]&(128>>(x&7)))screen[y-first][x]=flip(cream);
    }
    word(ui::RETURN,120,124,selected);
}
void frontDraw(){
    using namespace ui;
    if(state==Intro && age<6.5f){
        sprite(splash,0,0);
        fade(int(16*min(age,6.4f-age)));return;
    }
    if(state==Credits){roll();return;}
    if(state==Title || state==Settings || state==Intro){
        fade(17);sprite(logo,69,4);
        int n=state==Settings?4:5;
        for(int i=0;i<n;i++)choose((state==Settings?AUDIO_VIDEO:START)+i,120,(n==5?76:80)+i*11,i==focus);
        text(3,126,"2.2.0",0x94b2);
        text(212,126,"ADV",0x94b2);
        if(state==Intro)fade(int(32*(age-6.6f)/4.6f));
        return;
    }
    fade(7);
    if(state==Video){
        sprite(prefs.window?window:full,8,7);
        sprite(deck,71,6);
        sprite(vinyl,187,6,music?clockTime*(2*world::pi/motion::recordPeriod):0);
        int percent=muted?0:prefs.volume*10;
        float blink=clockTime/.8f;blink-=int(blink);
        u16 digits=intensity(0xc6ec,focus==0?22+int(20*fabsf(blink-.5f)):32);
        rect(101,28,30,10,0x0800);num(103,30,percent,digits);
        text(122,30,"/",digits);rect(121,30,2,2,digits);rect(126,35,2,2,digits);
        int x[]={119,209,30};
        for(int i=0;i<3;i++)if(i==focus){
            rect(x[i]-15,53,30,1,selected);sprite(pointer,x[i]-5,46);
        }
        if(focus==0)text(93,56,"- A   D +",white);
        if(focus==1)word(MUSIC,202,56,music?mint:selected);
        if(!music)rect(191,26,36,2,red);
        if(focus==2)text(8,56,prefs.window?"WINDOW":"FULL",selected);
        int options[]={COLORBLIND_MODE,MP_TOGGLE_BW,FAST_PLAY,HUD};
        bool values[]={highContrast,bool(prefs.grey),fast,bool(prefs.hud)};
        for(int i=0;i<4;i++){
            bool on=focus==i+3;
            int y=68+12*i;
            if(on)sprite(pointer,16,y);
            word(options[i],33,y,on?selected:white,true);
            word(values[i]?YES:NO,206,y,values[i]?mint:cream);
        }
        choose(RETURN,120,121,focus==7);
    }else if(state==Language){
        word(OPTIONS_LANGUAGE,120,4,selected);
        for(int i=0;i<18;i++){
            int x=i<9?60:180,y=19+i%9*13;
            if(i==focus)rect(x-58,y-2,116,12,0x89e2);
            word(i==17?RETURN:ENGLISH+i,x,y,i==prefs.lang?selected:white);
        }
    }else if(state==Controller){
        word(CONTROLLER,120,17,selected);
        center(35,"CARDPUTER ADV",cream);
        choose(REBINDING,120,58,focus==0);
        choose(HELP,120,76,focus==1);
        choose(RETURN,120,103,focus==2);
    }else if(state==Bindings){
        for(int i=0;i<9;i++){
            int y=4+11*i;
            if(i==focus)sprite(pointer,8,y);
            word(i<7?NAVIGATE_UP+i:i==7?ITEMS:HELP,23,y,i==focus?selected:white,true);
            char key[]={keymap[prefs.keys[i]],0};
            text(187,y,prefs.keys[i]==41?"ENTER":key,mint);
        }
        choose(RESET_KEYBINDS,120,106,focus==9);
        choose(RETURN,120,121,focus==10);
        if(rebinding){rect(0,54,240,26,0);word(PRESS_ANY_BUTTON_REMAP,120,63,selected);}
    }else if(state==Multiplayer){
        word(MP_UI_MULTIPLAYER,120,19,selected);word(PASS_AND_PLAY,120,39);
        word(PLAYERS,120,59,cream);text(94,76,"-       +");num(117,76,localPlayers,selected);
        choose(START,120,105,true);
    }else if(state==Continue){
        center(28,profile.signature,cream,2);
        word(ROUND,108,53);num(149,54,profile.checkpoint);
        choose(CONTINUE,120,78,!cursor);choose(NEW_GAME,120,99,cursor);
    }else{
        word(QUIT,120,44);
        choose(YES,76,81,!focus);choose(NO,164,81,focus);
    }
}
void skyLight(){
    if(state==Heaven || state==Flight){
        // Distance haze, taken from reciprocal depth, leaves the nearer gate dark.
        for(int y=0;y<135;y++)for(int x=0;x<240;x++){
            int z=world::depth[y][x];
            int k=z?std::clamp(34-z/21,2,32):32;
            if(state==Flight)k=min(32,k+max(0,int((age-11.8f)*5)));
            auto& px=screen[y][x];
            px=flip(intensity(flip(px),32-k)+intensity(0xe6b8,k));
        }
    }
}
void postProcess(){
    if(error)return;
    if(prefs.grey && (state==Lose || state==Heaven || state==Flight ||
            (state==Result && liveShot && !game.p[target].hp))){
        for(auto& row:screen)for(auto& pixel:row){
            u16 v=flip(pixel);int g=((v>>11)+(v>>5&63)+(v&31))/4;
            pixel=flip(g*0x0841+g*32);
        }
    }
    if(prefs.window && !front()){
        // Render into a centred 16:9 viewport using the now idle z-buffer.
        memcpy(world::depth,screen,sizeof screen);
        memset(screen,0,sizeof screen);
        for(int y=0;y<117;y++)for(int x=0;x<208;x++)
            screen[y+9][x+16]=world::depth[y*15/13][x*15/13];
    }
}
