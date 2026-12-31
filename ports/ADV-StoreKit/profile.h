#pragma once
#include "ff.h"
#include <string.h>

// Only create a missing profile after validating the installed data set.
// The original games own all subsequent reads and alternating-sector writes.
#ifdef GRANNY_STORE
constexpr unsigned profileBytes=1024;
#define PROFILE_DIR "/GAMES/GRN"
static const char profilePath[]="/GAMES/GRN/STATE.SAV";
#elif defined(FNAF3_STORE)
constexpr unsigned profileBytes=1024;
#define PROFILE_DIR "/GAMES/FN3"
static const char profilePath[]=PROFILE_DIR "/STATE.SAV";
#elif defined(UCN_STORE)
constexpr unsigned profileBytes=1024;
static const char profilePath[]="/GAMES/UCN/STATE.SAV";
#elif defined(FNAF_STORE)
constexpr unsigned profileBytes=2048;
static const char profilePath[]="/GAMES/FNAF/NIGHT.SAV";
#else
constexpr unsigned profileBytes=66560;
static const char profilePath[]="/GAMES/PVZ/LAWN.SAV";
#endif
static bool ensureProfile(){
    FILINFO info{};
    for(auto& asset:requiredFiles)
        if(f_stat(asset.path,&info)!=FR_OK||(info.fattrib&AM_DIR)||info.fsize!=asset.bytes)return false;
#ifdef PROFILE_DIR
    auto dir=f_stat(PROFILE_DIR,&info);
    if(dir==FR_NO_FILE){
        if(f_mkdir(PROFILE_DIR)!=FR_OK)return false;
    }else if(dir!=FR_OK||!(info.fattrib&AM_DIR))return false;
#endif
    auto r=f_stat(profilePath,&info);
    if(r==FR_OK)return !(info.fattrib&(AM_DIR|AM_RDO))&&info.fsize==profileBytes;
    if(r!=FR_NO_FILE)return false;
    FIL file{};
    char tmp[sizeof profilePath];
    memcpy(tmp,profilePath,sizeof tmp);
    strcpy(tmp+sizeof(tmp)-4,"NEW");
    for(unsigned attempt=0;;attempt++){
        r=f_open(&file,tmp,FA_CREATE_NEW|FA_WRITE);
        if(r==FR_OK)break;
        if(r!=FR_EXIST||attempt==10)return false;
        tmp[sizeof(tmp)-2]='0'+attempt;
    }
    BYTE block[512];
    bool ok=true;
    for(unsigned i=0;i<profileBytes/512&&ok;++i){
        memset(block,0,sizeof block);
#ifdef GRANNY_STORE
        memcpy(block+496,"GOLD-GRN-SAVE01",15);block[511]=i;
#elif defined(FNAF3_STORE)
        memcpy(block+496,"GOLD-FN3-SAVE01",15);block[511]=i;
#elif defined(UCN_STORE)
        memcpy(block+496,"GOLD-UCN-SAVE01",15);block[511]=i;
#elif defined(FNAF_STORE)
        if(i==0||i==2){memcpy(block,"FNAFADV1",8);block[8]=i/2;}
#else
        if(i==0||i==65){memcpy(block,"PVZADV01",8);block[8]=i/65;}
#endif
        UINT n=0;
        ok=f_write(&file,block,sizeof block,&n)==FR_OK&&n==sizeof block;
    }
    return f_close(&file)==FR_OK&&ok&&f_rename(tmp,profilePath)==FR_OK;
}
