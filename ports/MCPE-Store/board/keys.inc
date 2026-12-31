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
            down|=bit;tapped|=bit;
        }else down&=~bit;
    }
    keyReg(2,1);
    return boundKeys(down|tapped);
}
