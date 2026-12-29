#include "data.h"
#include "gallery.h"
#ifdef GD_SD_GARAGE
#include <stdio.h>
#include <string.h>
#endif
namespace gd {
#include "generated/world.inc"
#include "generated/art.inc"
#include "generated/fx.inc"
namespace ui {
#include "generated/interface.inc"
#include "generated/garage.inc"
#ifdef GD_SD_GARAGE
namespace {
// A page, the equipped forms and a burst animation fit simultaneously. Cache misses
// happen on menu changes; no SD reads are required for an already drawn costume.
constexpr unsigned Slots=64, MaxBytes=24*24;
struct Slot { const Picture* picture; uint8_t bytes[MaxBytes]; };
Slot cache[Slots];
unsigned replace=0, position=0;
FILE* catalog=nullptr;
}
bool loadGallery() {
    if (catalog) return true;
#ifdef ESP_PLATFORM
    catalog=fopen("/sd/GDADV/ICONS.DAT","rb");
#else
    catalog=fopen("SD/GDADV/ICONS.DAT","rb");
#endif
    if (!catalog) return false;
    setvbuf(catalog,nullptr,_IOFBF,4096);
    uint32_t hash=0;
    for (unsigned n=0;n<catalogSize;) {
        uint8_t scratch[1024];
        unsigned got=fread(scratch,1,sizeof scratch,catalog);
        if (!got) break;
        for (unsigned j=0;j<got;++j) hash=hash*31+scratch[j];
        n+=got;
    }
    if (hash!=catalogCheck || ftell(catalog)!=long(catalogSize) || fgetc(catalog)!=EOF ||
        fseek(catalog,0,SEEK_SET)) {
        fclose(catalog);
        catalog=nullptr;
        return false;
    }
    return true;
}
const uint8_t* readMask(const Picture& pic) {
    for (const Slot& s:cache) if (s.picture==&pic) return s.bytes;
    unsigned size=unsigned(pic.w)*pic.h;
    if (!catalog || size>MaxBytes || pic.offset+size>catalogSize) return nullptr;
    if (position!=pic.offset && fseek(catalog,pic.offset,SEEK_SET)) return nullptr;
    Slot& s=cache[replace++%Slots];
    if (fread(s.bytes,1,size,catalog)!=size) {
        s.picture=nullptr;
        position=~0u;
        return nullptr;
    }
    position=pic.offset+size;
    s.picture=&pic;
    return s.bytes;
}
#endif
}
}
