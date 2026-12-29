unsigned input(){
    static uint64_t down=0;
    uint64_t tapped=0;
    unsigned taps=0;
    for(int i=0;i<12;i++){
        uint8_t a=4,v=0;
        if(!readKey(v)){down=0;break;}
        int n=(v&127)-1;if(n<0)break;
        if(n/10>=7||n%10>=8)continue;
        int x=2*(n/10)+(n%10>=4),y=(n%10)%4;
        uint64_t bit=1ULL<<(14*y+x);
        if(v&128){
            if(!(14*y+x==18&&(down&1))&&typeKey(14*y+x))continue;
            if(14*y+x==16&&!(down&bit))taps|=taps?WPair:WTap;
            down|=bit;tapped|=bit;
        }else down&=~bit;
    }
    uint8_t clear[]={2,1};keyReg(2,1);
    auto key=[&](int n){return ((down|tapped)>>n)&1;};
    unsigned keys=taps;
    if(key(16)||key(39))keys|=Gas;
    if(key(31)||key(53))keys|=Brake;
    if(key(30)||key(52))keys|=Left;
    if(key(32)||key(54))keys|=Right;
    if(key(55))keys|=Hand;
    if(key(41))keys|=Start;
    if(key(0)||key(13))keys|=Pause;
    if(key(14))keys|=Map;
    if(key(18))keys|=Reset;
    if(key(17))keys|=Action;
    if(key(19))keys|=TimeKey;
    if(key(33))keys|=Use;
    if(key(15))keys|=PrevWeapon;
    if(key(34))keys|=NextWeapon;
    if(key(24))keys|=SaveGame;
    if(key(45))keys|=Collect;
    if(key(35))keys|=Horn;
    if(key(20))keys|=Job;
    if(key(36))keys|=Jump;
    if(key(37))keys|=Reload;
    if(key(47))keys|=Duck;
    if(key(46))keys|=Kick;
    if(key(22))keys|=DoorKey;
    if(key(48))keys|=CameraKey;
    if(key(49))keys|=AimKey;
#ifdef VC_RAM
    if(key(25))keys|=LookLeft;
    if(key(26))keys|=LookRight;
#endif
    return keys;
}