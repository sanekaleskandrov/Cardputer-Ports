// One preallocated file, three trips, alternating sectors per trip.
bool storeTrip(unsigned slot,const void* src){
    if(slot>=6)return false;
    auto fp=fopen("/games/TLD/state.sav","rb");
    if(!fp)return false;
    auto& stream=*reinterpret_cast<Stream*>(fp);
    auto c=cluster(stream,slot/spc);
    bool valid=stream.a->size==3072&&clusterOK(c);
    fclose(fp);
    if(!valid)return false;
    uint32_t block=lba(c)+slot%spc;
    alignas(4) uint8_t data[512];
    feed();cached=0;
    if(!sector(block,data)||memcmp(data+496,"GOLD-TLD-SAVE01",15)||data[511]!=slot)return false;
    memcpy(data,src,496);
    if(cmd(24,block)){deselect();return false;}
    xfer(255);xfer(254);
    for(auto byte:data)xfer(byte);
    xfer(255);xfer(255);bool ok=(xfer(255)&31)==5;
    unsigned t=cycles();
    while(!xfer(255))if(cycles()-t>mhz*500000){ok=false;break;}
    deselect();
    return ok&&sector(block,chunk)&&!memcmp(data,chunk,512);
}
