constexpr u16 pane=0x18e9,slotBlue=0x3212,rim=0x74de;
u16 dark(u16 c,int l){
    if(l>=32)return c;
    u32 a=flip(c);a=(a|a<<16)&0x07e0f81f;
    a=(a*l>>5)&0x07e0f81f;
    return flip(u16(a|(a>>16)));
}
void loadPic(int id,u16* ptr){
    auto a=pics[id];if(!readAt(art,2*a.off,ptr,a.w*a.h*2))fault=true;
}
void pic(int id,int x,int y,bool mirror=false,int light=32){
    auto a=pics[id];int w=a.w,h=a.h;
    if(x>=W||y>=H||x+w<=0||y+h<=0)return;
    const u16* pal=nullptr;const u8* ids=nullptr;const u16* data=overlay;
    if(id<logoPic){
        pal=sprites+a.off+1;ids=reinterpret_cast<const u8*>(pal+pal[-1]);
    }else if(id>=bossPics&&((id-bossPics)/4==7||(id-bossPics)/4>=8)){
        if(alternate!=id){loadPic(id,secondary);alternate=id;}
        data=secondary;
    }else if(cached!=id){loadPic(id,overlay);cached=id;}
    for(int j=max(0,-y);j<min(h,H-y);j++){
        for(int i=max(0,-x);i<min(w,W-x);i++){
            int idx=j*w+(mirror?w-i-1:i);
            u16 color=pal?pal[(ids[idx>>1]>>((idx&1)*4))&15]:data[idx];if(color)screen[y+j][x+i]=dark(color,light);
        }
    }
}
void bookIcon(int key,int x,int y,int scale=1){
    const auto& a=definition(key);
    for(int j=0;j<12;j++)for(int i=0;i<12;i++){
        u16 c=a.image[j*12+i];if(c)fill(x+(i-6)*scale,y+(j-6)*scale,scale,scale,flip(c));
    }
}
void icon(int id,int x,int y){
    if(id>=ItemCount)bookIcon(sourceID(id),x,y);
    else if(id)pic(id,x-pics[id].w/2,y-pics[id].h/2);
}
void shadow(int x,int y,const char* msg,u16 color=white){
    text(x+1,y+1,msg,ink);text(x,y,msg,color);
}
void title(int y,const char* msg,u16 color=white){shadow(120-strlen(msg)*3,y,msg,color);}
void panel(int x,int y,int w,int h){
    fill(x,y,w,h,pane);border(x,y,w,h,rim);border(x+1,y+1,w-2,h-2,blue);
}
void cell(int x,int y,int size,int id,bool select,bool bright=true){
    fill(x+1,y+1,size-2,size-2,select?0x4ab6:bright?slotBlue:pane);
    border(x,y,size,size,select?yellow:bright?rim:0x39cd);
    icon(id,x+size/2,y+size/2);
}
int camX,camY;
int px(float x){return int(x*8)-camX;}
int py(float y){return int(y*8)-camY;}
void backdrop(int z,int x,float hour){
    if(z!=scenery){
        scenery=z;
        for(int i=0;i<2;i++){
            if(!readAt(art,2*pics[backPics+2*z+i].off,&bg[i],sizeof(Landscape)))fault=true;
            pump();
        }
    }
    bool cave=z>=Cavern&&z<=Underworld;
    int l=cave?14:clamp(int(7+min(hour-4,20-hour)*11),6,32);
    for(int j=0;j<H;j++){
        int c=cave?(z==Underworld?0x7803:0x18c6):((7+j/9)<<11)|((32+j/5)<<5)|31;
        fill(0,j,W,1,flip(dark(flip(c),l)));
    }
    if(!cave){
        if(l<15)for(int i=0;i<48;i++)fill(hash32(31*i)%240,hash32(i)%77,1,1,paper);
        int u=hour>=4.5f&&hour<19.5f?int((hour-4.5f)*16):int((hour+(hour<5?4.5f:-19.5f))*26);
        pic(l>14?sunPic:moonPic,u-12,9+(u-120)*(u-120)/280);
        for(int i=0;i<5;i++)pic(cloudPics+i%4,wrap(i*93-x/14-int(anim*2),320)-44,12+i*9,false,l);
    }
    for(int k=0;k<2;k++){
        int top=cave?0:(k?65:46),shift=wrap(x/(k?4:9),208);
        for(int j=top;j<H;j++){
            int yy=cave?j%72:min(j-top,71);
            for(int i=0;i<W;i++){
                u16 c=bg[k].pal[bg[k].pixels[yy*208+(i+shift)%208]];if(c)screen[j][i]=dark(c,l);
            }
        }
    }
}
constexpr int VCols=36,VRows=25;
u8 cells[VRows][VCols],lightMap[VRows][VCols];
void lightField(int x0,int y0){
    int sun=night()?10:32;
    for(int j=0;j<VRows;j++)for(int i=0;i<VCols;i++){
        int x=x0+i,y=y0+j,c=raw(x,y),t=c&63;
        cells[j][i]=c;
        int l=y<338&&!(c&192)?sun:s.owl>0?18:6;
        if(t==Torch||t==Camp||t==Lava||t==Star)l=32;
        if(s.spelunker>0&&((t>=Copper&&t<=Gold)||t==Chest||t==Life||t==Hellstone))l=32;
        if(t==Hellstone||y>=1030)l=max(l,17);
        if(x==tx()&&y==ty()-1)l=held()==Torches?32:max(l,21);
        lightMap[j][i]=l;
    }
    for(int a:{1,-1})for(int y=a==1?1:VRows-2;y>=0&&y<VRows;y+=a)
        for(int x=a==1?1:VCols-2;x>=0&&x<VCols;x+=a){
            int cost=solid(cells[y][x]&63)?7:3;
            auto& v=lightMap[y][x];v=max(int(v),max(lightMap[y-a][x],lightMap[y][x-a])-cost);
        }
}
void terrain(){
    int x0=camX/8-3,y0=camY/8-6;
    lightField(x0,y0);
    for(int layer=0;layer<2;layer++)for(int j=1;j<VRows-1;j++)for(int i=1;i<VCols-1;i++){
        int ax=x0+i,ay=y0+j,x=ax*8-camX,y=ay*8-camY;
        int c=cells[j][i],t=c&63,wall=c>>6,l=lightMap[j][i];
        u32 seed=hash32(ax+ay*MW);
        if(!layer){
            if(y<-8||x<-8||x>=W||y>=H)continue;
            if(wall){
                int id=wall==1?Dirt:wall==2?Timber:Brick;
                pic(blockPics+(id-1)*9+seed%3,x,y,false,l/2);
            }
            if(solid(t)){
                int f=seed%3;
                if(!solid(cells[j-1][i]&63))f+=3;
                else if(!solid(cells[j][i-1]&63))f=6;
                else if(!solid(cells[j][i+1]&63))f=7;
                else if(!solid(cells[j+1][i]&63))f=8;
                if(t==Grass||t==Purple||t==Jungle||t==Mushroom)pic(blockPics+seed%3,x,y,false,l);
                int ore=advancedOre(ax,ay,t);
                if(ore){
                    pic(blockPics+(Iron-1)*9+f,x,y,false,l);
                    u16 tint=ore==364?0x03df:ore==365?mint:ore==366?scarlet:0x9fe5;
                    fill(x+1,y+1,3,2,tint);fill(x+4,y+4,3,3,tint);
                }else pic(blockPics+(t-1)*9+f,x,y,false,l);
                if(t==CorruptGlass)if(auto a=objectAt(ax,ay))bookIcon(a->item,x+4,y+4);
                if(t==Jungle&&bulb(ax,ay)){pic(plants+6,x,y-6);fill(x+1,y-6,6,5,0xf972);fill(x+3,y-7,2,4,0xfdb8);}
            }else if(liquid(t)){
                int top=liquid(cells[j-1][i]&63)?0:2;
                fill(x,y+top,8,8-top,flip(dark(flip(t==Water?0x229c:t==Honey?0xe481:0xf9a0),l)));
                if(top)fill(x,y+1,8,1,t==Water?sky:gold);
                if((seed+int(anim*4))%11==0)fill(x+2,y+4,3,1,t==Water?rim:yellow);
            }
            continue;
        }
        if(!t||solid(t)||liquid(t))continue;
        int id=-1;
        switch(t){
        case Drop:if(auto a=objectAt(ax,ay))bookIcon(a->item,x+4,y+2);break;
        case Leaves:case Trunk:
            pic(bark+seed%3,x-1,y-1,false,l);
            if(t==Leaves){
                int z=biome(ax,ay);
                pic(tops+(z==Frost?2:z==Corruption?1:z==JungleZone?4:0),x-15,y-28,false,l);
            }else if(seed%8==0)pic(branches+(seed&16?1:0),x+(seed&16?4:-15),y-13,false,l);
            break;
        case Plant:case Sapling:id=plants+seed%6;break;
        case Flower:id=plants+6+seed%2;break;case Shroom:id=plants+8;break;
        case Chest:id=chestPic;x+=4;break;case Pot:id=potPic;break;case Life:id=heartPic;break;
        case Torch:id=torchPic;break;case Bench:id=benchPic;break;case Anvil:id=anvilPic;break;
        case HellForge:bookIcon(221,x+4,y+2);break;
        case Furnace:id=furnacePic;break;case Platform:id=platformPic;break;case Door:id=doorPic;break;
        case OpenDoor:fill(x,y-16,2,24,0x71e6);break;case Bed:id=bedPic;break;
        case Table:id=tablePic;break;case Chair:id=chairPic;break;case Camp:id=campPic;break;
        case Altar:id=altarPic;break;case Orb:id=orbPic;break;case Bottle:id=Bottles;break;
        case Grave:id=gravePic;break;case Star:id=Stars;break;case Crystal:id=crystalPic;break;
        case Web:id=webPic;break;case Cactus:id=cactusPic;break;case Spike:id=Arrows;break;
        case Rope:case Vine:
            fill(x+3,y,2,8,t==Rope?0xaac7:0x3c24);fill(x+2,y+3,4,2,t==Rope?paper:mint);break;
        }
        if(id>=0)pic(id,x+4-pics[id].w/2,y+8-pics[id].h,false,l);
    }
}
void drawMob(Mob& m){
    int x=px(m.x),y=py(m.y),k=m.type;
    int id=mobPics+k*2+(int(anim*6)&1);
    if(major(m)){
        int frame=(int(anim*4)&1)+(m.hp*2<m.life?2:0);
        id=bossArt(k)+frame;
        if(k==5){
            fill(x-19,0,9,H,0x91e8);
            pic(bossPics+36+frame,x-24,y-73);pic(bossPics+36+frame,x-24,y+10);
        }
        if(k==2)for(int i=7;i>0;i--)pic(mobPics+(i==7?30:28),x-i*int(m.vx*.84f)-8,y-18-i*int(m.vy*.84f));
        if(k==4)for(int d:{-1,1})pic(bossPics+32+frame,x+35*d-13,y-17,d<0);
        if(k==8)for(int i=1;i<=9;i++)pic(latePics+88+frame,x-7-i*int(m.vx*.83f),y-17-i*int(m.vy*.83f));
        if(k==9)for(int d:{-1,1})for(int a:{-1,1})pic(latePics+92+frame,x+32*d-7,y+16*a-18,d<0);
        if(k==11)pic(latePics+84+frame,x-17,y-(frame>=2?62:46));
        if(k==17){
            for(int d:{-1,1})if(m.hp>(d==1?120000:95000))pic(latePics+76+frame,x+42*d-14,y-7+int(anim*4)%6,d<0);
            if(m.hp<=50000)pic(latePics+80+frame,x-12,y+15);
            if(m.phase%6==5)border(x-9,y-27,19,15,scarlet);
        }
    }
    int h=pics[id].h,w=pics[id].w;
    if(major(m)&&k!=0)y+=h/2-9;
    pic(id,x-w/2,y-h,m.x<p.x,m.hit>0?18:32);
    if(!major(m)&&m.hp<m.life){
        fill(x-8,y-h-3,16,2,scarlet);fill(x-8,y-h-3,16*m.hp/m.life,2,mint);
    }
}
void hotbar(int y){
    for(int i=0;i<10;i++)cell(3+i*16,y,15,s.bar[i],s.slot==i);
}
void drawGear(int j,int key,int frame,int x,int y){
    static int loaded[3];
    static u16 layers[16][26][18];
    constexpr int start[]={0,1,4},count[]={1,3,12};
    int layer=start[j];
    if(loaded[j]!=key){
        const auto& a=definition(key);
        if(!a.gear||a.part!=j+1)return;
        int base=notesBase()+LastItem*512+696*1024;
        if(!readAt(library,base+(a.gear-1)*936,layers[layer],936*count[j])){fault=true;return;}
        loaded[j]=key;
    }
    layer+=j==0?0:j==1?max(0,frame-9):frame;
    for(int v=0;v<26;v++)for(int u=0;u<18;u++){
        u16 c=layers[layer][v][p.face<0?17-u:u];
        if(c&&unsigned(y+v)<H&&unsigned(x+u)<W)screen[y+v][x+u]=c;
    }
}
void scene(){
    camX=clamp(int(p.x*8)-120,0,MW*8-W);camY=clamp(int(p.y*8)-87,0,MH*8-H);
    backdrop(zone(),camX,s.time);terrain();
    int tool=sourceID(held());
    if(tool==509||tool==510||tool==530||wireClock>0)for(auto w:s.wires)if(w.x){
        int x=px(w.x),y=py(w.y);u16 color=wireClock>0?yellow:scarlet;
        fill(x+3,y+3,3,3,color);
        if(wireAt(w.x+1,w.y)>=0)fill(x+4,y+4,8,1,color);
        if(wireAt(w.x,w.y+1)>=0)fill(x+4,y+4,1,8,color);
    }
    if((s.flags&1)&&ty()<355)for(int i=0;i<4;i++)if(!hasBoss(13+i)&&!boss.hp){
        int dir=pillarX[i]-tx();if(abs(dir)<=130)shadow(dir<0?5:216,54,dir<0?"<<<":">>>",yellow);
    }
    if(hasBoss(11)&&!(s.flags&1)&&s.lunarTime<=0&&abs(tx()-815)<18&&ty()<290){
        pic(bossArt(12),px(815)-12,py(p.y)-34);shadow(px(815)-3,py(p.y)-44,"F",yellow);
    }
    for(int k=0;k<TownCount;k++)if(present(k)){
        int x=px(townX(k)),y=py(townY(k));pic(townPics+k,x-10,y-28,x>px(p.x));
        if(s.hints&&dist(townX(k),townY(k))<28)shadow(x-3,y-38,"F",yellow);
    }
    enemies(drawMob);
    for(auto& b:shots)if(b.timer>0){
        if(b.style==3)icon(Bomb,px(b.x),py(b.y));
        else fill(px(b.x)-2,py(b.y),5,2,b.style==6?lav:b.style>=4?scarlet:b.style==2?mint:yellow);
    }
    int x=px(p.x),y=py(p.y);
    if(s.summonId)bookIcon(s.summonId,x-p.face*12,y-27+int(anim*6)%5);
    if(bite>0){
        for(int i=0;i<48;i++)fill(x+(px(castX)-x)*i/48,y-12+(py(castY)-y+12)*i/48,1,1,white);
        fill(px(castX)-2,py(castY),5,4,bite<1.6f?yellow:scarlet);
    }
    if(s.hp){
        int f=p.swing>0?9+min(2,int(p.swing*10)):!p.ground?9:abs(p.vx)>1?1+int(anim*13)%8:0;
        if(p.hook)for(int i=0;i<50;i++)fill(x+(px(p.hookX)-x)*i/50,y-10+(py(p.hookY)-y+10)*i/50,2,2,dim);
        if(p.grace<=0||int(anim*14)%2||p.grace>1){
            if(flight())pic(Wings,x-6-p.face*6,y-20+int(anim*10)%3,p.face<0);
            if(equipped(GelMount))pic(mobPics+(p.ground?0:1),x-7,y-9);
            pic(heroPics+s.style*12+f,x-9,y-26,p.face<0);
            for(int j=2;j>=0;j--)if(s.equipped[j]){
                drawGear(j,sourceID(s.equipped[j]),f,x-9,y-26);
            }
        }
        if(p.swing>0||held()==Torches){
            int id=p.swing>0?p.tool:held();
            if(id>=ItemCount)icon(id,x+p.face*10,y-10-int(p.swing*47));
            else pic(id,x+p.face*10-pics[id].w/2,y-14-int(p.swing*47),p.face<0);
        }
        if(p.breath<11)fill(x-12,y-30,max(0,int(p.breath*2)),2,sky);
        int u=px(tx()+p.cx),v=py(ty()+p.cy);
        border(u-1,v-1,10,10,manualAim?yellow:white);
        if(mineCount&&mineX==tx()+p.cx&&mineY==ty()+p.cy)fill(u,v+8,min(8,mineCount/16),1,gold);
    }
    for(auto& a:dust)if(a.age>0){
        if(a.amount)num(px(a.x),py(a.y),a.amount,a.color);else fill(px(a.x),py(a.y),2,2,a.color);
    }
    hotbar(2);
    shade(165,1,74,19);pic(redHeart,168,2);num(180,3,s.hp,white);text(199,3,"/",dim);num(206,3,s.maxhp,white);
    fill(168,13,66,2,0x6802);fill(168,13,66*s.hp/s.maxhp,2,scarlet);
    fill(168,16,66,2,ink);fill(168,16,66*s.mp/s.maxmp,2,sky);
    if(held()&&s.qty[held()]>1)num(4+s.slot*16,18,s.qty[held()],yellow);
    if(boss.hp||twin.hp){
        int k=boss.hp?boss.type:twin.type;shade(15,116,210,19);title(117,bossName(k),yellow);
        if(isPillar(k)&&boss.phase){num(202,117,boss.phase,sky);border(198,115,23,11,sky);}
        fill(22,127,196,4,ink);fill(22,127,196*(boss.hp+twin.hp)/(boss.life+twin.life),4,scarlet);
    }else{
        shade(0,124,W,11);int minutes=int(s.time*60)%60;
        num(s.time<10?10:4,126,int(s.time),white);text(16,126,":");num(22,126,minutes/10);num(28,126,minutes%10);
        if(manualAim)shadow(42,126,tr("Прицел","AIM"),yellow);
        if(s.potion>0){icon(Heal,107,129);num(115,126,int(s.potion)+1);}
        if(s.lunarTime>0){shadow(138,126,tr("Лунный лорд","MOON LORD"),lav);num(214,126,int(s.lunarTime)+1);}
        else if(s.wave){shade(32,21,176,12);title(23,waveName(s.wave),yellow);num(188,23,s.killed,white);}
        else if(s.hints)shadow(151,126,tr("C Крафт  V Карта","C CRAFT  V MAP"),paper);
    }
}
#include "interface.inc"
