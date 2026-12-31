// Host-only integration test against the same FatFs source used on the board.
#include <cassert>
#include <cstdio>
#include <array>
#include <map>
#include "profile.h"
#include "diskio.h"
using Block=std::array<BYTE,512>;
static std::map<LBA_t,Block> disk;
static DWORD sectors;
static int writes;
extern "C" DSTATUS disk_initialize(BYTE){return 0;}
extern "C" DSTATUS disk_status(BYTE){return 0;}
extern "C" DRESULT disk_ioctl(BYTE,BYTE op,void* out){
    if(op==GET_SECTOR_COUNT)*static_cast<LBA_t*>(out)=sectors;
    else if(op==GET_BLOCK_SIZE)*static_cast<DWORD*>(out)=1;
    else if(op!=CTRL_SYNC)return RES_PARERR;
    return RES_OK;
}
extern "C" DRESULT disk_read(BYTE,BYTE* p,LBA_t a,UINT n){
    assert(a+n<=sectors);
    for(;n;n--,a++,p+=512)memcpy(p,disk[a].data(),512);
    return RES_OK;
}
extern "C" DRESULT disk_write(BYTE,const BYTE* p,LBA_t a,UINT n){
    assert(a+n<=sectors);
    for(;n;n--,a++,p+=512){memcpy(disk[a].data(),p,512);++writes;}
    return RES_OK;
}
static void create(const char* path,unsigned size){
    FIL f{};UINT n;
    assert(f_open(&f,path,FA_CREATE_NEW|FA_WRITE)==FR_OK);
    if(size>1024){
        assert(f_lseek(&f,size)==FR_OK&&f_size(&f)==size);
        assert(f_close(&f)==FR_OK);
        return;
    }
    Block block{};block.fill(0x71);
    while(size){
        unsigned part=size<512?size:512;
        assert(f_write(&f,block.data(),part,&n)==FR_OK&&n==part);
        size-=n;
    }
    assert(f_close(&f)==FR_OK);
}
static void check(const char* path,const char* reference,bool legacy){
    FIL f{};UINT n;
    auto blank=fopen(reference,"rb");assert(blank);
    assert(f_open(&f,path,FA_READ)==FR_OK&&f_size(&f)==1024);
    for(int j=0;j<2;++j){
        Block actual{},expected{};
        assert(fread(expected.data(),1,512,blank)==512);
        if(legacy)expected.fill(0x71);
        assert(f_read(&f,actual.data(),512,&n)==FR_OK&&n==512&&actual==expected);
    }
    fclose(blank);
    assert(f_close(&f)==FR_OK);
}
int main(int argc,char** argv){
    assert(argc==2);
    for(int spc:{1,8,64})for(int mode:{0,1,2}){
        bool legacy=mode==2;
        disk.clear();sectors=spc*110000+700000;
        FATFS fs{};BYTE work[4096];
        MKFS_PARM fmt{FM_FAT32|FM_SFD,2,1,0,UINT(spc*512)};
        assert(f_mkfs("",&fmt,work,sizeof work)==FR_OK);
        assert(f_mount(&fs,"",1)==FR_OK&&fs.fs_type==FS_FAT32&&fs.csize==spc);
        assert(f_mkdir("/GAMES")==FR_OK&&f_mkdir("/GAMES/PUKEY")==FR_OK);
        create("/GAMES/PUKEY/ART.BIN",3673288);
        create("/GAMES/PUKEY/WORDS.BIN",1188864);
        create("/GAMES/PUKEY/ROOMS.BIN",92342);
        create("/GAMES/PUKEY/SURFACE.BIN",64800);
        create("/GAMES/PUKEY/EVENTS.BIN",45776);
        for(int j=0;j<38;++j){
            char path[40];
            snprintf(path,sizeof path,"/GAMES/PUKEY/%c%02d.BIN",j<32?'G':'M',j%32);
            create(path,j==31?5784320:8388608);
        }
        writes=0;assert(!ensureProfile()&&writes==0);
        create("/GAMES/PUKEY/M06.BIN",4195038);
        if(mode){
            assert(f_mkdir("/GAMES/PGS")==FR_OK);
            create("/GAMES/PGS/STATE.NEW",512);
        }
        const char* path="/GAMES/PGS/STATE.SAV";
        if(legacy)create(path,1024);
        writes=0;assert(ensureProfile()&&(!legacy||writes==0));
        assert(f_mount(nullptr,"",0)==FR_OK&&f_mount(&fs,"",1)==FR_OK);
        writes=0;assert(ensureProfile()&&writes==0);
        check(path,argv[1],legacy);
        FILINFO info{};
        if(mode)assert(f_stat("/GAMES/PGS/STATE.NEW",&info)==FR_OK&&info.fsize==512);
        assert(f_rename(path,"/GAMES/PGS/STATE.OLD")==FR_OK);
        create(path,512);writes=0;assert(!ensureProfile()&&writes==0);
        assert(f_mount(nullptr,"",0)==FR_OK);
        printf("PASS FAT32: cluster %d, mode %d, relaunch, damaged save\n",spc*512,mode);
    }
}
