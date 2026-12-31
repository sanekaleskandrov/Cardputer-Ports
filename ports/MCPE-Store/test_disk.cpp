// Host-only integration test against the same FatFs source used on the board.
#include <cassert>
#include <cstdio>
#include <array>
#include <map>
#include "world_files.h"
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
    Block block{};block.fill(0x71);
    while(size){
        unsigned part=size<512?size:512;
        assert(f_write(&f,block.data(),part,&n)==FR_OK&&n==part);
        size-=n;
    }
    assert(f_close(&f)==FR_OK);
}
static void check(const char* path,int slot){
    FIL f{};UINT n;
    assert(f_open(&f,path,FA_READ)==FR_OK&&f_size(&f)==66*512);
    for(int j=0;j<66;++j){
        Block actual{},expected{};
        if(slot<0)expected.fill(0x71);
        else if(j%33==0){memcpy(expected.data(),"MCPE030!",8);expected[8]=slot;expected[9]=j/33;}
        assert(f_read(&f,actual.data(),512,&n)==FR_OK&&n==512&&actual==expected);
    }
    assert(f_close(&f)==FR_OK);
}
int main(){
    for(int spc:{1,8,64})for(bool legacy:{false,true}){
        disk.clear();sectors=spc*110000;
        FATFS fs{};BYTE work[4096];
        MKFS_PARM fmt{FM_FAT32|FM_SFD,2,1,0,UINT(spc*512)};
        assert(f_mkfs("",&fmt,work,sizeof work)==FR_OK);
        assert(f_mount(&fs,"",1)==FR_OK&&fs.fs_type==FS_FAT32&&fs.csize==spc);
        assert(f_mkdir("/GAMES")==FR_OK&&f_mkdir("/GAMES/MCPE")==FR_OK);
        create("/GAMES/MCPE/ART.BIN",69882);
        assert(!ensureWorlds());
        create("/GAMES/MCPE/SOUND.DAT",656896);
        if(legacy){
            assert(f_mkdir("/GAMES/MC")==FR_OK);
            create("/GAMES/MC/WORLD2.SAV",66*512);
            create("/GAMES/MC/WORLD1.NEW",512);
        }
        assert(ensureWorlds());
        assert(f_mount(nullptr,"",0)==FR_OK&&f_mount(&fs,"",1)==FR_OK);
        writes=0;assert(ensureWorlds()&&writes==0);
        check("/GAMES/MC/WORLD1.SAV",0);
        check("/GAMES/MC/WORLD2.SAV",legacy?-1:1);
        check("/GAMES/MC/WORLD3.SAV",2);
        if(legacy){
            FILINFO info{};
            assert(f_stat("/GAMES/MC/WORLD1.NEW",&info)==FR_OK&&info.fsize==512);
        }
        assert(f_mount(nullptr,"",0)==FR_OK);
        printf("PASS FAT32: cluster %d, legacy %d, 3 slots, no write on relaunch\n",spc*512,legacy);
    }
}
