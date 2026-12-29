// Position only. No commands, file access or setup changes over the link.
static float peerTTL,peerX,peerZ,peerYaw;
static char outgoing[18];
static unsigned received;
static uint8_t incoming[8];
static const char *position(void){
    float scale=track>=4?50:200;
    int16_t v[4]={(int16_t)(car.x*scale),(int16_t)(car.z*scale),(int16_t)(car.yaw*10000),track};
    uint8_t *data=(uint8_t*)v;
    outgoing[0]='~';
    for(int i=0;i<8;i++){
        if(i<7)data[7]^=data[i];
        outgoing[1+2*i]='a'+(data[i]>>4);
        outgoing[2+2*i]='a'+(data[i]&15);
    }
    outgoing[17]=0;return outgoing;
}
static bool linkByte(int c){
    if(c=='~'){received=1;return true;}
    if(!received)return false;
    if(c<'a'||c>'p'){received=0;return true;}
    int i=(received-1)>>1;
    incoming[i]=(received&1)?(c-'a')*16:incoming[i]+c-'a';
    if(++received==17){
        received=0;
        unsigned crc=0;for(int j=0;j<8;j++)crc^=incoming[j];
        int16_t v[3];memcpy(v,incoming,6);
        float scale=track>=4?.02f:.005f,x=v[0]*scale,z=v[1]*scale;
        if(!crc&&incoming[6]==track&&absf(x)<=raceData.xmax+1&&absf(z)<=raceData.zmax+1){
            peerX=x;peerZ=z;peerYaw=v[2]*.0001f;peerTTL=.9f;
        }
    }
    return true;
}
