// Standalone check against the loader's actual shelf.h.
#include "shelf.h"
#include <cstdio>
int main(){
    deck::Shelf s;
    auto fp=fopen("SIDEFX.bin","rb");
    if(!fp)return 1;
    uint8_t header[64];if(fread(header,1,64,fp)!=64)return 2;
    fseek(fp,0,SEEK_END);
    if(!s.add("SIDEFX.bin",header,ftell(fp)))return 3;
    fclose(fp);puts(s.apps[0].title());
}
