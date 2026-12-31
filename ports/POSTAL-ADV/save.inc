// BinDeck exposes FAT32 read-only. Only update one of the two preallocated
// profile sectors, after checking the chain, size, signature and slot number.
bool storeProfile(unsigned slot,const void* record){
    if(slot>1 || spc<2) return false;
    FILE* f=fopen("/games/P1/GAME.SAV","rb");
    if(!f) return false;
    Asset a=*reinterpret_cast<Stream*>(f)->a;
    fclose(f);
    if(a.size!=1024 || !clusterOK(a.first) || next(a.first)<0xffffff8) return false;
    const unsigned block=lba(a.first)+slot;
    cached=0;
    if(!sector(block,chunk) || memcmp(chunk,"POSTAL-ADV01",12) || chunk[12]!=slot) return false;
    const auto* bytes=static_cast<const uint8_t*>(record);
    if(memcmp(chunk,bytes,13)) return false;
    if(cmd(24,block)){deselect();return false;}
    xfer(255);xfer(254);
    for(int i=0;i<512;i++) xfer(bytes[i]);
    xfer(255);xfer(255);
    bool ok=(xfer(255)&31)==5;
    unsigned start=cycles();
    while(!xfer(255)) if(cycles()-start>mhz*500000){ok=false;break;}
    deselect();
    return ok && sector(block,chunk) && !memcmp(chunk,bytes,512);
}
