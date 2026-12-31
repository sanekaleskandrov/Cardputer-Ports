#pragma once
#include "ff.h"
#include <string.h>

// Match the existing ports' tagged sector formats, including their slot numbers.
constexpr unsigned saveCount=sizeof saves/sizeof *saves;
#ifdef TERRARIA_STORE
constexpr unsigned pages=22532;
#elif defined(LONGDRIV_STORE)
constexpr unsigned pages=6;
#else
constexpr unsigned pages=2;
#endif
static void blankPage(BYTE* p,unsigned slot,unsigned index){
    memset(p,0,512);
#ifdef TERRARIA_STORE
    memcpy(p,"TER1",4);
    p[4]=slot;p[6]=index&255;p[7]=index>>8;
#elif defined(SAVE_TAG)
    static_assert(sizeof SAVE_TAG==16);
    memcpy(p+496,SAVE_TAG,15);
    p[511]=index;
#else
    memcpy(p+496,slot?"GOLD-SDV-BOOK01":"GOLD-SDV-SAVE01",15);
    p[511]=index;
#endif
}
static bool matchingPrefix(FIL& file,unsigned slot){
    if(!f_size(&file)||f_size(&file)>pages*512||f_size(&file)%512)return false;
    BYTE expected[512],actual[512];
    for(unsigned i=0;i<f_size(&file)/512;++i){
        UINT n=0;
        blankPage(expected,slot,i);
        if(f_read(&file,actual,512,&n)!=FR_OK||n!=512||memcmp(actual,expected,512))return false;
    }
    return true;
}
static bool createSave(const char* path,unsigned slot){
    FIL file{};
    char tmp[32];strcpy(tmp,path);
    auto ext=strrchr(tmp,'.')+1;
    strcpy(ext,"NEW");
    // Resume only a verified blank prefix. Never truncate a foreign temporary file.
    for(int attempt=0;;++attempt){
        auto r=f_open(&file,tmp,FA_CREATE_NEW|FA_WRITE);
        if(r==FR_OK)break;
        if(r!=FR_EXIST)return false;
        if(f_open(&file,tmp,FA_READ|FA_WRITE)==FR_OK){
            if(matchingPrefix(file,slot))break;
            if(f_close(&file)!=FR_OK)return false;
        }
        if(attempt==10)return false;
        ext[2]='0'+attempt;
    }
    BYTE block[512];
    bool ok=true;
    for(unsigned i=f_size(&file)/512;i<pages&&ok;++i){
#ifdef TERRARIA_STORE
        if(!(i%512)){
            progress(4+92*(slot*pages+i)/(pages*saveCount));
            if(i&&f_sync(&file)!=FR_OK){ok=false;break;}
        }
#endif
        blankPage(block,slot,i);
        UINT n=0;
        ok=f_write(&file,block,512,&n)==FR_OK&&n==512;
    }
    return f_close(&file)==FR_OK&&ok&&f_rename(tmp,path)==FR_OK;
}
static bool ensureProfile(){
    FILINFO info{};
    for(auto& asset:requiredFiles)
        if(f_stat(asset.path,&info)!=FR_OK||(info.fattrib&AM_DIR)||info.fsize!=asset.bytes)return false;
    auto dir=f_stat(SAVE_ROOT,&info);
    if(dir==FR_NO_FILE){
        if(f_mkdir(SAVE_ROOT)!=FR_OK)return false;
    }else if(dir!=FR_OK||!(info.fattrib&AM_DIR))return false;
    bool missing[saveCount]{};
    char paths[saveCount][32]{};
    for(unsigned i=0;i<saveCount;++i){
        strcpy(paths[i],SAVE_ROOT "/");strcat(paths[i],saves[i]);
        auto r=f_stat(paths[i],&info);
        if(r==FR_NO_FILE)missing[i]=true;
        else if(r!=FR_OK||(info.fattrib&(AM_DIR|AM_RDO))||info.fsize!=pages*512)return false;
    }
#ifdef STARDEW_STORE
    // A pre-story farm may lack CHAPTER.SAV. A current farm needs both halves.
    if(missing[0]&&!missing[1])return false;
    if(!missing[0]&&missing[1]){
        FIL file{};
        if(f_open(&file,paths[0],FA_READ)!=FR_OK)return false;
        BYTE block[512];bool ok=true;
        for(unsigned j=0;j<2&&ok;++j){
            UINT n=0;
            ok=f_read(&file,block,512,&n)==FR_OK&&n==512&&memcmp(block,"SDV2",4);
        }
        if(f_close(&file)!=FR_OK||!ok)return false;
    }
#endif
    for(unsigned i=0;i<saveCount;++i)
        if(missing[i]&&!createSave(paths[i],i))return false;
    return true;
}
