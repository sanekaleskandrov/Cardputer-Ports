// Only write the inactive half of the preallocated trip file. The last write
// commits the header; a torn payload fails its checksum on the next boot.
bool writeTrip(int bank,const void* metadata,const void* data,int sectors){
    if(unsigned(bank)>1 || unsigned(sectors)>64)return false;
    FILE* f=fopen("/games/COMMUTE/TRIPS.SAV","rb");if(!f)return false;
    auto& stream=*reinterpret_cast<Stream*>(f);
    uint32_t blocks[130];bool ok=stream.a->size==130*512;
    for(unsigned i=0;ok && i<130;i++){
        auto c=cluster(stream,i/spc);
        if(!clusterOK(c)){ok=false;break;}
        blocks[i]=lba(c)+i%spc;
        for(unsigned j=0;j<i;j++)if(blocks[i]==blocks[j])ok=false;
    }
    fclose(f);cached=0;
    if(!ok)return false;
    for(int b=0;b<2;b++)if(!sector(blocks[b*65],chunk)||memcmp(chunk,"DNCADV01",8)||
        chunk[8]!=b)return false;
    for(int i=sectors;i>=0;i--){
        unsigned block=blocks[bank*65+i];
        const auto src=i?static_cast<const uint8_t*>(data)+(i-1)*512:static_cast<const uint8_t*>(metadata);
        if(disk_write(0,src,block,1)!=RES_OK)return false;
    }
    return true;
}
