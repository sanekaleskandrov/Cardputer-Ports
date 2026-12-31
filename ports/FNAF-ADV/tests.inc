// Host validation and video capture use the production render and simulation.
static const char* dir;
static FILE* video;
static FILE* openOut(const char* name,const char* ext){
    char path[1024];snprintf(path,sizeof path,"%s/%s.%s",dir,name,ext);
    auto f=fopen(path,"wb");assert(f);return f;
}
void shot(const char* name){
    draw();assert(!error);
    auto f=openOut(name,"rgb");assert(fwrite(screen,1,sizeof screen,f)==sizeof screen);fclose(f);
}
void run(int frames,unsigned key=0){
    for(int i=0;i<frames;i++){
        tick(i?0:key,.04f);assert(!error);
        if(video)assert(fwrite(screen,sizeof screen,1,video)==1);
    }
}
void validate(){
    tick(0,0);assert(!error);
    int pictures=0,clipsRead=0,lines=0;
    for(int i=0;i<int(size(art));i++)if(art[i].w){
        assert(art[i].w*art[i].h<=40500);assert(readImage(i,panorama));pictures++;
    }
    for(auto c:clips)if(c.length){
        assert(!fseek(audio,c.offset+c.length-1,SEEK_SET)&&fgetc(audio)!=EOF);clipsRead++;
    }
    for(int lang=0;lang<11;lang++)for(int k=0;k<16;k++){
        user.language=lang;
        u16 data[256];assert(!fseek(subtitles,tracks[lang][k]*512,SEEK_SET));
        assert(fread(data,1,512,subtitles)==512);
        for(int i=0;i<252&&data[i+2];i+=3){
            caption(k,10*data[i],88);assert(!error);lines++;
        }
    }
    printf("Assets: %d images, %d sounds, %d cues across 11 languages\n",pictures,clipsRead,lines);
    assert(pictures==529&&clipsRead==53&&lines==2117);
    user=Profile{};user.night=3;save();user.night=5;save();
    saves[bank][600]^=1;restore();assert(user.night==3);
    memset(saves,0,sizeof saves);restore();assert(user.night==1);
    controls(Go);assert(page==Title);
    controls(Right);controls(Go);assert(page==Options);
    controls(Down);controls(Go);controls(Pause);restore();assert(!user.perspective);
    controls(Down);controls(Go);assert(page==Unlocks);
    controls(Go);controls(Pause);restore();assert(user.fast&&user.unlimited&&user.radar);
    user=Profile{};
    beginShift(1);run(20,LD);assert(b.gate[0]==15&&usage()==2);
    run(20,LD);assert(b.gate[0]==0);
    run(2,LL);assert(b.light==1);run(14,Flip);assert(b.flip==11&&!b.light);
    for(int i=0;i<11;i++){run(6,Num<<i);assert(b.camera==i);}
    run(15,Flip);assert(!b.flip);
    run(1,Pause);int elapsed=b.elapsed;run(15);assert(page==Paused&&b.elapsed==elapsed);
    run(2,Pause);assert(page==Office);
    for(int i=1;i<=2;i++){
        beginShift(3);moveTo(i,LeftDoor+i-1);door(i-1);wander(i);assert(b.room[i]<11);
        moveTo(i,LeftDoor+i-1);door(i-1);wander(i);assert(b.room[i]==LeftIn+i-1);
        run(15,Flip);run(15,Flip);assert(page==Scare&&attacker==i);
    }
    beginShift(4);b.fox=3;b.foxDelay=12000;door(0);flip();camera(West);
    run(47);assert(page==Office&&b.fox<=1&&b.power<990);
    beginShift(6);b.power=1;run(27);assert(b.black==1);
    for(int i=0;i<6100&&page==Office;i++)step();
    assert(page==Scare&&attacker==4);
    for(int i=0;i<6;i++){attack(i);for(age=0;age<1750;age+=40)draw();assert(!error);}
    printf("Save fallback, menus, pause, gates, cameras, incursions, six scares and blackout passed\n");
    // Deterministic full nights with a state-aware guard, normal power and time.
    for(int n=1;n<=7;n++){
        if(n==7)fill(user.ai,user.ai+4,20);
        beginShift(n);
        for(int t=0;t<54000&&page==Office;t++){
            if(!(t%20)&&!b.black){
                for(int s=0;s<2;s++){
                    bool shut=b.room[s+1]==LeftDoor+s||(!s&&b.fox>=3);
                    if(shut!=b.closed[s]&&!b.raised)door(s);
                }
                if(b.elapsed%5000==0&&!b.raised){b.camera=EastCorner;flip();}
                else if(b.flip==11)flip();
            }
            age+=10;step();
        }
        printf("Night %d: page %d, time %d, power %d\n",n,page,b.elapsed,b.power);
        assert(page==Dawn);
        restore();assert(user.night==min(n+1,5));
        age=6700;step();assert(page==(n>=5?End:Intro));
    }
    assert(user.stars==3);
    enter(Custom);user.ai[0]=1;user.ai[1]=9;user.ai[2]=8;user.ai[3]=7;
    controls(Go);controls(Go);assert(page==Scare&&attacker==5);
    memset(saves,0,sizeof saves);restore();stop();lastKeys=0;enter(Warning);
}
void demo(){
    video=openOut("preview","raw");recording=openOut("preview","pcm");
    seed=70;run(42);shot("warning");run(60,Go);shot("title");
    run(6,Right);run(34,Go);shot("options");run(25,Right);run(5,Pause);run(4,Down);
    run(26,Go);run(25,Right);shot("unlocks");run(4,Pause);run(4,Left);run(6,Up);
    assert(menu==0);run(90,Go);shot("newspaper");run(46,Go);shot("intro");run(65,Go);shot("office");
    run(40,LL);shot("left");run(22,LD);shot("door");run(16,LD);run(45,RL);shot("right");run(30,RL);
    run(21,Up);run(52,Flip);shot("stage");
    for(int i=1;i<11;i++){
        run(27,Num<<i);
        char name[16];snprintf(name,sizeof name,"cam%d",i);shot(name);
    }
    run(38,Flip);run(65);shot("call");run(14,Mute);
    moveTo(1,LeftDoor);run(44,LL);shot("bonnie");run(35,LD);run(20,LL);
    moveTo(2,RightDoor);run(44,RL);shot("chica");run(25,RD);run(18,RL);
    run(48,Flip);run(29,Num<<2);b.fox=2;run(32);shot("cove");
    b.fox=3;b.foxDelay=10000;run(29,Num<<3);shot("hall");run(39);
    run(43,Pause);shot("pause");run(37,Help);shot("help");run(4,Pause);
    beginShift(5);b.power=1;run(60);shot("blackout");b.blackTime=19990;run(45);shot("outage");
    b.blackTime=19990;run(32);b.blackTime=19990;run(35);shot("freddy");run(41);run(40,Go);shot("gameover");
    user.stars=3;user.night=5;home();run(54);shot("complete");run(6,Down);run(6,Down);run(40,Go);shot("custom");
    run(8,Up);run(6,Right);run(10,Up);run(8,Go);run(35,Go);run(20,Go);
    b.elapsed=539000;run(115);shot("six");run(98);shot("ending");run(52);
    for(int i:{1,2,3,5}){attack(i);run(17);char name[16];snprintf(name,sizeof name,"scare%d",i);shot(name);run(23);}
    home();run(46);fclose(video);fclose(recording);
}
int main(int argc,char** argv){
    setbuf(stdout,nullptr);dir=argv[1];validate();if(argc==2)demo();return 0;
}
