#pragma once
#include "ff.h"
#include <string.h>

// The original port keeps its tagged two-sector profile in PGS.
static bool ensureProfile(){
    FILINFO info{};
    auto present=[&](const char* path,unsigned size){
        return f_stat(path,&info)==FR_OK&&!(info.fattrib&AM_DIR)&&info.fsize==size;
    };
    if(!present("/GAMES/PUKEY/ART.BIN",3673288)||!present("/GAMES/PUKEY/EVENTS.BIN",45776)||
       !present("/GAMES/PUKEY/ROOMS.BIN",92342)||!present("/GAMES/PUKEY/SURFACE.BIN",64800)||
       !present("/GAMES/PUKEY/WORDS.BIN",1188864))return false;
    auto bank=[&](char prefix,unsigned size){
        char path[]="/GAMES/PUKEY/G00.BIN";
        char* name=path+sizeof("/GAMES/PUKEY/")-1;
        name[0]=prefix;
        for(unsigned j=0;size;j++){
            name[1]='0'+j/10;name[2]='0'+j%10;
            unsigned bytes=size<8388608?size:8388608;
            if(!present(path,bytes))return false;
            size-=bytes;
        }
        return true;
    };
    if(!bank('G',265831168)||!bank('M',54526686))return false;
    auto res=f_stat("/GAMES/PGS",&info);
    if(res==FR_NO_FILE){
        if(f_mkdir("/GAMES/PGS")!=FR_OK)return false;
    }else if(res!=FR_OK||!(info.fattrib&AM_DIR))return false;
    const char* path="/GAMES/PGS/STATE.SAV";
    res=f_stat(path,&info);
    if(res==FR_OK)return !(info.fattrib&(AM_DIR|AM_RDO))&&info.fsize==1024;
    if(res!=FR_NO_FILE)return false;
    FIL f{};
    char tmp[]="/GAMES/PGS/STATE.NEW";
    for(int attempt=0;;attempt++){
        res=f_open(&f,tmp,FA_CREATE_NEW|FA_WRITE);
        if(res==FR_OK)break;
        if(res!=FR_EXIST||attempt==10)return false;
        tmp[sizeof(tmp)-2]='0'+attempt;
    }
    BYTE block[512]{};
    memcpy(block+496,"GOLD-PGS-SAVE01",15);
    bool ok=true;
    for(int i=0;i<2&&ok;i++){
        block[511]=i;
        UINT n=0;
        ok=f_write(&f,block,sizeof block,&n)==FR_OK&&n==sizeof block;
    }
    return f_close(&f)==FR_OK&&ok&&f_rename(tmp,path)==FR_OK;
}
