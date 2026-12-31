// Each action is a strip of sector-aligned RGB565 frames. Only live frames
// and recently used directory entries occupy internal SRAM.
struct Strip {u32 block;u16 count;u8 w,h,fps,stride;u16 reserved;};
struct Directory {Strip strip[32];char name[32];u8 count,pad[95];};
static_assert(sizeof(Strip)==12&&sizeof(Directory)==512);
Directory directory;
int directoryId=-1,actor,actionSlot,toolTime,toolId,toolPot;
u32 bankBlocks;
struct Descriptor {int key;Strip strip;} descriptors[80];
constexpr int cacheBlocks=72;
alignas(4) u16 frameCache[cacheBlocks*256];
struct Cached {u32 block;int length;} cachedFrames[cacheBlocks];
int cacheHead,descriptorHead;
void resetMotion(){
    memset(cachedFrames,0,sizeof cachedFrames);
    cacheHead=0;
}
bool readMotion(u32 block,int n,void* dst){
    if(block<bankBlocks&&unsigned(n)<=bankBlocks-block&&
       !fseek(motions,block*512,SEEK_SET)&&fread(dst,512,n,motions)==unsigned(n))return true;
    error="MOTION.BIN";return false;
}
bool openMotion(){
    if(fseek(motions,0,SEEK_END))return false;
    long bytes=ftell(motions);
    if(bytes<=266*512||bytes%512)return false;
    bankBlocks=bytes/512;
    return readMotion(9,1,&directory)&&!memcmp(&directory,"PVZTIME2",8);
}
bool readDirectory(int id){
    if(id==directoryId)return true;
    directoryId=-1;
    if(unsigned(id)>=effectEnd||!readMotion(10+id,1,&directory))return false;
    directory.name[31]=0;directoryId=id;return true;
}
Strip stripFor(int id,int slot){
    if(unsigned(slot)>=32||unsigned(id)>=effectEnd)return {};
    int key=1+32*id+slot;
    for(auto& d:descriptors)if(d.key==key)return d.strip;
    if(!readDirectory(id))return {};
    auto s=directory.strip[slot];
    if(!s.count)s=directory.strip[0];
    if(!s.count||!s.w||!s.h||!s.fps||s.stride>cacheBlocks||s.w*s.h>256*s.stride||
       s.block<266||s.block>=bankBlocks||unsigned(s.stride*s.count)>bankBlocks-s.block){
        error="MOTION.BIN";return {};
    }
    descriptors[descriptorHead]={key,s};
    descriptorHead=(descriptorHead+1)%size(descriptors);
    return s;
}
const u16* filmFrame(Strip s,int frame){
    if(!s.count||unsigned(frame)>=s.count)return nullptr;
    u32 block=s.block+frame*s.stride;
    for(int i=0;i<cacheBlocks;i++)
        if(cachedFrames[i].block==block&&cachedFrames[i].length==s.stride)return frameCache+i*256;
    if(cacheHead+s.stride>cacheBlocks)cacheHead=0;
    int pos=cacheHead;cacheHead+=s.stride;
    // Drop any overlapping frames, including a frame starting before pos.
    for(int i=0;i<cacheHead;i++)if(i+cachedFrames[i].length>pos)cachedFrames[i]={};
    auto dst=frameCache+pos*256;
    if(!readMotion(block,s.stride,dst))return nullptr;
    cachedFrames[pos]={block,s.stride};
    return dst;
}
