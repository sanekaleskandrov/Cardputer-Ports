#include "game.h"
#include "level.h"
#include "data.h"
#include "gallery.h"
#include "esp_rom_crc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace gd {
#include "generated/world.inc"
#include "generated/art.inc"
#include "generated/fx.inc"
namespace ui {
#include "generated/interface.inc"
#include "generated/garage.inc"
}
namespace {
FILE *artFile,*iconsFile,*fxFile;
bool failed;
int stage=-1;
constexpr int Workspace=27200;
// In the menus both buffers are available for artwork. A level replaces the
// second buffer during play. Sprite pointers live only until the next fetch.
struct Bank {
    uint8_t* memory;
    unsigned capacity, used, cursor;
    struct Item {unsigned key, start;} items[88];
    void clear(){used=cursor=0;memset(items,0,sizeof items);}
    uint8_t* find(unsigned key){
        for (auto item:items) if (item.key==key) return memory+item.start;
        return nullptr;
    }
    uint8_t* reserve(unsigned key,unsigned bytes){
        if (used+bytes>capacity) clear();
        unsigned at=used;
        used+=bytes;
        items[cursor++%88]={key,at};
        return memory+at;
    }
} bank[2];
bool readAt(FILE* f,void* out,unsigned offset,unsigned len){
    return f && !fseek(f,offset,SEEK_SET) && fread(out,1,len,f)==len;
}
uint8_t* fetch(unsigned off,unsigned size,bool icon=false){
    unsigned key=off|(icon?0x80000000u:0);
    if (failed || !key || !size || size>10000) return nullptr;
    if (auto* p=bank[0].find(key)) return p;
    Bank* chosen=&bank[0];
    unsigned bytes=(size+3)&~3u;
    if (stage<0){
        if (auto* p=bank[1].find(key)) return p;
        if (icon || (chosen->used+bytes>chosen->capacity &&
                     bank[1].used+bytes<=bank[1].capacity)) chosen=&bank[1];
    }
    if (!chosen->memory || bytes>chosen->capacity) {failed=true;return nullptr;}
    uint8_t* out=chosen->reserve(key,bytes);
    if (!readAt(icon?iconsFile:artFile,out,off,size)){failed=true;return nullptr;}
    return out;
}
bool check(FILE* f,unsigned expected,uint32_t checksum,bool icon){
    if (!f) return false;
    unsigned char block[1024];
    unsigned total=0,hash=0;
    for(;;){
        unsigned got=fread(block,1,sizeof block,f);
        if(!got)break;
        total+=got;
        if(total>expected)return false;
        if (icon) for (unsigned j=0;j<got;++j) hash=hash*31+block[j];
        else hash=esp_rom_crc32_le(hash,block,got);
    }
    return !ferror(f) && expected==total && checksum==hash;
}
}
bool ui::loadGallery(){
    bank[0].capacity=28000;bank[1].capacity=Workspace;
    for (Bank& b:bank) if(!(b.memory=(uint8_t*)malloc(b.capacity))) return false;
    iconsFile=fopen("/sd/GDADV/ICONS.DAT","rb");
    artFile=fopen("/sd/GDADV/RAMDATA.DAT","rb");
    fxFile=fopen("/sd/GDADV/RAMDATA.DAT","rb");
    return fxFile && check(artFile,429948,0x15811afau,false) &&
           check(iconsFile,catalogSize,catalogCheck,true);
}
const uint8_t* ui::readMask(const Picture& p){
    return fetch(p.offset,unsigned(p.w)*p.h,true);
}
const uint16_t* spritePixels(const Sprite& s){
    return (const uint16_t*)fetch(s.offset,unsigned(s.w)*s.h*2);
}
void menuCache(){
    if(stage>=0){bank[1].clear();stage=-1;}
}
bool loadStage(int n){
    if(n==stage)return !failed;
    if(n<0 || n>=Count || !bank[1].memory)return false;
    const auto& info=stageFiles[n];
    auto* buf=bank[1].memory;
    if (info[1]>Workspace || info[1]!=sizeof(Object)*levels[n].size ||
        !readAt(artFile,buf,info[0],info[1]) || esp_rom_crc32_le(0,buf,info[1])!=info[2]){
        failed=true;return false;
    }
    bank[1].clear();
    levels[n].objects=(const Object*)buf;
    stage=n;
    return true;
}
bool assetError(){return failed;}
bool readEffect(int8_t* bytes,uint32_t offset,int count){
    return readAt(fxFile,bytes,offset,count);
}
}

namespace gd {
#include "community.inc"
}
