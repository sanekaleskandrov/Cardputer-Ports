// The scene and mission players use the same packed, antialiased GXT captions.
void subtitles(const u8* mask){
    if(!options[0])return;
    for(int pass=0;pass<2;pass++)for(int k=0;k<240*42;k++){
        int a=mask[k>>1]>>(k&1?0:4)&15;
        if(a<2)continue;
        int x=k%240,y=91+k/240;
        if(!pass){if(a>=5)box(x-1,y-1,3,3,0);}
        else screen[y][x]=swap(blend(swap(screen[y][x]),0xffff,min(32,a*2+2)));
    }
}
struct Speech {u32 id,offset,count,left;} line;
int talking=-1;
unsigned spoken;
FILE *voices;
u8 words[5120];
void startLine(int i){
    talking=-1;spoken=0;
    if(unsigned(i)>=512)return;
    if(!readAt(voices,i*sizeof line,&line,sizeof line)||!line.id||line.offset>64000000||line.count>640000||!line.count||
       !readAt(voices,line.offset+options[3]*5120,words,sizeof words)){notice("SPEECH.BIN");return;}
    talking=i;
}
void say(unsigned event){
    // Called between simulation and rendering, after the indoor path scratch.
    auto index=reinterpret_cast<Speech*>(depth);
    if(!readAt(voices,0,index,8192)){fault="SPEECH INDEX";return;}
    for(int i=0;i<512&&index[i].id;i++)if(index[i].id==event){startLine(i);return;}
}
void conversation(Stage before){
    if(before==stage)return;
    switch(stage){
    case BIKES:say(20014);break;
    case UNDERPASS:say(20017);break;
    case GROVE:say(20022);break;
    case RYDER:say(20072);break;
    case PICADOR:say(20200);break;
    case BARBER:say(20211);break;
    case PIZZA:say(20221);break;
    case MEAL:say(20222);break;
    case BACK:say(20226);break;
    case SWEET:say(20246);break;
    case GREENWOOD:say(37400);break;
    case TAG1:say(37416);break;
    case EAST:say(37417);break;
    case TAG3:say(37420);break;
    case TAG4:say(37423);break;
    case RETURN:say(37430);break;
    case HOOD:if(before==RETURN)say(37435);break;
    case BDUP:say(37494);break;
    case DEALER:say(37472);break;
    case DEN:if(before==DEALER)say(37476);break;
    case CLEAR_DEN:say(37487);break;
    case HOMEWARD:say(37448);break;
    case DRIVE_THRU:if(before==HOMEWARD)say(37454);break;
    case ORDER:say(37600);break;
    case TAIL:say(37613);break;
    case DROP_CREW:say(37651);break;
    case DROP_SMOKE:say(37668);break;
    case NINES:if(before==DROP_SMOKE)say(37677);break;
    case RANGE1:say(37811);break;
    case RANGE3:say(37829);break;
    case RANGE5:say(37831);break;
    case TANK:say(37835);break;
    case LEAVE_RANGE:say(37850);break;
    case SMOKE_HOME:say(37864);break;
    case BINCO:say(37871);break;
    default:break;
    }
}
