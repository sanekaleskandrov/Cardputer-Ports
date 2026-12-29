namespace {
using namespace wc;
struct Audio {
    uint8_t song,volume,motor,gain;
    uint16_t speed;
    int8_t fx;
};
#ifdef WC_TEST
static unsigned audioBlocks,audioFaults,audioStack;
static void audioFailure(){__atomic_fetch_add(&audioFaults,1,__ATOMIC_RELAXED);}
#else
static void audioFailure(){}
#endif
static Audio audioState(){
    bool active=profile.sfx&&((page==Run&&run.ignition)||page==Sound);
    int fx=-1;
    if(profile.sfx){
        if(page==Run&&run.skid)fx=0;
        if(page==Failed&&run.fell&&elapsed<.27f)fx=1+profile.people[0].sex;
        if(page==Run&&rig.pedals&&!(held&Up)&&run.v>1)fx=3;
    }
    return {profile.song,profile.volume,uint8_t(engineIndex()),uint8_t(active?((held&(Up|Space|Cut))?11:6):0),
            uint16_t(125+rpm()*274),int8_t(fx)};
}
static void stream(void*){
    // Audio owns its file cursor. Changing GPIO input never waits for a song boundary.
    static int8_t loop[3072],effect[3072];
    static int16_t block[512];
    static int8_t music[256];
    int fd=open(fileName,O_RDONLY);
    int song=-1,motor=-1,fx=-1,index=0,e=0;
    unsigned position=0;
    Audio a{};
    for(;;){
        xQueueReceive(audioQueue,&a,0);
        if(song!=a.song){song=a.song;position=0;}
        if(a.gain&&motor!=a.motor){
            motor=a.motor;
            auto asset=motors[motor];
            if(!readAt(fd,asset.pos,loop,sizeof loop)||crc(loop,sizeof loop)!=asset.crc){memset(loop,0,sizeof loop);audioFailure();}
        }
        if(a.fx!=fx){
            fx=a.fx;e=0;
            if(fx>=0){
                auto asset=sounds[fx];
                if(!readAt(fd,asset.pos,effect,sizeof effect)||crc(effect,sizeof effect)!=asset.crc){memset(effect,0,sizeof effect);audioFailure();}
            }
        }
        if(song&&a.volume){
            auto track=songs[song-1];
            if(position+sizeof music>track.len)position=0;
            if(!readAt(fd,track.pos+position,music,sizeof music)){memset(music,0,sizeof music);audioFailure();}
            position+=sizeof music;
        }
        for(int i=0;i<256;i++){
            int sample=(song?music[i]*8:0)+loop[index>>8]*a.gain;
            index+=a.speed;
            if(index>=3072*256)index-=3072*256;
            if(fx>=0)sample+=effect[e]*9;
            if(++e>=3072)e=0;
            block[i*2]=block[i*2+1]=int16_t(limit(sample*a.volume,-28500,28500));
        }
        size_t written=0;
        if(i2s_channel_write(audioOut,block,sizeof block,&written,100)!=ESP_OK||written!=sizeof block){
            audioFailure();wait(2);
        }
#ifdef WC_TEST
        else{
            __atomic_fetch_add(&audioBlocks,1,__ATOMIC_RELAXED);
            __atomic_store_n(&audioStack,uxTaskGetStackHighWaterMark(nullptr),__ATOMIC_RELAXED);
        }
#endif
    }
}
#ifdef WC_TEST
static bool testSave(){
    // Test the production file size and FAT sync on a new temporary file only.
    // Never open the player's save slots for writing from the diagnostic build.
    constexpr char path[]=SD "WHEELIE/TEST169.TMP";
    int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
    if(fd<0)return false;
    auto tmp=reinterpret_cast<Profile*>(malloc(sizeof(Profile)));
    bool ok=false;
    if(tmp){
        *tmp=profile;
        tmp->sum=crc(tmp,offsetof(Profile,sum));
        ok=write(fd,tmp,sizeof *tmp)==ssize_t(sizeof *tmp)&&fsync(fd)==0;
    }
    if(close(fd))ok=false;
    if(ok){
        fd=open(path,O_RDONLY);
        memset(tmp,0,sizeof *tmp);
        ok=fd>=0&&read(fd,tmp,sizeof *tmp)==ssize_t(sizeof *tmp)&&valid(*tmp)&&
           !memcmp(tmp,&profile,offsetof(Profile,sum));
        if(fd>=0)close(fd);
    }
    free(tmp);
    return unlink(path)==0&&ok;
}
static unsigned testKeys(int c){
    static unsigned test=0;
    switch(c){
        case 'w':test=Up;break;
        case 'g':test=Up|Space;break;
        case 'x':test=0;break;
        case 'E':return OK|test;
        case 'B':return Back|test;
        case 'P':return Pause|test;
        case 'R':return Retry|test;
        case 'T':return Tab|test;
        case 'W':return Up|test;
        case 'S':return Down|test;
        case 'A':return Left|test;
        case 'D':return Right|test;
        case 'F':return Mode|test;
        case '2':return Two|test;
        case '1':return One|test;
        case '3':return Three|test;
        case 'J':return Jump|test;
        case 'H':return Help|test;
        case 'C':return Paint|test;
        case 'Y':return Riders|test;
        case 'M':return Music|test;
        case 'O':return Options|test;
        case 'L':return Light|test;
        case 'I':return Engine|test;
        case 'N':return Next|test;
        case '+':return Plus10|test;
        case '-':return Minus10|test;
        case 'u':test=Up|Space|Left;break;
        case 'a':test=Up|Left;break;
        case 'd':test=Up|Right;break;
        case 's':test=Down;break;
    }
    return test;
}
#endif
}
extern "C" void app_main(){
    using namespace wc;
    report("BOOT",0,0,0);
    displayInit();gpio_set_direction(GPIO_NUM_0,GPIO_MODE_INPUT);
    gpio_set_pull_mode(GPIO_NUM_0,GPIO_PULLUP_ONLY);
    bool busOK=i2cInit(),keysOK=busOK&&keysInit();
    text(120,51,"Wheelie Challenge",gold);text(120,68,"Loading from microSD...");
    present(frame[0]);flush();
    bool sd=sdInit();
    if(sd){
        file=open(fileName,O_RDONLY);
        get(splash[0],cache.menu);
        if(!bad){
            rect(0,0,W,H,0x1062);
            image(cache.menu,{0,60,60},120,47);
            text(120,84,"Wheelie Challenge",gold);tiny(120,100,"Tomico  /  1.69");
            present(frame[0]);flush();
        }
    }
    if(sd)init();else bad=true;
    report("DATA",!bad,keysOK,sizeof cache);
    if(!bad&&busOK&&audioInit()){
        audioQueue=xQueueCreate(1,sizeof(Audio));
        if(audioQueue&&xTaskCreatePinnedToCore(stream,"wheelie-fx",4096,nullptr,4,nullptr,1)!=pdPASS){
            vQueueDelete(audioQueue);audioQueue=nullptr;
        }
    }
    report("READY",!bad,audioQueue!=nullptr,sizeof(Rig));
    int64_t last=esp_timer_get_time();
    unsigned frameCount=0;
    for(;;){
        int64_t now=esp_timer_get_time();
        unsigned keys=input(keysOK);
        int cmd=readCommand();
        if(cmd=='?')report("VIEW",bad?-1:int(page),int(run.x),frameCount);
#ifdef WC_TEST
        if(cmd=='Z')report("AUDIO",__atomic_load_n(&audioBlocks,__ATOMIC_RELAXED),
            __atomic_load_n(&audioFaults,__ATOMIC_RELAXED),__atomic_load_n(&audioStack,__ATOMIC_RELAXED));
        if(cmd=='K')report("SPRING",rnd(run.shock[0].travel*1000),rnd(run.shock[1].travel*1000),
            rnd(run.clock*100));
        if(cmd=='H'&&page>=Run)report("ARM",rnd(armAngle(run.shock[0].hub)*1800/pi),
            rnd(rearU()*1000),rnd(frameLift()*1000));
        if(cmd=='V')report("TUNE",rnd(springHz(0)*10),rnd(springHz(1)*10),
            1000*(500+rnd(springLift(0)*1000))+500+rnd(springLift(1)*1000));
        if(cmd=='Q')report("SAVE",!bad&&testSave(),0,sizeof(Profile));
        if(cmd=='X')report("CONTACT",run.fell?-1:run.contact,rnd(run.backGap*1000),run.nextSpark);
        if(cmd=='U')report("BIKE",rnd(chassisAngle()*180/pi),rnd(run.v*360),profile.model+1);
        keys|=testKeys(cmd);
#endif
        update(keys,limit(float(now-last)*1.e-6f,0.f,.083f));
        last=now;
        if(audioQueue&&!bad){
            auto a=audioState();
            xQueueOverwrite(audioQueue,&a);
        }
        flush();
        if(exiting)esp_restart();
        render();
#ifdef WC_TEST
        if(cmd=='!'){screenshot(frame[0],sizeof frame);last=esp_timer_get_time();}
#endif
        present(frame[0]);++frameCount;
        int remaining=25000-int(esp_timer_get_time()-now);
        wait(remaining>=1000?remaining/1000:1);
    }
}
