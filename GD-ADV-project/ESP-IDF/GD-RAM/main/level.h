#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace gdweb {
constexpr unsigned Limit=4526,Slots=32,MaxID=999999999;
constexpr uint32_t Magic=0x31574447;
struct Header{
    uint32_t magic,id,count,finish,skipped,track;
    char name[24];
    uint32_t crc;
};
static_assert(sizeof(Header)==52);
inline bool known(unsigned id){
    switch(id){
    case 1:case 2:case 3:case 4:case 5:case 6:case 7:case 8:case 9:case 10:
    case 11:case 12:case 13:case 15:case 16:case 17:case 18:case 19:case 20:case 21:
    case 35:case 36:case 39:case 40:case 41:case 45:case 46:case 47:case 48:
    case 49:case 50:case 51:case 53:case 54:case 61:case 62:case 65:case 66:
    case 67:case 68:case 69:case 70:case 71:case 72:case 73:case 74:case 75:
    case 83:case 84:case 94:case 103:case 110:case 140:case 141:case 142:return true;
    default:return false;
    }
}
inline uint32_t crc(const void* ptr,unsigned bytes,uint32_t prev=0){
    uint32_t v=~prev;
    const uint8_t* p=(const uint8_t*)ptr;
    while(bytes--){
        v^=*p++;
        for(int i=0;i<8;i++)v=(v>>1)^(0xedb88320u&-(v&1u));
    }
    return ~v;
}
inline bool valid(const Header& h){
    if(h.magic!=Magic||!h.id||h.id>MaxID||!h.count||h.count>Limit||
       h.finish<120||h.finish>32882||h.track>10||h.name[23])return false;
    for(unsigned char c:h.name)if(c&& (c<32||c>126))return false;
    return true;
}
template<class T> bool verify(const Header& h,const T* items){
    static_assert(sizeof(T)==6);
    if(!valid(h)||crc(items,6*h.count,crc(&h,offsetof(Header,crc)))!=h.crc)return false;
    int x=0;
    for(unsigned i=0;i<h.count;i++){
        const auto& v=items[i];
        if(!known(v.id)||v.x<x||v.y< -1024||v.y>4096||v.flags>47||
           (v.id!=142&&v.flags>15)||unsigned(v.x)>=h.finish)return false;
        x=v.x;
    }
    return true;
}
#ifndef GDWEB_DIR
#define GDWEB_DIR "/sd/GDADV/"
#endif
constexpr const char* Request=GDWEB_DIR "BDGD.REQ";
constexpr const char* Resume=GDWEB_DIR "BDGD.RUN";
constexpr const char* Browse=GDWEB_DIR "BDHUB.REQ";
// Tile numbers match the supplied creator menu. Values above 14 are the
// quick searches. The network side constructs all URLs and form fields.
enum Catalog : unsigned {
    Top=2, Daily=6, Weekly, Event, Gauntlets, Featured, Lists,
    Packs=13, ByName, Downloads, Likes, Trending, Recent, MagicSearch, Awarded, Hall, NewsFeed
};
inline bool isCatalog(unsigned id){
    return id==Top||(id>=Daily&&id<=Lists)||(id>=Packs&&id<=NewsFeed);
}
inline void path(char* out,unsigned slot){
    snprintf(out,48,GDWEB_DIR "LV%02u.GDL",slot);
}
inline bool info(unsigned slot,Header& h){
    char file[48];path(file,slot);
    FILE* f=fopen(file,"rb");
    if(!f)return false;
    bool ok=fread(&h,1,sizeof h,f)==sizeof h&&valid(h)&&
        !fseek(f,0,SEEK_END)&&ftell(f)==long(sizeof h+6*h.count);
    fclose(f);return ok;
}
inline unsigned number(const char* s){
    unsigned n=0;
    for(;*s;++s){
        if(*s<'0'||*s>'9'||n>MaxID/10)return 0;
        n=n*10+(*s-'0');
    }
    return n;
}
// Both sides only accept a small decimal ID. Never interpret data on the
// removable card as a URL, a filename, an executable or a Wi-Fi profile.
inline unsigned readID(const char* file){
    FILE* f=fopen(file,"rb");
    if(!f)return 0;
    char text[11]{};
    size_t n=fread(text,1,10,f);
    bool ok=n&&n<=9&&!ferror(f)&&strlen(text)==n;
    fclose(f);
    return ok?number(text):0;
}
inline bool writeID(const char* file,unsigned id){
    if(!id||id>MaxID)return false;
    if(FILE* old=fopen(file,"rb")){
        fclose(old);
        unsigned previous=readID(file);
        if(!previous)return false;
        if(previous==id)return true;
    }
    FILE* f=fopen(file,"wb");
    if(!f)return false;
    bool ok=fprintf(f,"%u",id)>0;
    return fclose(f)==0&&ok&&readID(file)==id;
}
}
