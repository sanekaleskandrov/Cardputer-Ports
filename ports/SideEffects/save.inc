// Two preallocated FAT sectors, compatible with the board's tagged save writer.
struct Stats{
    u32 tag,version,wins,losses,best,doses,items,settings,check;
};
Stats stats;
bool saveError;
u32 sum(const Stats& s){
    return s.tag+s.version*19+s.wins*23+s.losses*29+s.best*31+s.doses*41+s.items*47+s.settings*53;
}
void restoreStats(const u8* raw){
    for(int i=0;i<1024;i+=512){
        Stats next;
        memcpy(&next,raw+i,sizeof next);
        if(next.tag==0x31584653&&next.check==sum(next)&&next.version>stats.version)stats=next;
    }
}
void restore(){
    auto file=fopen(BASE "state.sav","rb");
    u8 raw[1024];
    if(readAt(file,0,raw,1024))restoreStats(raw);
    if(file)fclose(file);
    russian=stats.version?bool(stats.settings&1):systemLocale()!=1;
    quiet=stats.settings&2;
    if(stats.settings&(1u<<22)){
        musicVolume=min(5,int((stats.settings>>16)&7));
        fxVolume=min(5,int((stats.settings>>19)&7));
    }
}
void persist(){
    stats.tag=0x31584653;stats.version++;
    stats.settings=(stats.settings&0xfffcu)|unsigned(russian)|unsigned(quiet)*2|
                   (1u<<22)|(musicVolume<<16)|(fxVolume<<19);stats.check=sum(stats);
#ifdef __XTENSA__
    u8 raw[496]={};memcpy(raw,&stats,sizeof stats);
    saveError=!storeSector(stats.version&1,raw);
#endif
}
