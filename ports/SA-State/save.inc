// Alternate copies so interruption during a write leaves the previous slot valid.
struct Save {
    u32 version,seq,check;
    float x,y,z,angle,cx,cy,cz,dir,clock,gx,gy;
    int model,ride,mission,hp,cash,rounds,vest,respect,count;
    u8 inventory[256];
    u16 stock[28],selected,condition;
    int flags,rail,tow,remaining,victim,departed;
    float along,carriage,chasePos;
    u32 panels;
};
static_assert(sizeof(Save)<=488);
u32 sequence;
u32 checkData(Save s){
    s.check=0;u32 h=2166136261u;
    auto b=reinterpret_cast<u8*>(&s);
    unsigned size=s.version==2?348:s.version<5?408:s.version==5?sizeof s-4:sizeof s;
    for(unsigned i=0;i<size;i++)h=(h^b[i])*16777619u;
    return h;
}
#ifndef __XTENSA__
u8 testSave[2][496];
bool storeSector(unsigned i,const void* p){memcpy(testSave[i],p,496);return true;}
#endif
// Last eight unused bytes before the sector tag. They are outside the
// progress checksum and survive both a new game and an older save import.
struct LanguageRecord {u32 seq;u16 magic;u8 mode,inverse;};
void stampLanguage(u8* block,u32 seq){
    LanguageRecord record={seq,0x4c47,u8(languageMode),u8(~languageMode)};
    memcpy(block+488,&record,sizeof record);
}
bool readSlot(int slot,u8* block){
#ifdef __XTENSA__
    FILE* fp=openFile("state.sav");
    if(!fp)return false;
    bool ok=readAt(fp,512*slot,block,496);
    fclose(fp);return ok;
#else
    memcpy(block,testSave[slot],496);return true;
#endif
}
void applyLanguage(){
    int lang=languageMode?languageMode:systemLocale();
    options[3]=lang?lang==English:savedEnglish;
}
void loadLanguage(){
    languageMode=Automatic;
    // A settings-only write is always to the next (inactive) slot.
    for(int slot:{int((sequence+1)&1),int(sequence&1)}){
        u8 block[496];LanguageRecord r;
        if(!readSlot(slot,block))continue;
        memcpy(&r,block+488,sizeof r);
        if(r.seq==sequence&&r.magic==0x4c47&&r.mode<=Russian&&r.inverse==u8(~r.mode)){
            languageMode=r.mode;break;
        }
    }
    applyLanguage();
}
bool saveLanguage(){
    u8 block[496];int slot=(sequence+1)&1;
    if(!readSlot(slot,block))return false;
    stampLanguage(block,sequence);
    return storeSector(slot,block);
}
void saveGame(){
    if(room>=0||stage==INTRO){notice("SAVE OUTSIDE AFTER INTRO");return;}
    Save s={6,sequence+1,0,px,py,pz,yaw,carX,carY,carZ,heading,minutes,goal.x,goal.y,
        active.id,driving,stage,health,money,ammo,armor,respect,collected,{}};
    for(int i=0;i<28;i++)s.stock[i]=rounds[i];
    s.selected=weapon;s.condition=vehicleHP|(paintJob<<14);s.panels=damageMask;
    s.flags=greenShirt<<4|armed<<5;
    for(int i=0;i<4;i++)s.flags|=options[i]<<i;
    s.rail=railIndex;s.along=railDistance;s.tow=towModel;s.carriage=towAngle;
    s.remaining=targets;s.chasePos=pursuit;s.victim=enemyHP;s.departed=exchange;
    memcpy(s.inventory,taken,sizeof taken);s.check=checkData(s);
    u8 block[496]={};memcpy(block,&s,sizeof s);
    stampLanguage(block,s.seq);
    if(storeSector(s.seq&1,block)){sequence=s.seq;savedEnglish=options[3];notice("GAME SAVED");}
    else notice("SAVE FAILED");
}
void restoreGame(){
    Save s{};
#ifdef __XTENSA__
    FILE* fp=openFile("state.sav");
    if(!fp){notice("NO STATE.SAV");return;}
#endif
    for(unsigned i=0;i<2;i++){
        Save a{};
#ifdef __XTENSA__
        if(!readAt(fp,512*i,&a,sizeof a))continue;
#else
        memcpy(&a,testSave[i],sizeof a);
#endif
        if(a.version>=2&&a.version<=6&&a.seq>s.seq&&a.check==checkData(a)&&a.mission>INTRO&&a.mission<=RUNNER&&
           a.model>=400&&a.model<=611&&fabsf(a.x)<3024&&fabsf(a.y)<3024)s=a;
    }
#ifdef __XTENSA__
    fclose(fp);
#endif
    if(!s.seq){notice("NO SAVE");return;}
    bool boot=!sequence;
    sequence=s.seq;warp(s.x,s.y,s.z);yaw=s.angle;
    park(s.model,s.cx,s.cy,s.cz,s.dir);driving=s.ride;minutes=s.clock;
    setContact(s.mission>=SWEETS_GIRL?7:s.mission>=DRIVE_BY?6:s.mission>=NINES?5:s.mission>=DRIVE_THRU?4:s.mission>=HOOD?3:s.mission>=SWEET?2:s.mission>=RYDER);
    stage=Stage(s.mission);goal={s.gx,s.gy};
    // Older builds ended the campaign at six respect points in free roam.
    if(s.version<4&&stage==FREE&&s.respect==6)setContact(3);
    if(s.version<5&&stage==FREE&&s.respect==9)setContact(4);
    if(stage==FREE&&s.respect==24)setContact(7);
    if(stage==FREE&&s.respect==31)setContact(8);
    if(stage==CESAR||stage==OG_LOC||stage==RUNNING)setContact(lsProgress());
    if(stage>=BDUP&&stage<=HOMEWARD)resetCrew();
    health=s.hp;money=s.cash;ammo=s.rounds;armor=s.vest;respect=s.respect;collected=s.count;
    stars=0;armed=false;attack=hurt=0;
    talking=-1;resetCheats();weapon=gunType(s.selected)?s.selected:346;
    greenShirt=false;blast=0;
    if(s.version>=5){
        if(boot){
            for(int i=0;i<3;i++)options[i]=s.flags&(1<<i);
            savedEnglish=s.flags&8;
        }
        greenShirt=s.flags&16;armed=s.flags&32;
        railIndex=s.rail;railDistance=s.along;towModel=s.tow;towAngle=s.carriage;
        targets=s.remaining;pursuit=s.chasePos;enemyHP=s.victim;fireTime=0;
        if(stage>=ORDER){
            exchange=s.departed;
            if(stage>=CESAR)lsCast();
            else if(stage>=SEVILLE)sevilleCast();
            else if(stage>=ROLLIN)byCast();
            else sweetCast();
        }
        if(stage==RESPRAY){stars=2;wantedTime=9999;}
    }
    for(int i=0;i<28;i++)rounds[i]=s.version>=3&&gunType(i+345)?s.stock[i]:0;
    if(s.version==2)rounds[1]=ammo;
    else {
        vehicleHP=min(maxVehicleHP,s.version>=6?s.condition&2047:(s.condition&1023)*2);
        panelDamage(s.version>=6?s.panels:(s.condition>>10)&15);
        paintJob=s.condition>>14;if(paintJob)repaint();
    }
    memcpy(taken,s.inventory,sizeof taken);tagCount=0;spray=0;
    for(int k=0;k<100;k++)tagCount+=got(1800+k);
    notice("GAME LOADED");
}
