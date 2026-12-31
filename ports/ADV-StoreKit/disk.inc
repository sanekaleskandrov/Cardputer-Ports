#include "required.h"
#include "profile.h"
#include "diskio.h"
static LBA_t fsInfo;
extern "C" DSTATUS disk_initialize(BYTE drive){return drive?STA_NOINIT:0;}
extern "C" DSTATUS disk_status(BYTE drive){return disk_initialize(drive);}
extern "C" DRESULT disk_ioctl(BYTE drive,BYTE op,void*){return !drive&&op==CTRL_SYNC?RES_OK:RES_PARERR;}
extern "C" DRESULT disk_read(BYTE drive,BYTE* p,LBA_t addr,UINT n){
    if(drive||!n)return RES_PARERR;
    for(;n;n--,p+=512,addr++)if(!sector(addr,p))return RES_ERROR;
    return RES_OK;
}
extern "C" DRESULT disk_write(BYTE drive,const BYTE* p,LBA_t addr,UINT n){
    if(drive||!n||!addr||(addr<fat0&&(addr!=fsInfo||n!=1))||
       addr>=base+clusters*spc||n>base+clusters*spc-addr)return RES_PARERR;
    for(;n;n--,p+=512,addr++){
        feed();
        if(cmd(24,addr)){deselect();return RES_ERROR;}
        xfer(255);xfer(254);
        for(int j=0;j<512;j++)xfer(p[j]);
        xfer(255);xfer(255);
        bool ok=(xfer(255)&31)==5;
        unsigned start=cycles();
        while(!xfer(255))if(cycles()-start>mhz*500000){ok=false;break;}
        deselect();
        if(!ok||!sector(addr,chunk)||memcmp(chunk,p,512))return RES_ERROR;
    }
    return RES_OK;
}
static bool prepareProfile(){
    FATFS fs{};
    bool ok=f_mount(&fs,"",1)==FR_OK&&fs.fs_type==FS_FAT32&&fs.database==base&&
            fs.fatbase==fat0&&fs.csize==spc&&fs.n_fatent==clusters+2;
    if(ok){
        fsInfo=fs.volbase+1;
        ok=ensureProfile();
    }
    f_mount(nullptr,"",0);
    cacheSector=cached=0;
    return ok;
}
