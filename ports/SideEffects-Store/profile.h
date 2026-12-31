#pragma once
#include "ff.h"
#include <string.h>

// Keep the original tagged two-sector profile and any optional local audio
// outside the directory owned by the updater.
static bool ensureProfile(){
    FILINFO info{};
    auto present=[&](const char* path,unsigned size){
        return f_stat(path,&info)==FR_OK&&!(info.fattrib&AM_DIR)&&info.fsize==size;
    };
    if(!present("/GAMES/SIDEFX/CLINIC.BIN",124490)||!present("/GAMES/SIDEFX/MODELS.BIN",4402892)||
       !present("/GAMES/SIDEFX/ROOMS.BIN",531318)||!present("/GAMES/SIDEFX/MORPH.BIN",215780)||
       !present("/GAMES/SIDEFX/SKIN.BIN",27356)||!present("/GAMES/SIDEFX/TRIAL.BIN",78)||
       !present("/GAMES/SIDEFX/EFFECTS.DAT",637519))return false;
    auto res=f_stat("/GAMES/SFX",&info);
    if(res==FR_NO_FILE){
        if(f_mkdir("/GAMES/SFX")!=FR_OK)return false;
    }else if(res!=FR_OK||!(info.fattrib&AM_DIR))return false;
    const char* path="/GAMES/SFX/STATE.SAV";
    res=f_stat(path,&info);
    if(res==FR_OK)return !(info.fattrib&(AM_DIR|AM_RDO))&&info.fsize==1024;
    if(res!=FR_NO_FILE)return false;
    FIL f{};
    char tmp[]="/GAMES/SFX/STATE.NEW";
    for(int attempt=0;;attempt++){
        res=f_open(&f,tmp,FA_CREATE_NEW|FA_WRITE);
        if(res==FR_OK)break;
        if(res!=FR_EXIST||attempt==10)return false;
        tmp[sizeof(tmp)-2]='0'+attempt;
    }
    BYTE block[512]{};
    memcpy(block+496,"GOLD-SFX-SAVE01",15);
    bool ok=true;
    for(int i=0;i<2&&ok;i++){
        block[511]=i;
        UINT n=0;
        ok=f_write(&f,block,sizeof block,&n)==FR_OK&&n==sizeof block;
    }
    return f_close(&f)==FR_OK&&ok&&f_rename(tmp,path)==FR_OK;
}
