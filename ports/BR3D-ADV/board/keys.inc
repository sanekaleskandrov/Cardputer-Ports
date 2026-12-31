unsigned input(){
    static uint64_t down=0;
    uint64_t tapped=0;
    for(int i=0;i<12;i++){
        uint8_t v=0;
        if(!readKey(v)){down=0;break;}
        int n=(v&127)-1;if(n<0)break;
        if(n/10>=7||n%10>=8)continue;
        int x=2*(n/10)+(n%10>=4),y=(n%10)%4;
        uint64_t bit=1ULL<<(14*y+x);
        if(v&128){
            if(!(14*y+x==18&&(down&1))&&typeKey(14*y+x))continue;
            down|=bit;tapped|=bit;
        }else down&=~bit;
    }
    keyReg(2,1);
    auto key=[&](int n){return ((down|tapped)>>n)&1;};
    unsigned keys=boundKeys(down|tapped);
    if(key(39))keys|=Gas;
    if(key(53))keys|=Brake;
    if(key(52))keys|=Left;
    if(key(54))keys|=Right;
    if(key(55))keys|=Hand;
    if(key(0)||key(13))keys|=Pause;
    if(key(14))keys|=Map;
    if(key(0)&&key(18))keys|=Reset;
    return keys;
}
