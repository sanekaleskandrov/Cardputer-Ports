#include "shelf.h"
#include <cstdio>
int main(){
    deck::Shelf s;
    auto f=fopen("PUKEY.bin","rb");
    if(!f)return 1;
    uint8_t h[64];
    if(fread(h,1,sizeof h,f)!=sizeof h||fseek(f,0,SEEK_END))return 2;
    if(!s.add("PUKEY.bin",h,ftell(f)))return 3;
    fclose(f);puts(s.apps[0].title());
}
