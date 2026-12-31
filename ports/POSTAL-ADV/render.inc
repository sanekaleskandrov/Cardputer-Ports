#include "font.inc"
constexpr u16 lcd(u16 c){return (c<<8)|(c>>8);}
void dot(int x,int y,u16 c){if(unsigned(x)<240 && unsigned(y)<135)screen[y][x]=lcd(c);}
void box(int x,int y,int w,int h,u16 c){
    for(int j=max(y,0);j<min(y+h,135);j++)
        for(int i=max(x,0);i<min(x+w,240);i++)screen[j][i]=lcd(c);
}
void dim(int y,int h){
    for(int j=y;j<y+h;j++)for(auto& c:screen[j])c=lcd((lcd(c)&0xf7de)>>1);
}
void text(int x,int y,const char* s,u16 c=ivory,int scale=1){
    for(;*s;s++,x+=6*scale){
        if(*s==' ')continue;
        auto p=strchr(alphabet,*s);
        if(!p)continue;
        auto data=letters[p-alphabet];
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(data[i]&(1<<j)){
            if(scale==1)dot(x+i,y+j,c);
            else box(x+i*scale,y+j*scale,scale,scale,c);
        }
    }
}
void center(int y,const char* s,u16 c=ivory,int scale=1){
    int x=120-3*scale*int(strlen(s));
    text(x+1,y+1,s,black,scale);text(x,y,s,c,scale);
}
void number(int x,int y,int value,u16 c=ivory){
    char tmp[9];char* s=tmp+8;*s=0;value=clamp(value,0,999999);
    do{*--s='0'+value%10;value/=10;}while(value);
    text(x+1,y+1,s,black);text(x,y,s,c);
}
void picture(int idx){
    if(backdrop!=idx){
        memset(tags,-1,sizeof tags);
        if(!read(art,idx*stride+(idx>=27?30*512:0),cache.card,sizeof screen))return;
        backdrop=idx;
    }
    memcpy(screen,cache.card,sizeof screen);
}
void panel(const char* label){
    picture(1);dim(0,135);
    center(11,label,ivory,2);box(23,31,194,1,0x9a43);
}
void row(int i,int y,const char* s){
    if(focus==i){box(34,y-2,172,11,0x7800);box(34,y-2,3,11,gold);}
    center(y,s,focus==i?gold:ivory);
}
Tile& tile(int i,int j){return cache.tiles[j%3*5+i%5];}
void background(){
    int sx=clamp(int(hero.x)-120,0,width-240),sy=clamp(ground(hero.x,hero.y)-61,0,height-107);
    cx=clamp(sx+(shake?cosmetic(2*shake+1)-shake:0),0,width-240);
    cy=clamp(sy+(shake?cosmetic(2*shake+1)-shake:0),0,height-107);
    backdrop=-1;
    for(int j=cy/64;j<=(cy+106)/64;j++)for(int i=cx/64;i<=(cx+239)/64;i++){
        int id=j*((width+63)/64)+i;
        int& tag=tags[j%3*5+i%5];auto& t=tile(i,j);
        if(tag!=id){
            if(!read(maps,tileBase+id*sizeof(Tile),&t,sizeof t))return;
            tag=id;
        }
        for(int y=max(cy,j*64);y<min(cy+107,j*64+64);y++){
            int x=max(cx,i*64),end=min(cx+240,i*64+64);
            auto src=t.pixel+(y%64)*64+x%64;
            auto dst=screen[y-cy+12]+x-cx;
            for(;x<end;x++)*dst++=palette[*src++];
        }
    }
}
bool covered(int x,int y,int layer){
    x+=cx;y+=cy-12;
    int mask=tile(x/64,y/64).mask[(y%64)/2*16+(x%64)/4];
    return ((x&2?mask>>4:mask&15)>layer);
}
void shadow(int x,int y,int w,bool blood){
    for(int j=-2;j<=2;j++)for(int i=-w;i<=w;i++)if(i*i*6+j*j*w*w<=w*w*6){
        int a=x+i,b=y+j;
        if(unsigned(a)<240 && b>=12 && b<119){
            auto& c=screen[b][a];c=lcd(((lcd(c)&0xf7de)>>1)+(blood?0x4800:0));
        }
    }
}
struct Vertex {s16 x,y,z;};
// Depth is local to one figure and its held weapon. Screen coordinates have
// two fractional bits; no full-screen z buffer or external RAM is needed.
struct Painter {
    Vertex v[268];
    u8 depth[56][64];
    int x,y,layer;
    float cs,sn,scale;
    bool hit,player;
    const s8* draw(int id,int action,int frame,const s8* mount=nullptr,const u8* shades=nullptr){
        auto& m=models[id];
        auto transform=getPose(m,m.clip[action],frame);
        auto data=transform+15;
        for(int i=0;i<m.nv;i++,data+=3){
            float a=data[0],b=data[1],c=data[2];
            if(mount){
                auto component=[&](int j){return (data[0]*mount[j]+data[1]*mount[j+1]+data[2]*mount[j+2])*(1.f/60)+mount[j+3];};
                a=component(0);b=component(4);c=component(8);
            }
            float r=a*sn+c*cs;
            v[i]={s16(128+(a*cs-c*sn)*scale),s16(144+(r*tilt-b*vertical)*scale),s16(128+(r*vertical+b*tilt)*1.16f)};
        }
        auto colors=reinterpret_cast<const u16*>(bank);
        auto p=m.tri;
        for(int i=0;i<m.nt;i++,p+=4){
            int high=m.nv>255?p[3]:0;
            Vertex a=v[p[0]+((high&1)<<8)],b=v[p[1]+((high&2)<<7)],c=v[p[2]+((high&4)<<6)];
            int bx=b.x-a.x,by=b.y-a.y,dx=c.x-a.x,dy=c.y-a.y;
            int area=bx*dy-by*dx;
            if(!area)continue;
            if(area<0){std::swap(b,c);std::swap(bx,dx);std::swap(by,dy);area=-area;}
            int left=max(0,(min(a.x,min(b.x,c.x))+1)>>2),right=min(63,(max(a.x,max(b.x,c.x))-2)>>2);
            int top=max(0,(min(a.y,min(b.y,c.y))+1)>>2),bottom=min(55,(max(a.y,max(b.y,c.y))-2)>>2);
            if(left>right || top>bottom)continue;
            int bz=b.z-a.z,dz=c.z-a.z;
            int nx=by*dz-bz*dy,ny=bz*dx-bx*dz;
            int brightness=clamp(2+(-nx*2-ny*3+area)/(abs(nx)+abs(ny)+area),0,5);
            u16 color=hit?lcd(0xff12):colors[brightness*256+(shades?shades[i]:p[3])];
            for(int j=top;j<=bottom;j++){
                int py=j+y-36;if(py<12 || py>=119)continue;
                int rx=left*4+2-a.x,ry=j*4+2-a.y;
                int u=rx*dy-ry*dx,w=ry*bx-rx*by;
                for(int k=left;k<=right;k++,u+=4*dy,w-=4*by){
                    if(u<0 || w<0 || u+w>area)continue;
                    int px=k+x-32;if(unsigned(px)>=240)continue;
                    int z=clamp(a.z+(bz*u+dz*w)/area,1,255);
                    if(z<=depth[j][k])continue;
                    depth[j][k]=z;
                    if(layer<15 && covered(px,py,layer)){
                        if((px+py)&1)screen[py][px]=player?lcd(gold):color;
                    }else screen[py][px]=color;
                }
            }
        }
        return transform;
    }
};
void sprite(int,int,int,int,int,int);
void figure(int x,int y,int layer,int id,float angle,int act,float time,int gun,bool hit,const u8* shades=nullptr,bool muzzle=false){
    Painter paint;
    memset(paint.depth,0,sizeof paint.depth);
    paint.x=x;paint.y=y;paint.cs=cosf(angle);paint.sn=sinf(angle);paint.hit=hit;
    paint.layer=layer;paint.player=id==0;paint.scale=id>=18 && id<26?1.55f:1.20f;
    auto& m=models[id];
    if(!m.clip[act].count)act=(act==7 || act==8 || act==10)?1:0;
    auto clip=m.clip[act];
    int frame=int(time*1000)/clip.step;
    bool once=act==3 || act==4 || act==5 || act==11 || (id==0 && (act==6 || act==9));
    frame=once?min(frame,clip.count-1):frame%clip.count;
    auto mount=paint.draw(id,act,frame,nullptr,shades);
    if(gun>=0 && act!=3 && act!=10 && act!=11){
        paint.draw(gun,0,0,mount);
        if(muzzle){
            float a=mount[12],b=mount[13],c=mount[14];
            int mx=x+int((a*paint.cs-c*paint.sn)*.3f);
            int my=y+int(((a*paint.sn+c*paint.cs)*tilt-b*vertical)*.3f);
            sprite(7032,10,10,int(clockTime*30)&1,mx-5,my-5);
        }
    }
}
struct DrawItem {s16 x,y,index;};
void sprite(int base,int w,int h,int frame,int x,int y){
    auto palette=reinterpret_cast<const u16*>(effects+base);
    auto opacity=effects+base+32;
    auto data=opacity+16+frame*w*h/2;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int px=x+i,py=y+j;
        if(unsigned(px)>=240 || py<12 || py>=119)continue;
        int k=data[(j*w+i)/2];
        k=i&1?k>>4:k&15;
        int alpha=opacity[k]>>3;
        if(!alpha)continue;
        auto& dst=screen[py][px];
        unsigned a=lcd(dst),b=lcd(palette[k]);
        unsigned rb=((a&0xf81f)*(32-alpha)+(b&0xf81f)*alpha)>>5;
        unsigned g=((a&0x07e0)*(32-alpha)+(b&0x07e0)*alpha)>>5;
        dst=lcd((rb&0xf81f)|(g&0x07e0));
    }
}
void scenery(){
    static DrawItem list[257+maxActors];int n=0;
    auto add=[&](int x,int y,int id){
        x-=cx;y=ground(x+cx,y)-cy+12;
        if(x<-27 || x>266 || y<4 || y>149)return;
        int i=n++;while(i && list[i-1].y>y){list[i]=list[i-1];i--;}
        list[i]={s16(x),s16(y),s16(id)};
    };
    for(int i=realm.people;i<realm.people+realm.items+realm.barrels;i++){
        auto& p=realm.entries[i];
        if(!p.x)continue;
        if(i>realm.people && i<realm.people+realm.items && p.x==realm.entries[i-1].x && p.y==realm.entries[i-1].y)continue;
        add(p.x,p.y,maxActors+i);
    }
    for(int i=0;i<population;i++)add(npc[i].x,npc[i].y,i);
    add(hero.x,hero.y,-1);
    for(int k=0;k<n;k++){
        auto [x,y,i]=list[k];
        if(i>=maxActors){
            i-=maxActors;
            auto& p=realm.entries[i];bool barrel=i>=realm.people+realm.items;
            constexpr int prop[]={11,13,15,25,19,10,13,11,12,14,18,21,21,23,23,10,20,22,24,23};
            shadow(x,y,5,false);
            if(!barrel){dot(x-4,y+1,gold);dot(x+4,y+1,gold);}
            figure(x,y-(barrel?0:2),layers[cell(p.x,p.y)]&15,barrel?17:prop[p.type],barrel?0:clockTime*2,0,0,-1,false);
        }else{
            auto& e=i<0?hero:npc[i];
            bool alive=e.hp>0;
            if(e.type==turret){
                int layer=layers[cell(e.x,e.y)]&15;
                shadow(x,y,7,false);
                figure(x,y,layer,turret+1,0,alive?0:3,0,-1,false);
                figure(x,y-int(17*vertical),layer,turret,e.angle,e.act,e.frame,-1,e.hit>0);
                if(e.muzzle>0)sprite(7032,10,10,0,x+int(15*cosf(e.angle))-5,y-int(17*vertical)+int(15*tilt*sinf(e.angle))-5);
                if(i==aimIndex && !manualAim)box(x-5,y+2,11,1,red);
                sound_pump();continue;
            }
            int gun=i<0?weapons[selection]:gunModel(e);
            if(i<0 && e.act==5)gun=pending<0 || e.frame*1000<cues[0].show?-1:pending==6?31:pending==3?29:-1;
            if(i<0 && e.act==9)gun=weapons[actionWeapon];
            if(i<0 && e.act==7)gun=-1;
            shadow(x,y,alive?7:10,false);
            if(!alive)sprite(7180,16,8,min(4,int(e.frame*8)),x-8,y-4);
            figure(x,y,layers[cell(e.x,e.y)]&15,e.type,e.angle,e.act,e.frame,gun,e.hit>0 && alive,
                   i<0?nullptr:skin[e.variant].colors,e.muzzle>0);
            if(!alive)continue;
            if(e.fire>0)sprite(5808,14,24,int(e.fire*10)%7,x-7,y-23);
            if(i<0 && level!=22){box(x-2,y+3,5,1,gold);dot(x,y+2,white);}
            else if(i>=0 && i==aimIndex && !manualAim){
                for(int d:{-1,1}){box(x+d*9,y-13,1,5,red);box(x+d*8-1,y-11,3,1,gold);}
            }
        }
        sound_pump();
    }
    for(auto& s:shots)if(s.time>0){
        int x=int(s.x)-cx,y=ground(s.x,s.y)-cy+12;
        if(x<-15 || x>255 || y<5 || y>155)continue;
        if(s.kind>=9){box(x-2,y-2,5,3,black);dot(x,y-2,s.age>=5?red:gold);continue;}
        if(s.kind==8){sprite(5808,14,24,int(s.age*18)%7,x-7,y-20);continue;}
        if(s.kind<3 || (s.kind==4 && !s.vx && !s.vy))continue;
        constexpr int model[]={0,0,0,29,30,36,31,37};
        shadow(x,y,3,false);
        y-=int(s.z*vertical);
        figure(x,y,15,model[s.kind],atan2f(s.vy/tilt,s.vx),0,0,-1,false);
        if(s.kind==3)dot(x,y-1,gold);
    }
    for(auto& f:fx)if(f.time>0){
        int x=int(f.x)-cx,y=ground(f.x,f.y)-cy+12;
        if(f.kind==1){box(x,y-int(f.time*36),2,2,0xb000);continue;}
        if(f.kind==5){
            float start=.12f+(.075f-f.time)*8;
            for(int i=0;i<10;i++){
                float t=start+i*.012f;
                dot(x+int(f.dx*t),y-10+int(f.dy*t),i<6?0xd564:gold);
            }
        }
        else if(f.kind==0){
            y-=11;box(x-3,y,7,1,gold);box(x,y-3,1,7,white);box(x-1,y-1,3,3,white);
        }else if(f.kind==2)sprite(0,32,36,clamp(int((.43f-f.time)*23),0,9),x-16,y-32);
        else sprite(5808,14,24,int(f.time*10)%7,x-7,y-23);
    }
}
void hud(){
    constexpr int cuts[]={44,65,83,100,113,127,144,157,175,197,240};
    for(int x=0;x<240;x++){
        int slot=0;while(x>=cuts[slot+1])slot++;
        int offset=x<44?((x<20?hero.hp>0:stock[4]>0)?16:0):slot==selection?32:available(slot)?16:0;
        for(int j=0;j<16;j++)screen[119+j][x]=barsPal[bars[offset+j][x]];
        for(int j=0;j<12;j++)screen[j][x]=barsPal[bars[48+j][x]];
    }
    dim(0,12);
    text(3,2,"HP");number(18,2,(hero.hp+4)/5,hero.hp<125?red:ivory);
    text(41,2,"ARM");number(64,2,stock[4]);
    text(86,2,"HOSTILES");number(139,2,hostiles-kills,gold);
    text(158,2,"GOAL");number(188,2,max(0,required-kills),kills>=required?green:ivory);
    if(selection)number(216,2,stock[ammo[selection]],gold);else text(216,2,"INF",gold);
    box(cuts[selection],118,cuts[selection+1]-cuts[selection],1,gold);
    if(flash>0){box(0,12,2,106,red);box(238,12,2,106,red);}
    if(level!=22 && (noticeAge>0 || kills>=required)){
        dim(104,12);center(106,noticeAge>0?notice:"GOAL MET - PRESS ENTER",gold);
    }
}
void overview(){
    memset(screen,0,sizeof screen);
    int x0=(240-gw)/2;
    int mh=min(108,gh),y0=12+(108-mh)/2;
    for(int y=0;y<mh;y++)for(int x=0;x<gw;x++)if(nav[y*gh/mh*gw+x]!=255)dot(x+x0,y0+y,0x6acb);
    auto mark=[&](int x,int y,u16 c){box(x0+x/6-1,y0+y*mh/(gh*6)-1,3,3,c);};
    for(int i=0;i<realm.items;i++)if(items[i].x)mark(items[i].x,items[i].y,green);
    for(int i=0;i<population;i++)if(hostile(npc[i]) && npc[i].hp>0)mark(npc[i].x,npc[i].y,red);
    mark(hero.x,hero.y,white);
    center(2,names[level]);text(12,125,"YOU",white);text(75,125,"HOSTILES",red);text(169,125,"SUPPLIES",green);
}
void finalScene(){
    float t=elapsed-demoLength;
    if(backdrop!=-2){
        memset(screen,0,sizeof screen);
        background();scenery();
        if(t<0)return;
        // The last demo image replaces the tile cache until the fade ends.
        memcpy(cache.card,screen,sizeof screen);
        memset(tags,-1,sizeof tags);backdrop=-2;
    }
    memset(screen,0,sizeof screen);
    float radius=9*sinf(t*6.283185f/9);
    int dx=int(radius*cosf(t*6.283185f/5)),dy=int(radius*sinf(t*6.283185f/5));
    unsigned gain=unsigned(32*clamp((15-t)/5,0.f,1.f));
    for(int y=21;y<110;y++)for(int x=9;x<231;x++){
        unsigned a=lcd(cache.card[y-dy][x-dx]),b=lcd(cache.card[y+dy][x+dx]);
        unsigned rb=(((a&0xf81f)+(b&0xf81f))*gain>>6)&0xf81f;
        unsigned g=(((a&0x07e0)+(b&0x07e0))*gain>>6)&0x07e0;
        screen[y][x]=lcd(rb|g);
    }
}
void render(){
    switch(state){
    case Title:picture(0);center(120,"PRESS ENTER",gold);break;
    case Menu:
        panel("POSTAL");
        for(int i=0;i<6;i++)row(i,39+14*i,menu[i]);
        if(noticeAge>0)center(123,notice,gold);
        break;
    case Choose:
        panel(menuFrom==2?"SELECT LEVEL":"NEW GAME");
        row(0,46,menuFrom==2?names[selection]:selection==16?"SPECIAL DELIVERY":selection==20?"SUPER POSTAL":"POSTAL");
        row(1,66,modes[difficulty]);row(2,89,"START");
        center(118,"A/D CHANGE    ENTER SELECT",gold);break;
    case Settings:
        panel("OPTIONS");
        for(int i=0;i<4;i++){
            int y=43+i*18;
            if(i==focus)box(31,y-2,178,11,0x7800);
            text(39,y,options[i],focus==i?gold:ivory);
            if(!i)number(149,y,volume);
            if(i==1)text(149,y,muted?"OFF":"ON");
            if(i==2)text(149,y,manualAim?"MANUAL":"ASSIST");
        }
        center(119,writable?"A/D CHANGE    P BACK":"NO SAVE FILE",gold);break;
    case Help:{
        panel("CONTROLS");
        const char* lines[]={"WASD / X    MOVE / WALK","IJKL        AIM AND FIRE","SPACE / G   FIRE / GRENADE","Q/E  1-0    WEAPON","2 / 0       SHOTGUN / MINE TYPE","C / F       DUCK / DETONATE","M / TAB     MAP","ENTER       EXIT WHEN GOAL MET","P           PAUSE / BACK"};
        for(int i=0;i<9;i++)text(23,37+10*i,lines[i],i%2?ivory:gold);
        break;}
    case Diary:picture(2+level);center(19,names[level],gold);center(123,"ENTER TO START",ivory);break;
    case PauseMenu:panel("PAUSED");for(int i=0;i<5;i++)row(i,44+15*i,pauseRows[i]);center(122,names[level],gold);break;
    case Overview:overview();break;
    case Playing:case Dead:
        if(level==22){finalScene();break;}
        background();scenery();hud();
        if(state==Dead && age>.55f){dim(44,46);center(49,"YOU DIED",red,2);center(74,"ENTER RETRY    P MENU");}
        break;
    case Complete:
        panel("LEVEL CLEAR");center(42,names[level],gold);
        text(45,61,"HOSTILES KILLED");number(174,61,kills);
        text(45,74,"TOTAL DEAD");number(174,74,deadCount);
        text(45,87,"TIME / SEC");number(174,87,int(elapsed));
        text(45,100,"ACCURACY %");number(174,100,100*shotsHit/max(1,shotsFired));center(117,"ENTER TO CONTINUE",gold);break;
    case Ending:{
        constexpr int sequence[]={27,28,29,26};
        if(age<2.5f)memset(screen,0,sizeof screen);
        else if(age<5.5f)picture(26);
        else picture(sequence[clamp(int(4*(age-5.5f)/(clips[63].size/16000.f-5.5f)),0,3)]);
        break;}
    case Credits:{
        picture(25);dim(0,135);dim(0,135);
        int pos=int(age*24);
        for(int i=max(0,(pos-142)/12);i<creditCount && i*12<pos;i++)
            center(135+i*12-pos,reinterpret_cast<char*>(nav+i*37),i%4?ivory:gold);
        break;}
    }
}
