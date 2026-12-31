#pragma once
#include "ff.h"
#include <string.h>

// Keep writable worlds outside DeckDuo's replaceable game data. Only missing
// slots are provisioned; never open a player's file with write access here.
static bool ensureWorlds(){
    FILINFO info{};
    if(f_stat("/GAMES/MCPE/ART.BIN",&info)!=FR_OK || info.fsize!=69882 ||
       f_stat("/GAMES/MCPE/SOUND.DAT",&info)!=FR_OK || info.fsize!=656896)return false;
    FRESULT result=f_stat("/GAMES/MC",&info);
    if(result==FR_NO_FILE){
        if(f_mkdir("/GAMES/MC")!=FR_OK)return false;
    }else if(result!=FR_OK||!(info.fattrib&AM_DIR))return false;
    for(unsigned i=0;i<3;i++){
        char path[]="/GAMES/MC/WORLD1.SAV",tmp[]="/GAMES/MC/WORLD1.NEW";
        path[sizeof(path)-6]=tmp[sizeof(tmp)-6]='1'+i;
        result=f_stat(path,&info);
        if(result==FR_OK){
            if((info.fattrib&AM_DIR)||info.fsize!=66*512)return false;
            continue;
        }
        if(result!=FR_NO_FILE)return false;
        FIL file{};
        // A power loss may have left an incomplete .NEW. Do not reuse it.
        for(int attempt=0;;attempt++){
            result=f_open(&file,tmp,FA_CREATE_NEW|FA_WRITE);
            if(result==FR_OK)break;
            if(result!=FR_EXIST||attempt==10)return false;
            tmp[sizeof(tmp)-2]='0'+attempt;
        }
        BYTE block[512]{};
        bool ok=true;
        for(unsigned j=0;j<66&&ok;j++){
            if(j%33==0){
                memcpy(block,"MCPE030!",8);block[8]=i;block[9]=j/33;
            }else if(j%33==1)memset(block,0,10);
            UINT n=0;
            ok=f_write(&file,block,sizeof block,&n)==FR_OK&&n==sizeof block;
        }
        if(f_close(&file)!=FR_OK||!ok||f_rename(tmp,path)!=FR_OK)return false;
    }
    return true;
}
