// Only write the inactive half of a preallocated world file. The last write
// commits the header; a torn payload fails its checksum on the next boot.
bool writeWorld(int slot,int bank,const void* metadata,const void* data,int sectors){
    if(unsigned(slot)>2 || unsigned(bank)>1 || unsigned(sectors)>32)return false;
    char name[]="/games/MC/WORLD1.SAV";name[sizeof(name)-6]='1'+slot;
    FILE* f=fopen(name,"rb");if(!f)return false;
    auto& stream=*reinterpret_cast<Stream*>(f);
    uint32_t blocks[66];bool ok=stream.a->size==66*512;
    for(unsigned i=0;ok && i<66;i++){
        auto c=cluster(stream,i/spc);
        if(!clusterOK(c)){ok=false;break;}
        blocks[i]=lba(c)+i%spc;
        for(unsigned j=0;j<i;j++)if(blocks[i]==blocks[j])ok=false;
    }
    fclose(f);cached=0;
    if(!ok)return false;
    for(int b=0;b<2;b++)if(!sector(blocks[b*33],chunk)||memcmp(chunk,"MCPE030!",8)||
        chunk[8]!=slot || chunk[9]!=b)return false;
    for(int i=sectors;i>=0;i--){
        feed();
        unsigned block=blocks[bank*33+i];
        const auto src=i?static_cast<const uint8_t*>(data)+(i-1)*512:static_cast<const uint8_t*>(metadata);
        if(cmd(24,block)){deselect();return false;}
        xfer(255);xfer(254);
        for(int j=0;j<512;j++)xfer(src[j]);
        xfer(255);xfer(255);ok=(xfer(255)&31)==5;
        unsigned start=cycles();
        while(!xfer(255))if(cycles()-start>mhz*500000){ok=false;break;}
        deselect();
        if(!ok || !sector(block,chunk) || memcmp(src,chunk,512))return false;
    }
    return true;
}
