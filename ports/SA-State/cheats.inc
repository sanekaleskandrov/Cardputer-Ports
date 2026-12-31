bool noPolice,invulnerable,endless,superJump,superPunch,handling,nitro,typing;
float clockRate=1,gameRate=1;
char code[25];int typed;
void resetCheats(){
    noPolice=invulnerable=endless=superJump=superPunch=handling=nitro=typing=false;
    typed=0;clockRate=gameRate=1;forcedWeather=-1;
}
void spawnCheat(int id){
    if(room>=0||(stage!=FREE&&stage!=HOME&&stage!=SWEET&&stage!=RYDER)){
        notice("MISSION VEHICLE IN USE");return;
    }
    if(specialSpawn(id))return;
    for(float d:{4.f,3.f,-4.f,-3.f,1.f}){
        float x=px+d*sinf(yaw),y=py+d*cosf(yaw),z=ground(x,y);
        if(fabsf(z-pz)<1.5f){
            driving=false;speed=0;park(id,x,y,z,yaw);
            return;
        }
    }
    notice("NO ROOM");
}
bool letterKey(int k){
    if(!loaded||paused||menuPage||movie||passage.time||fault)return false;
    static constexpr char keys[]=" 1234567890   " " QWERTYUIOP   " "  ASDFGHJKL   " "   ZXCVBNM    ";
    if(k==41||k==0||k==13||k==14){
        bool consume=typing;
        typing=k==41&&!typing;typed=0;code[0]=0;
        if(consume)msgTime=0;
        return consume||typing;
    }
    if(unsigned(k)>=56||keys[k]==' ')return typing;
    if(typed==24){memmove(code,code+1,23);typed--;}
    code[typed++]=keys[k];code[typed]=0;
    auto is=[](const char* s){int n=strlen(s);return typed>=n&&!memcmp(code+typed-n,s,n);};
    bool on=true;
    int model=0;
    if(is("HESOYAM")){health=armor=100;money=min(money,99749999)+250000;vehicleHP=maxVehicleHP;panelDamage(0);}
    else if(is("AFZLLQLL")||is("PLEASANTLYWARM"))forcedWeather=1;
    else if(is("ICIKPYH")||is("TOODAMNHOT"))forcedWeather=0;
    else if(is("ALNSFMZO")||is("DULLDULLDAY"))forcedWeather=4;
    else if(is("AUIFRVQS")||is("STAYINANDWATCHTV"))forcedWeather=8;
    else if(is("CFVFGMJ")||is("CANTSEEWHEREIMGOING"))forcedWeather=9;
    else if(is("CWJXUOC")||is("SANDINMYEARS"))forcedWeather=19;
    else if(is("ASNAEB")||is("TURNDOWNTHEHEAT"))stars=0;
    else if(is("OSRBLHH")||is("TURNUPTHEHEAT"))crime(2);
    else if(is("LJSPQK")||is("BRINGITON"))crime(6);
    else if(is("AEZAKMI")){on=noPolice=!noPolice;if(on)stars=0;}
    else if(is("BAGUVIX"))on=invulnerable=!invulnerable;
    else if(is("WANRLTW")||is("FULLCLIP"))on=endless=!endless;
    else if(is("LFGMHAL")||is("KANGAROO"))on=superJump=!superJump;
    else if(is("IAVENJQ")||is("STINGLIKEABEE"))on=superPunch=!superPunch;
    else if(is("PGGOMOY")||is("STICKLIKEGLUE"))on=handling=!handling;
    else if(is("COXEFGU")||is("SPEEDFREAK"))on=nitro=!nitro;
    else if(is("YSOHNUL")){on=clockRate==1;clockRate=on?10:1;}
    else if(is("PPGWJHT")||is("SPEEDITUP"))gameRate=min(2.f,gameRate*2);
    else if(is("LIYOAAY")||is("SLOWITDOWN"))gameRate=max(.25f,gameRate*.5f);
    else if(is("LXGIWYL")){giveGun(357,20);giveGun(355,150);giveGun(352,150);giveGun(349,25);giveGun(346,100);}
    else if(is("KJKSZPJ")||is("PROFESSIONALSKIT")){giveGun(358,25);giveGun(356,150);giveGun(372,150);giveGun(350,25);giveGun(348,40);}
    else if(is("UZUMYMW")){giveGun(356,150);giveGun(353,150);giveGun(351,30);giveGun(347,100);}
    else if(is("AIWPRTON"))model=432;
    else if(is("JQNTDMH"))model=505;
    else if(is("PDNEJOH"))model=502;
    else if(is("VPJTQWV"))model=503;
    else if(is("AQTBCODX")||is("WHERESTHEFUNERAL"))model=442;
    else if(is("KRIJEBR")||is("CELEBRITYSTATUS"))model=409;
    else if(is("UBHYZHQ")||is("TRUEGRIME"))model=408;
    else if(is("RZHSUEW"))model=457;
    else if(is("AKJJYGLC")||is("FOURWHEELFUN"))model=471;
    else if(is("EEGCYXT")||is("ITSALLBULL"))model=486;
    else if(is("AGBDLCID")||is("MONSTERMASH"))model=556;
    else if(is("CQZIJMB")||is("OLDSPEEDDEMON"))model=504;
    else if(is("JUMPJET"))model=520;
    else if(is("OHDUDE"))model=425;
    else if(is("URKQSRK")||is("FLYINGTOSTUNT"))model=513;
    else if(is("KGGGDKP"))model=539;
    else if(typing&&typed==6&&!memcmp(code,"CAR",3)&&code[3]>='4'&&code[3]<='6'&&
            code[4]>='0'&&code[4]<='9'&&code[5]>='0'&&code[5]<='9'){
        model=(code[3]-'0')*100+(code[4]-'0')*10+code[5]-'0';
        if(model>611)return true;
    }
    else return typing;
    typing=false;typed=0;ding=.16f;
    notice(on?"CHEAT ACTIVATED":"CHEAT DEACTIVATED");
    if(model)spawnCheat(model);
    return true;
}
