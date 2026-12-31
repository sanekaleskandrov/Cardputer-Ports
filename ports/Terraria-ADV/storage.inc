// Only rewrite a sector whose preallocated file, slot and page tag all match.
bool writePage(FILE* f,int slot,int i,const void* raw){
    if(!f||unsigned(slot)>=3||unsigned(i)>=22532)return false;
    auto& s=*reinterpret_cast<Stream*>(f);
    if(s.a->size!=22532u*512)return false;
    auto c=cluster(s,i/spc);if(!clusterOK(c))return false;
    auto block=lba(c)+i%spc;
    auto data=static_cast<const uint8_t*>(raw);
    feed();cached=0;
    if(!sector(block,chunk)||memcmp(chunk,"TER1",4)||le16(chunk+4)!=slot||
       le16(chunk+6)!=i||memcmp(chunk,data,8))return false;
    if(cmd(24,block)){deselect();return false;}
    xfer(255);xfer(254);
    for(int j=0;j<512;j++)xfer(data[j]);
    xfer(255);xfer(255);bool ok=(xfer(255)&31)==5;
    unsigned start=cycles();
    while(!xfer(255))if(cycles()-start>mhz*500000){ok=false;break;}
    deselect();
    return ok&&sector(block,chunk)&&!memcmp(data,chunk,512);
}
