// One model in RAM. Only read the SD on menu changes. No sector writes.
#ifdef HOST
#ifdef WEB
static uint8_t pack[PACK_SIZE];
static bool mountGarage(void){return true;}
static bool fetch(unsigned offset,void *dst,unsigned len){
    if(offset>PACK_SIZE||len>PACK_SIZE-offset)return false;
    memcpy(dst,pack+offset,len);return true;
}
#else
static FILE *pack;
static bool mountGarage(void){
    if(!pack)pack=fopen("FRL217.PAK","rb");
    return pack!=NULL;
}
static bool fetch(unsigned offset,void *dst,unsigned len){
    return offset<=PACK_SIZE&&len<=PACK_SIZE-offset&&!fseek(pack,offset,SEEK_SET)&&fread(dst,1,len,pack)==len;
}
#endif
static uint32_t crc32_le(uint32_t crc,const uint8_t *p,unsigned n){
    crc=~crc;
    while(n--){
        crc^=*p++;
        for(int i=0;i<8;i++)crc=(crc>>1)^(crc&1?0xedb88320u:0);
    }
    return ~crc;
}
#else
#include "sd.h"
#include "fat.h"
extern uint32_t crc32_le(uint32_t,const uint8_t*,unsigned);
static uint32_t posCluster,posIndex;
static bool mountGarage(void){
    if(!startSD()||!mount()||!list()||!count||files[0].size!=PACK_SIZE)return false;
    posCluster=files[0].first;posIndex=0;
    return true;
}
static bool fetch(unsigned offset,void *dst,unsigned len){
    if(offset>PACK_SIZE||len>PACK_SIZE-offset)return false;
    unsigned index=offset/512/spc;
    if(index<posIndex){posIndex=0;posCluster=files[0].first;}
    while(posIndex<index){
        posCluster=next(posCluster);posIndex++;
        if(!clusterOK(posCluster))return false;
    }
    Reader r={posCluster,offset/512%spc,512,PACK_SIZE-offset};
    if(offset%512){
        if(!sector(lba(r.c)+r.index++,chunk))return false;
        r.offset=offset%512;
    }
    return readFile(&r,dst,len);
}
#endif
typedef struct {uint32_t offset;uint16_t size,limit;} Group;
typedef struct {uint32_t offset,crc;uint16_t bytes;uint8_t flags,aux;char name[20];uint16_t cost,bonus;} Item;
_Static_assert(sizeof(Item)==36,"pack record");
static Group groups[SLOTS];
static Item fitted[SLOTS];
static uint8_t garage[GARAGE_BYTES-544] __attribute__((aligned(4)));
// Mutually exclusive uses: the title characters, engine bay or track surface.
enum { GROUND_BYTES=20480 };
#ifdef FRL_WIFI
// ESP-IDF releases its boot buffers to the heap before app_main.
static uint8_t *ground;
#else
static uint8_t ground[GROUND_BYTES] __attribute__((aligned(4)));
#endif
static uint16_t levels[72];
static int resident;
static uint8_t *part[SLOTS];
static uint8_t decalSize[LAYERS];
static int loaded,uiPage,opponent,section;
static struct {
    float xmax,zmax,sx,sz,yaw,length;
    uint16_t nc,nb,palette[16];
    int16_t points[402],markers[144],blocks[256];
    uint16_t nv,nt;
    int16_t xyz[420*3];
    union {uint32_t faces[1008];struct {uint32_t slopes[800];int16_t trees[128][3];};};
} raceData;
_Static_assert(sizeof raceData==8220,"course record");
enum {RECORD_BYTES=sizeof raceData+GROUND_BYTES};
static Mesh detail;
static const uint16_t roadPaint[]={0,RGB(56,63,70),RGB(246,245,231)};
static const Mesh *terrain;
static bool validMesh(const uint8_t *p,unsigned len){
    while(len){
        if(len<6||p[0]>15)return false;
        unsigned nv=p[1],nt=p[2],bytes=6+6*nv+4*nt;
        if(bytes>len||!nv||!nt)return false;
        p+=6+6*nv;
        for(unsigned j=0;j<nt;j++,p+=4)
            if(p[0]>=nv||p[1]>=nv||p[2]>=nv||p[3]>32)return false;
        len-=bytes;
    }
    return true;
}
static bool fit(int slot){
    int id=slot?tune[slot]:0;
    if(slot==DECAL){id=layers[selected].id;part[slot]=decals[selected];}
    if(slot==INTAKE){
        if(id>=(fitted[MOTOR].aux&7))return false;
        id+=fitted[MOTOR].aux>>3;
    }
    Group g=groups[slot];Item *it=&fitted[slot];
    if(id>=g.size||g.offset>PACK_SIZE||!fetch(g.offset+id*sizeof(Item),it,sizeof(Item)))return false;
    it->name[19]=0;
    unsigned len=it->bytes;
    uint8_t *p=part[slot];
    if(len>g.limit||(slot==DECAL&&len>544)||!fetch(it->offset,p,len)||crc32_le(0,p,len)!=it->crc)return false;
    if(slot==KIT)return len==20;
    if(slot==RIM&&(!it->flags||it->flags>3||!it->aux||it->aux>4))return false;
    if(slot==DECAL){
        if(!id)return !len;
        if(len!=544||(it->flags!=32&&it->flags!=48&&it->flags!=60&&it->flags!=64))return false;
        decalSize[selected]=it->flags;
        return true;
    }
    if(slot==LIVERY)return len==(id?6176:0);
    if(slot==MOTOR){
        if(it->flags>=21||len<144||!(it->aux&7))return false;
        memcpy(levels,p,sizeof levels);
        p+=144;len-=144;
    }
    if(!slot){
        if(len<19632)return false;
        p+=19632;len-=19632;
    }
    return validMesh(p,len);
}
static bool loadLayers(void){
    int was=selected;
    for(int i=0;i<LAYERS;i++)if(i!=was&&layers[i].id){
        selected=i;if(!fit(DECAL)){selected=was;return false;}
    }
    selected=was;return fit(DECAL);
}
static bool loadCar(void){
    loaded=0;
    if(!fetch(8+model*sizeof groups,groups,sizeof groups))return false;
    unsigned used=0;
    for(int i=0;i<SLOTS;i++){
        if(i==MOTOR)used=0;
        if(i==DECAL){if(!loadLayers())return false;continue;}
        part[i]=(i>=MOTOR?ground:garage)+used;
        used+=groups[i].limit;
        if(used>(i>=MOTOR?11000:sizeof garage)||used%2||!fit(i))return false;
    }
    resident=-1;
    loaded=1;return true;
}
static void prepareScene(void){
    int dst=page==RACE?20+track:page==GARAGE&&section==4?10:page;
    if(!loaded||resident==dst)return;
    if(page==HOME||page==RACE){
        int id=page==HOME?1:track;
        if(!fetch(BASE_SIZE+id*RECORD_BYTES,&raceData,sizeof raceData)||
           crc32_le(0,(const uint8_t*)&raceData,sizeof raceData)!=courseCRC[id]){
            loaded=0;return;
        }
        detail=(Mesh){raceData.xyz,raceData.faces,id<4?tiresP:roadPaint,raceData.nv,raceData.nt,id<4?1.f/128:1.f/64};
        terrain=id<4?&road:&detail;
        // Sample static props once, including both ends of a sloping barrier.
        for(int i=0;i<raceData.nb*4;i+=4){
            const int16_t *p=raceData.blocks+i;
            blockY[i/2]=128*height(p[0]/64.f,p[1]/64.f);
            blockY[i/2+1]=128*height((p[0]+p[2])/64.f,(p[1]+p[3])/64.f);
        }
        for(int i=0;i<raceData.nc;i++)
            markerY[i]=128*height(raceData.markers[2*i]/32.f,raceData.markers[2*i+1]/32.f);
    }
    if(page==GARAGE){
        if(resident!=10&&resident!=GARAGE&&!fetch(ROOM_OFFSET,ground+11000,6176)){loaded=0;return;}
        if(section==4){
            for(int i=MOTOR;i<SLOTS;i++)if(!fit(i)){loaded=0;return;}
        }else loaded=fetch(ROOM_OFFSET+6176,ground,ROOM_BYTES)&&crc32_le(0,ground,ROOM_BYTES)==ROOM_CRC;
    }else if(page==HOME){
        loaded=fetch(CAST_OFFSET,ground,CAST_BYTES)&&crc32_le(0,ground,CAST_BYTES)==CAST_CRC&&validMesh(ground+2080,CAST_MESH-2080);
    }else if(page==RACE){
        loaded=fetch(BASE_SIZE+track*RECORD_BYTES+sizeof raceData,ground,GROUND_BYTES)&&crc32_le(0,ground,GROUND_BYTES)==surfaceCRC[track];
    }else return;
    resident=dst;
}
static void openGarage(void){
    char sig[8];
    loaded=uiPage=0;
    if(mountGarage()&&fetch(0,sig,8)&&!memcmp(sig,"FRL217V7",8))loadCar();
}
static void changePart(int slot){
    if(!fit(slot)){loaded=0;return;}
    if(slot==RIM)tune[OFFSET]=tune[REAR_OFFSET]=tune[RIM_SIZE]=0;
    if(slot==MOTOR){
        for(int i=POWER;i<=ECU;i++)tune[i]=0;
        tune[INTAKE]=0;
        if(!fit(INTAKE)){loaded=0;return;}
    }
    if(slot==INTAKE||slot==MOTOR){
        tune[PIPES]=0;
        for(int i=TURBO;i<=FILTER;i++){
            tune[i]=0;
            if(!fit(i)){loaded=0;return;}
        }
    }
    if(slot==KIT){
        for(int j=1;j<=20;j++){
            tune[j]=part[KIT][j-1];
            if(!fit(j)){loaded=0;break;}
        }
    }
}
static float anchor(int i){return ((const int16_t*)garage)[i]*.001f;}
static int engine(void){return fitted[MOTOR].flags;}
static const uint16_t *uiImage(int offset,unsigned len){
    // The depth buffer is idle in the menus. Cache only the visible page.
    if(uiPage!=offset){
        if(!fetch(offset,depth,len))memset(depth,0,len);
        uiPage=offset;
    }
    return &depth[0][0];
}
