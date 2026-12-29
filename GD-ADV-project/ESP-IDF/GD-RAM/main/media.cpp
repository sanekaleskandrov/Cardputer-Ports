#include "media.h"
#include <stddef.h>
#include <string.h>

#ifdef ESP_PLATFORM
#define GD_FILES "/sd/GDADV/"
#else
#define GD_FILES "SD/GDADV/"
#endif

namespace gd {
namespace {
struct Legacy {
    uint32_t version,sequence;
    uint8_t best[Count],coins[Count],selected,skin,volume,enabled;
    uint32_t check;
};
static_assert(sizeof(Legacy)==36);
template<class Record> uint32_t checksum(const Record& p,size_t limit=offsetof(Record,check)) {
    const uint8_t* src=reinterpret_cast<const uint8_t*>(&p);
    uint32_t v=0;
    for (size_t i=0;i<limit;++i) v=v*31+src[i];
    return v;
}
const char* slot(int k) { return k&1 ? GD_FILES "SAVE1.BIN" : GD_FILES "SAVE0.BIN"; }
// Multiple menu actions can be coalesced into a single write. Keep the last
// successfully saved copy intact even when the sequence advanced by two.
int activeSlot=-1;
FILE* trackFile(int track) {
    char name[64];
    if (track<0 || track>Count) return nullptr;
    snprintf(name,sizeof name,GD_FILES "%02d.PCM", track);
    return fopen(name,"rb");
}
}
bool hasMusic(int index) {
    FILE* probe=trackFile(index);
    if (!probe) return false;
    fclose(probe);
    return true;
}
bool restore(Profile& p) {
    bool found=false;
    for (int i=0;i<2;++i) {
        FILE* file=fopen(slot(i),"rb");
        if (!file) continue;
        Profile v;
        size_t bytes=fread(&v,1,sizeof v,file);
        fclose(file);
        bool ok=bytes==sizeof v;
        if (bytes==offsetof(Profile,orbs)+4 && v.version==0x47444132) {
            if (v.orbs!=checksum(v,offsetof(Profile,orbs))) continue;
            v.version=0x47444133; v.orbs=0;
            v.check=checksum(v); ok=true;
        }
        if (bytes==sizeof(Legacy) && v.version==0x47444131) {
            Legacy old;
            memcpy(&old,&v,sizeof old);
            if (old.check!=checksum(old) || old.skin>=6) continue;
            v=Profile{};
            v.sequence=old.sequence;
            memcpy(v.best,old.best,Count);
            memcpy(v.coins,old.coins,Count);
            v.chosen[0]=old.skin; v.selected=old.selected;
            v.volume=old.volume; v.enabled=old.enabled;
            v.check=checksum(v);
            ok=true;
        }
        if (!ok || v.version!=Profile{}.version || v.check!=checksum(v) ||
            v.body>=ui::Trail || v.selected>=Count || v.volume<1 || v.volume>5 ||
            v.musicVol>10 || v.fxVol>10 || v.rating>5 || v.fire>=6 || v.name[10] ||
            v.enabled>1 || v.path>=10 || (found && int32_t(v.sequence-p.sequence)<=0)) continue;
        for (auto& level:v.online) if (level.normal>100 || level.practice>100 || level.coins>7) ok=false;
        for (auto n:v.pathStars) if (n>100) ok=false;
        for (int j=0;j<Count;++j) if (v.best[j]>100 || v.practiced[j]>100 || v.coins[j]>7) ok=false;
        for (int j=0;j<ui::Categories;++j) if (v.chosen[j]>=ui::sizes[j]) ok=false;
        for (auto color:v.colors) if (color>=ui::Paints) ok=false;
        for (auto tile:v.map) if (tile>=Brushes) ok=false;
        if (ok) { p=v; found=true; activeSlot=i; }
    }
    return found;
}
bool persist(Profile p) {
    p.check=checksum(p);
    const int next=activeSlot==0 ? 1:0;
    FILE* file=fopen(slot(next),"wb");
    if (!file) return false;
    bool ok=fwrite(&p,1,sizeof p,file)==sizeof p;
    if (fclose(file)!=0 || !ok) return false;
    activeSlot=next;
    return true;
}
void Mixer::startTrack(int track) {
    if (song) fclose(song);
    current=track;
    position=0;
    song=trackFile(track);
    if (song) setvbuf(song,nullptr,_IOFBF,4096);
}
void Mixer::render(const AudioState& s,int16_t* stereo,bool sd) {
    int16_t mono[Block]={};
    int track=sd && s.volume && s.musicVol ? s.track:-1;
    if (track!=current) startTrack(track);
    if (s.effectNo!=fxId) {
        fxId=s.effectNo;
        clip=effects[s.effect];
        fxCursor=0;
    }
    if (song) {
        int target=int(int64_t(s.tick)*SoundRate/Rate);
        // Seeking also handles checkpoint restores, new attempts, and audio stalls.
        if (track && (position<target-2000 || position>target+2000)) {
            if (!fseek(song,target*2,SEEK_SET)) position=target;
        }
        int got=int(fread(mono,2,Block,song));
        if (got<Block && track==0 && !fseek(song,0,SEEK_SET))
            got+=int(fread(mono+got,2,Block-got,song));
        position+=got;
    }
    int8_t fx[Block]={};
    int take=clip.length-fxCursor;
    if (take>0) readEffect(fx,clip.offset+fxCursor,take>Block?Block:take);
    for (int i=0;i<Block;++i) {
        int value=mono[i]*s.musicVol/10;
        if (fxCursor<clip.length) {
            if (s.fxVol) value=value/2+int(fx[i])*192*s.fxVol/10;
            ++fxCursor;
        }
        value=value*s.volume/6;
        stereo[2*i]=stereo[2*i+1]=value>32767?32767:value< -32768 ? -32768:value;
    }
}
}
