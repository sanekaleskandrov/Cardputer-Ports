#pragma once
#include "ff.h"
#include <string.h>

// The store manages the four immutable banks only. TRIPS.SAV belongs to the player.
static bool ensureTripFile(){
    FILINFO info{};
    auto present=[&](const char* path,unsigned size){
        return f_stat(path,&info)==FR_OK&&!(info.fattrib&AM_DIR)&&info.fsize==size;
    };
    if(!present("/GAMES/COMMUTE/DASH.BIN",103432)||
       !present("/GAMES/COMMUTE/ROADS.BIN",1517568)||
       !present("/GAMES/COMMUTE/MESH.BIN",1588224)||
       !present("/GAMES/COMMUTE/RADIO.DAT",1923584))return false;
    const char* path="/GAMES/COMMUTE/TRIPS.SAV";
    FRESULT result=f_stat(path,&info);
    if(result==FR_OK)return !(info.fattrib&(AM_DIR|AM_RDO))&&info.fsize==130*512;
    if(result!=FR_NO_FILE)return false;
    // Never truncate an existing save or reuse a partial file from an interrupted boot.
    FIL file{};
    char tmp[]="/GAMES/COMMUTE/TRIPS.NEW";
    for(int attempt=0;;attempt++){
        result=f_open(&file,tmp,FA_CREATE_NEW|FA_WRITE);
        if(result==FR_OK)break;
        if(result!=FR_EXIST||attempt==10)return false;
        tmp[sizeof(tmp)-2]='0'+attempt;
    }
    BYTE block[512]{};
    bool ok=true;
    for(int i=0;i<130&&ok;i++){
        if(i%65==0){memcpy(block,"DNCADV01",8);block[8]=i/65;}
        else if(i%65==1)memset(block,0,9);
        UINT n=0;
        ok=f_write(&file,block,sizeof block,&n)==FR_OK&&n==sizeof block;
    }
    return f_close(&file)==FR_OK&&ok&&f_rename(tmp,path)==FR_OK;
}
