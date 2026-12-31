alignas(4) u8 scenery[96300];
u32 sceneBytes;
int surface;
struct Camera {float x,y,z,yaw,cs,sn;} cam;
int spot,spirit,roomID=-1,focused=-1;
bool loadWorld(){
    auto f=fopen(BASE "rooms.bin","rb");
    bool ok=readAt(f,0,&sceneBytes,4)&&sceneBytes<=sizeof scenery&&readAt(f,4,scenery,sceneBytes);
    if(f)fclose(f);return ok;
}
Vec cameraPoint(float x,float y,float z){
    x-=cam.x;z-=cam.z;return {x*cam.cs-z*cam.sn,cam.y-y,x*cam.sn+z*cam.cs};
}
Vec project(Vec a){
    float iz=1/a.z;return {120+118*a.x*iz,67+118*a.y*iz,4096*iz,a.u*iz*4096,a.v*iz*4096};
}
void raster(Vec a,Vec b,Vec c,u16 color){
    if(a.y>b.y)std::swap(a,b);if(a.y>c.y)std::swap(a,c);if(b.y>c.y)std::swap(b,c);
    int lo=max(0,int(ceilf(a.y))),hi=min(H,int(ceilf(c.y)));
    if(lo>=hi||c.y-a.y<.05f)return;
    float ac=1/(c.y-a.y);
    for(int y=lo;y<hi;y++){
        Vec u=y<b.y?a:b,v=y<b.y?b:c;
        if(v.y-u.y<.001f)continue;
        float s=(y-a.y)*ac,t=(y-u.y)/(v.y-u.y);
        float x0=a.x+(c.x-a.x)*s,x1=u.x+(v.x-u.x)*t;
        float z0=a.z+(c.z-a.z)*s,z1=u.z+(v.z-u.z)*t;
        bool reverse=x1<x0;
        if(reverse){std::swap(x0,x1);std::swap(z0,z1);}
        int x=max(0,int(ceilf(x0))),end=min(W,int(ceilf(x1)));
        if(x>=end)continue;
        float dz=(z1-z0)/(x1-x0),z=z0+(x-x0)*dz;
        if(!surface){
            for(;x<end;x++,z+=dz)if(z>layer[y][x]){layer[y][x]=u16(z);screen[y][x]=color;}
            continue;
        }
        float u0=a.u+(c.u-a.u)*s,u1=u.u+(v.u-u.u)*t,v0=a.v+(c.v-a.v)*s,v1=u.v+(v.v-u.v)*t;
        if(reverse){std::swap(u0,u1);std::swap(v0,v1);}
        float du=(u1-u0)/(x1-x0),dv=(v1-v0)/(x1-x0);
        u0+=(x-x0)*du;v0+=(x-x0)*dv;
        for(;x<end;x++,z+=dz,u0+=du,v0+=dv)if(z>layer[y][x]){
            float inv=1.f/z;
            bool shelves=surface==6;
            int tx=clamp(int(u0*inv),0,shelves?159:47),ty=clamp(int(v0*inv),0,shelves?119:47);
            u16 rgb=backdrop[(surface-1)*2304+ty*(shelves?160:48)+tx];
            if(rgb){layer[y][x]=u16(z);screen[y][x]=rgb;}
        }
    }
}
void clip(Vec a,Vec b,Vec c,u16 color){
    constexpr float nearZ=.12f;
    if(max(a.z,max(b.z,c.z))<nearZ)return;
    Vec pts[4],last=c;int count=0;
    for(auto v:{a,b,c}){
        if((v.z>=nearZ)!=(last.z>=nearZ)){
            float k=(nearZ-last.z)/(v.z-last.z);
            pts[count++]=project({last.x+k*(v.x-last.x),last.y+k*(v.y-last.y),nearZ,
                                  last.u+k*(v.u-last.u),last.v+k*(v.v-last.v)});
        }
        if(v.z>=nearZ)pts[count++]=project(v);
        last=v;
    }
    for(int j=2;j<count;j++)raster(pts[0],pts[j-1],pts[j],color);
}
void renderBar(){
    if(backgroundID!=-2){
        auto f=fopen(BASE "surface.bin","rb");
        if(!readAt(f,0,backdrop,sizeof backdrop))fault=true;
        if(f)fclose(f);backgroundID=-2;
    }
    cached=-1;memset(layer,0,sizeof layer);fill(0,0,W,H,night);
    cam.cs=cosf(cam.yaw);cam.sn=sinf(cam.yaw);
    for(u32 at=0;at+4<=sceneBytes;){
        const auto src=reinterpret_cast<const int16_t*>(scenery+at);
        int n=src[0]&255,m=src[1];surface=src[0]>>8;at+=4;
        int bytes=(surface?8:6)*n;
        if(n<=0||surface<0||surface>6||m<=0||at+bytes+5*m>sceneBytes){fault=true;return;}
        int mask=31;
        for(int i=0;i<n;i++){
            auto v=src+2+i*3;
            Vec a=vertices[i]=cameraPoint(v[0]/1024.f,v[1]/1024.f,v[2]/1024.f);
            if(surface){
                auto uv=scenery+at+6*n+2*i;
                vertices[i].u=uv[0];vertices[i].v=uv[1];
            }
            mask&=(a.z<.12f)|((a.x>a.z*1.03f)<<1)|((a.x< -a.z*1.03f)<<2)|((a.y>a.z*.59f)<<3)|((a.y< -a.z*.59f)<<4);
        }
        at+=bytes;
        if(!mask)for(int j=0;j<m;j++){
            auto f=scenery+at+j*5;
            clip(vertices[f[0]],vertices[f[1]],vertices[f[2]],f[3]<<8|f[4]);
        }
        at=(at+5*m+1)&~1u;
    }
}
const char* place(int i){
    static const char* ru[]={"КРОЛИК","ДВЕРЬ В ТУАЛЕТ","ФАММ СУЛЬ","ЗОЛОТОЙ КЛЮЧ","ПОЛКА","КОШЕЛЕК","ОСКОЛОК БОГИНИ",
      "ЗЕРКАЛО","ВЕРНУТЬСЯ В БАР","ДАЛЬНЯЯ КОМНАТА","ВЫЙТИ В БАР","ГРАММОФОН","КАРТИНА","КАРТИНА","КАРТИНА",
      "СЕРЕБРЯНЫЙ КЛЮЧ","ШКАТУЛКА","ЗАПИСКИ","НАСТЕННОЕ ЗЕРКАЛО","ПРАВАЯ КАРТИНА","ЛЕВАЯ КАРТИНА","ДОСПЕХИ","ДОКУМЕНТЫ"};
    static const char* en[]={"RABBIT","TOILET","FEMME SOULE","GOLD KEY","SHELF","WALLET","GODDESS FRAGMENT",
      "MIRROR","BACK TO BAR","BACK ROOM","EXIT TO BAR","GRAMOPHONE","PAINTING","PAINTING","PAINTING","SILVER KEY",
      "BOX","NOTES","WALL MIRROR","RIGHT PAINTING","LEFT PAINTING","ARMOR","DOCUMENTS"};
    int k=i==29?22:max(0,i-7);return tr(ru[k],en[k]);
}
int soulAt(int i){
    for(int j=0;j<3;j++)if(p.places[j]==i&&p.spirits[j])return j;
    return -1;
}
bool visible(int i){
    if(i<8)return i==p.rabbit&&p.room==(i==5?1:i==6?2:0);
    if(i==10||i==22||i==13){
        int k=i==22?0:i==10?1:2;
        return !p.room&&p.zone==k&&p.round>=3&&!(p.keys&(1<<k))&&(k!=2||p.fragment);
    }
    if(i==14||i==15||i==20)return p.room==1;
    if(i==17||i==21||i==29)return p.room==2;
    return !p.room;
}
void spawnSouls(){
    constexpr int pool[]={11,12,18,23,24,25,26,27,28};
    int rabbit=randomN(6);
    p.rabbit=p.room==1?5:p.room==2?6:rabbit==5?7:rabbit;
    memset(p.spirits,0,3);
    for(int j=0;j<3;j++){
        if(p.room==1){
            for(int i=32;i<35;i++)if(!has(p.found,i)){p.spirits[0]=i+1;p.places[0]=14;break;}
            break;
        }
        int weights[54]={},total=0,unlocked=0,common=0;
        for(int i=4;i<11;i++)unlocked+=bool(p.openDrinks&(1<<i));
        for(int i=0;i<54;i++){
            auto s=soulData[i];
            if((i==11||i==12)||(i>=32&&i<=34)||s[6]>p.zone+1||s[7]>unlocked||
               (s[8]&&!(p.memos&0x8000))||(s[9]>=0&&!has(p.found,s[9]))||(i>=13&&has(p.found,i)))continue;
            if(p.spirits[0]==i+1||p.spirits[1]==i+1)continue;
            total+=weights[i]=s[5];if(i<11)common+=weights[i];
        }
        if(!total)break;
        int roll=!common||common==total?randomN(total):randomN(2)?randomN(common):common+randomN(total-common);
        for(int i=0;i<54;i++)if((roll-=weights[i])<0){p.spirits[j]=i+1;break;}
        int k=randomN(9);
        if(!j&&p.zone==0&&p.wins==1)k=0;
        while(soulAt(pool[k])>=0)k=(k+1)%9;
        p.places[j]=pool[k];
    }
}
Vec location(int i){
    if(i==29)return {6.9f,1.89f,-3.85f};
    if(i==9)return {-.07f,1.59f,-2.14f};
    if(i==11&&soulAt(i)>=0)return {p.zone==1?-.7f:.57f,1.68f,-1.47f};
    return {spots[i][0]*.01f,spots[i][1]*.01f,spots[i][2]*.01f};
}
void focusSpot(int i){
    auto at=location(i);
    float x=at.x,z=at.z;
    float dx=x-(p.room==1?14:p.room==2?5.4f:0),dz=z-(p.room==1?-6.5f:p.room==2?-4.1f:-.15f);
    float distance=p.room==1?1.12f:i==9?1.93f:1.55f;
    cam.yaw=atan2f(dx,dz);cam.x=x-distance*sinf(cam.yaw);cam.z=z-distance*cosf(cam.yaw);
    if(!p.room&&fabsf(cam.x)<2.1f)cam.z=max(cam.z,-.97f);
    cam.yaw=atan2f(x-cam.x,z-cam.z);
    cam.y=at.y;focused=spot=i;
}
void explore(int room,bool spawn){
    enter(Explore);voice={};p.room=room;p.active=1;
    if(spawn)spawnSouls();
    if(room!=roomID||spawn){
        focusSpot(room==1?14:room==2?21:9);
        if(room==1)cam={13.62f,-4.34f,-6.52f,1.12f};
        if(room==2)cam={4.63f,1.29f,-4.66f,1.26f};
        if(room)focused=-1;
        roomID=room;
    }
    savePoint();
}
void absorb(int id){
    auto s=soulData[id];mark(p.found,id);p.coins+=s[4];p.maxBonus+=s[10];p.handBonus+=s[11];p.freeChanges+=s[12];
    if(s[13]>=0)p.openDrinks|=1<<s[13];
    for(int j=0;j<10;j++)if(s[14]&(1<<j))p.rank[j]=max(int(p.rank[j]),int(s[15]));
    p.nextFree+=s[16];p.nextMax+=s[17];p.nextReq-=s[18];p.nextCards+=s[19];
    if(s[20]>=0)p.boost|=1<<s[20];p.coinMult=max(int(p.coinMult),int(s[21]));
    effect(Snd::soul_gain);
}
void interact(){
    if(spot<0)return;
    int j=soulAt(spot);
    if(j>=0){spirit=j;enter(Soul);return;}
    if(spot<8){p.coins+=50;p.rabbit=255;run(CS_Search_Rabbit,Explore);return;}
    switch(spot){
    case 8:p.memos|=8;run(CS_Search_DoorToToilet,Explore);break;
    case 9:run(CS_Serach_ConfirmFinishSearch,Explore);break;
    case 10:case 22:case 13:{
        int key=spot==22?0:spot==10?1:2;
        p.keys|=1<<key;p.everKeys|=p.keys;p.memos|=1<<11;trophy(29+key);if(key<2)absorb(12-key);
        if(key==2)p.openDrinks|=1<<11;
        run(key==0?CS_Search_GetKey_Silver:key==1?CS_Search_GetKey_Gold:CS_Search_KeyItem_GoddessFragment,Explore);break;
    }
    case 15:run(CS_Search_DoorToBar,Deal);break;
    case 16:run(CS_Search_FamRoomDoor,Explore);break;
    case 17:run(CS_Search_FamRoomExit,Explore);break;
    case 18:p.atmosphere=(p.atmosphere+1)%5;flash(SYS_05BTN_CHO_99_LEVEL1+p.atmosphere);savePoint();break;
    case 19:case 20:case 21:
        if(p.paintings<21-spot){flash(SYS_05BTN_MNU_050);break;}
        run(spot==21?CS_Search_Painting_FamRoom:spot==20?CS_Search_Painting_Toilet:CS_Search_Painting_Bar,Explore);break;
    case 24:book(Journal,Explore);break;
    case 29:run(CS_Search_FamRoomDocuments,Explore);break;
    default:{
        constexpr int note[]={7,5,0,10,0,0,0,0,0,0,0,0,6,0,1,8,4,9};
        menu=note[spot-11];p.memos|=1u<<menu;savePoint();int page=menu;
        book(Journal,Explore);menu=page;break;
    }
    }
}
void move(unsigned keys,unsigned tap,float dt,bool ok){
    if(ok){interact();return;}
    if(tap&Map){enter(Travel);return;}
    if(tap&(PrevWeapon|Action)){
        int i=max(0,spot);do{i=(i+(tap&Action?1:29))%30;}while(!visible(i));
        focusSpot(i);return;
    }
    if(keys&(Right|Left|Gas|Brake))focused=-1;
    cam.yaw+=(int(bool(keys&Right))-int(bool(keys&Left)))*dt*(1+.5f*p.opt.sensitivity)*(p.opt.invert?-1:1);
    float d=(int(bool(keys&Gas))-int(bool(keys&Brake)))*dt*2;
    if(d){
        cam.x=clamp(cam.x+d*sinf(cam.yaw),p.room==1?13.2f:p.room==2?3.5f:-5.2f,p.room==1?14.8f:p.room==2?7.4f:4.15f);
        cam.z=clamp(cam.z+d*cosf(cam.yaw),p.room==1?-6.95f:p.room==2?-5.1f:(fabsf(cam.x)<2.1f?-1.f:-4.3f),p.room==1?-5.25f:p.room==2?-3.2f:1.28f);
        cam.y=p.room==1?-4.1f:1.59f;
    }
}
// A camera-facing cutout in world units. Test each opaque texel against the
// counter, glassware and furniture while layer still holds inverse depth.
void hostess(){
    if(p.room||p.overkill)return;
    auto pos=location(9);
    auto feet=cameraPoint(pos.x,0,pos.z);
    if(feet.z<.25f)return;
    auto foot=project(feet);
    int h=int((2.46f+.012f*sinf(age*3))*118/feet.z),w=h*84/196;
    int left=int(foot.x)-w/2,top=int(foot.y)-h;
    if(w<1||left>=W||left+w<=0||top>=H||top+h<=0)return;
    auto a=stage[Stage::Host];
    int frame=int(age*2)%9==8;
    int base=a.start+frame*84*196*2,block=-1;
    for(int y=max(0,top);y<min(H,top+h);y++){
        int sy=(y-top)*196/h;
        if(sy/48!=block){
            block=sy/48;int count=min(48,196-48*block);
            if(!readAt(baseArt,base+block*48*168,scratch,count*168)){fault=true;return;}
        }
        for(int x=max(0,left);x<min(W,left+w);x++){
            if(layer[y][x]>=foot.z)continue;
            u16 c=scratch[sy%48*84+(x-left)*84/w];
            if(c){screen[y][x]=c;layer[y][x]=u16(foot.z);}
        }
    }
}
void worldSprite(int id,int x,int y,float z,float height){
    auto a=art[id];
    if(a.w*a.h>4100||!readAt(gallery,a.start,scratch,a.w*a.h*2)){fault=true;return;}
    int h=clamp(int(118*height/z),12,66),w=h*a.w/a.h;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int px=x-w/2+i,py=y-h/2+j;
        if(unsigned(px)>=W||unsigned(py)>=H)continue;
        auto c=scratch[(j*a.h/h)*a.w+i*a.w/w];
        if(c)screen[py][px]=c;
    }
}
void paintWorld(){
    renderBar();hostess();float best=50;spot=-1;
    int aimX=0,aimY=0;
    if(!p.room)for(int side:{-1,1}){
        auto v=cameraPoint(side<0?-.68f:1.02f,1.35f,side<0?-1.28f:-1.48f);
        if(v.z<.3f)continue;
        auto a=project(v);
        int x=int(a.x),y=int(a.y);
        if(unsigned(x)<W&&unsigned(y)<H&&layer[y][x]<a.z*1.1f)
            prop(Stage::Flame,x,y,int(timeNow*24)+side+1);
    }
    for(int j=0;j<30;j++)if(visible(j)){
        auto s=location(j);Vec v=cameraPoint(s.x,s.y,s.z);
        if(v.z<.2f||v.z>6)continue;
        auto a=project(v);int x=int(a.x),y=int(a.y);
        if(x<0||x>=W||y<0||y>=H)continue;
        int k=soulAt(j);
        if(j!=9&&j!=focused&&layer[y][x]>a.z*1.35f)continue;
        if(k>=0){
            int gy=y+int(3*sinf(age*3+k));
            for(int n=0;n<6;n++){
                float t=age*2+n*1.05f;
                fill(x+int(13*cosf(t)),gy+int(16*sinf(t)),1,2,n%2?mint:bright);
            }
            worldSprite(ghostFrames[p.spirits[k]-1][int(age*8)%8]-1,x,gy,v.z,.51f);
        }
        else if(j==22||j==10||j==13)prop(Stage::Silver+(j==22?0:j==10?1:2),x,y);
        else if(j<8)worldSprite(Img::doll,x,y,v.z,.53f);
        else if(j>=19&&j<=21){
            int w=clamp(int(91/v.z),12,95),h=w*5/7;
            auto image=backdrop+8*3840+(21-j)*560;
            border(x-w/2-2,y-h/2-2,w+4,h+4,wine);
            for(int iy=0;iy<h;iy++)for(int ix=0;ix<w;ix++){
                int px=x-w/2+ix,py=y-h/2+iy;
                if(unsigned(px)<W&&unsigned(py)<H)screen[py][px]=image[(iy*20/h)*28+ix*28/w];
            }
        }
        float dist=j==focused?-1.f:abs(x-120)+abs(y-67)*.55f;
        if(dist<best&&v.z<3.8f){spot=j;best=dist;aimX=x;aimY=y;}
        if(j!=9&&j!=10&&j!=13&&j!=22&&j>=8&&k<0&&dist<75)fill(x-1,y-1,3,3,rose);
    }
    money(34,11);shade(174,4,64,13);text(178,7,"LV");num(195,7,p.zone+1);text(205,7,"/");num(216,7,min(challenge()?99:3,p.round+1));
    if(messageTime>0){
        int rows=min(4,wrap(word(notice),0,0));
        int y=H-rows*10-4;
        shade(0,y-3,W,H);shade(0,y-3,W,H);
        wrap(word(notice),y,rows);
        return;
    }
    if(spot>=0){
        int j=soulAt(spot);
        if(spot!=9){text(aimX-21,aimY-3,">",bright);text(aimX+16,aimY-3,"<",bright);}
        shade(22,108,196,13);shade(22,108,196,13);
        label(j<0?place(spot):word(soulData[p.spirits[j]-1][0]),111,120,31,j<0?bright:mint);
    }
    shade(0,122,W,13);center(125,tr("Q/E ЦЕЛЬ   TAB КАРТА   ENTER ОСМОТР","Q/E FOCUS   TAB MAP   ENTER LOOK"));
}
