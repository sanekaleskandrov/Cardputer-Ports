constexpr u32 bit(int i){return 1u<<i;}
constexpr int nodes[]={667,424,718,602,59,270,297,281,421,10,416,656,175,597,359,107,604,417};
constexpr int hiding[]={359,355,107,580,531,636,318,510};
constexpr int locations[NI]={363,511,544,-1,151,344,533,120,294,539,175,649,705,381,729,-1,610,579,360,-1,629,357,203,196,402,461,634,321,176,656,228,358,329,272};
constexpr int rewards[]={3,15,7,2,6,9,12};
constexpr int sources[]={3,4,5,6,7,9,10};
constexpr int requirements[]={16,17,22,23,24,21,20};
constexpr int NoItem=-1,gun=34;
constexpr u32 carMask=0xfc0,tunnelMask=0x7000;
V point(int i){auto v=nav.vert[i];return {v[0]/256.f,v[1]/256.f,v[2]/256.f};}
V centerOf(int id){
    V p={};int n=0;
    for(auto i:nav.poly[id].v){if(i>=NV)break;p=p+point(i);n++;}
    return p*(1.f/n);
}
V floorAt(int id,V p){
    auto v=nav.poly[id].v;V a=point(v[0]);
    for(int k=2;k<6&&v[k]<NV;k++){
        V b=point(v[k-1])-a,c=point(v[k])-a,d=p-a;
        float den=b.cross(c);if(fabsf(den)<.00001f)continue;
        float u=d.cross(c)/den,w=b.cross(d)/den;
        if(u>=-.0002f&&w>=-.0002f&&u+w<=1.0002f)return {p.x,a.y+u*b.y+w*c.y,p.z};
    }
    return {0,-100,0};
}
int polygon(int id,V& p){
    V q=floorAt(id,p);
    if(q.y>-50){p=q;return id;}
    for(auto other:nav.poly[id].next){
        if(other>=NP)break;
        q=floorAt(other,p);if(q.y>-50){p=q;return other;}
    }
    for(int j=0;j<NP;j++){
        V a=point(nav.poly[j].v[0]);if(fabsf(a.x-p.x)>14||fabsf(a.z-p.z)>14)continue;
        q=floorAt(j,p);if(fabsf(q.y-p.y)<.64f){p=q;return j;}
    }
    return -1;
}
int barrier(V p){
    for(int i=0;i<17;i++)if(doorAngle[i]<1){
        auto d=doors[i];V v=p-d.p;
        if(fabsf(v.y+2)<d.extent.y+.25f&&fabsf(v.x)<d.extent.x+.25f&&fabsf(v.z)<d.extent.z+.25f)return i;
    }
    return -1;
}
bool walk(V delta){
    V p=g.pos+delta;int loc=polygon(g.loc,p);
    if(loc<0||fabsf(p.y-g.pos.y)>1.1f||barrier(p)>=0)return false;
    g.pos=p;g.loc=loc;return true;
}
// Breadth-first routes on shared edges. A bridge is an explicit interaction for the player.
s16 prevNode[NP],queueNodes[NP];
int route(int from,int to,bool links){
    if(from==to)return to;
    memset(prevNode,255,sizeof prevNode);int n=1;queueNodes[0]=to;prevNode[to]=to;
    auto visit=[&](int i,int j){if(j<NP&&prevNode[j]<0){prevNode[j]=i;queueNodes[n++]=j;}};
    for(int k=0;k<n;k++){
        int i=queueNodes[k];
        for(int j:nav.poly[i].next)visit(i,j);
        if(links)for(auto& b:bridges){if(b[0]==i)visit(i,b[1]);if(b[1]==i)visit(i,b[0]);}
        if(prevNode[from]>=0)break;
    }
    return prevNode[from];
}
V portal(int a,int b){
    if(a==b)return centerOf(a);
    V p={};int n=0;
    for(int i:nav.poly[a].v)if(i<NV)for(int j:nav.poly[b].v)if(i==j){p=p+point(i);n++;}
    return n==2?p*.5f:centerOf(b);
}
bool sight(V a,int id,V b){
    V v=b-a;int n=int(v.len()*2.5f)+1;
    for(int j=1;j<n;j++){
        V p=a+v*(float(j)/n);
        if(barrier(p)>=0)return false;
        V q=floorAt(id,p);
        if(q.y<0){
            int next=-1;
            for(int k:nav.poly[id].next)if(k<NP&&(q=floorAt(k,p)).y>=0){next=k;break;}
            if(next<0)return false;id=next;
        }
        if(fabsf(q.y-p.y)>1.7f)return false;
    }
    return true;
}
struct Body{
    V floor,velocity;
    float lift,yaw,roll,surface;
    bool flying,impact,sampled;
} bodies[NI];
// NavMesh describes the walkable layer. Refine its height against the current
// room's actual floor or stair treads, ignoring ceilings, walls and doors.
float surfaceAt(V p){
    if(page!=g.loc)return 0;
    float best=-1.05f;
    u32 n;memcpy(&n,memory,4);
    const u8* ptr=memory+4;
    for(u32 j=0;j<n&&ptr+22<=memory+sizeof memory;j++){
        auto& q=*reinterpret_cast<const Patch*>(ptr);
        if(!q.h)break;
        ptr+=22+((rowStart(q.w,q.h,q.h)+1)&~1);
        if(q.door)continue;
        auto vertex=[&](int k){return V{q.p[k]/256.f,q.p[k+1]/256.f,q.p[k+2]/256.f};};
        V a=vertex(0),b=vertex(3),c=vertex(6);
        if(p.x<min(a.x,min(b.x,c.x))||p.x>max(a.x,max(b.x,c.x))||
           p.z<min(a.z,min(b.z,c.z))||p.z>max(a.z,max(b.z,c.z)))continue;
        b=b-a;c=c-a;float den=b.cross(c);if(fabsf(den)<.0001f)continue;
        float u=(p-a).cross(c)/den,v=b.cross(p-a)/den;
        if(u<0||v<0||u+v>1)continue;
        float y=a.y+u*b.y+v*c.y-p.y;
        if(y<=.2f)best=max(best,y);
    }
    return best<=-1.05f?0:best;
}
struct Placements{s16 x[NI],z[NI];u8 yaw[NI];};
static_assert(sizeof(Save)+sizeof(Placements)<=496);
void placeItems(const Placements* saved=nullptr){
    for(int i=0;i<NI;i++){
        auto& b=bodies[i];b={};
        if(g.items[i]<0)continue;
        if(saved){
            b.floor=floorAt(g.items[i],{saved->x[i]/256.f,0,saved->z[i]/256.f});
            b.yaw=saved->yaw[i]*(2*pi/256);
            if(b.floor.y>-50)continue;
        }
        b.floor=floorAt(g.items[i],centerOf(g.items[i]));b.yaw=.75f+i*2.4f;
    }
}
u32 hashBytes(const void* s,unsigned n){
    u32 h=2166136261u;auto ptr=reinterpret_cast<const u8*>(s);
    for(unsigned i=0;i<n;i++)h=(h^ptr[i])*16777619u;
    return h;
}
u32 checksum(const Save& s){return hashBytes(&s,sizeof(Save)-4);}
#ifndef __XTENSA__
u8 fake[1024];
#endif
void store(){
    u8 sector[512]={};data.magic=0x314e5247;data.seq++;
    Placements at={};
    for(int i=0;i<NI;i++)if(g.items[i]>=0){
        auto& b=bodies[i];at.x[i]=roundf(b.floor.x*256);at.z[i]=roundf(b.floor.z*256);
        at.yaw[i]=int(b.yaw*(256/(2*pi)));
    }
    memcpy(sector+sizeof data,&at,sizeof at);
    data.reserved=hashBytes(&at,sizeof at);data.crc=checksum(data);
    memcpy(sector,&data,sizeof data);unsigned slot=data.seq&1;
#ifdef __XTENSA__
    saveError=!storeSector(slot,sector);
#else
    memcpy(fake+slot*512,sector,496);saveError=false;
#endif
}
void restore(const u8* b){
    for(int i=0;i<2;i++){
        Save s;memcpy(&s,b+512*i,sizeof s);
        if(s.magic!=0x314e5247||s.crc!=checksum(s)||s.seq<data.seq)continue;
        if(s.settings.en>1||s.settings.theme>3||s.settings.level>4||s.run.loc<0||s.run.loc>=NP)continue;
        bool valid=true;
        for(int j:s.run.items)if(j>=NP||j< -1)valid=false;
        if(!valid)continue;
        Placements at;memcpy(&at,b+512*i+sizeof s,sizeof at);
        if(s.reserved&&hashBytes(&at,sizeof at)!=s.reserved)continue;
        data=s;placeItems(s.reserved?&at:nullptr);
    }
}
void saveNow(){store();say(saveError?tr("ОШИБКА ЗАПИСИ","SAVE FAILED"):tr("СОХРАНЕНО","SAVED"));}
void resetTransient(){
    chasing=false;trapTime=stepTime=0;trapDelay=8;focus=routeTarget=-1;
    animalWarning=footstep=0;attacker=0;
    for(int i=0;i<ND;i++)doorAngle[i]=g.opened&doorBit(i)?1.54f:0;
}
void wake(){
    g.pos={13.75f,20.135f,-7.16f};g.loc=polygon(359,g.pos);g.yaw=-pi*.5f;g.pitch=-.11f;
    g.crouch=g.hidden=g.seen=0;g.stun=g.hunt=0;g.trap=-1;
    g.enemy=startIDs[4+(g.day-1)%4];g.foe=centerOf(g.enemy);g.goal=477;
    g.beastNode=725;g.beast=centerOf(g.beastNode);g.beastRest=0;
    resetTransient();enter(Day);store();
}
void startGame(){
    g={};g.live=1;g.opt=opt;g.day=1;g.held=-1;g.ammo=1;
    for(int i=0;i<NI;i++)g.items[i]=locations[i];
    if(opt.level>=2)for(int i=2;i<7;i++)g.items[rewards[i]]=-1;
    if(opt.level>=3)g.opt.extra=1;
    if(opt.level==4)g.opt.dark=1;
    placeItems();wake();
}
void finish(int result){
    g.live=0;g.outcome=result;if(result)data.wins++;else data.losses++;
    cutID=result==1?(g.events&bit(11)?214:212):result==2?(g.opt.level?146:147):result==3?(g.opt.level?134:135):165;
    enter(Outro);store();
}
void noise(float duration){
    if(g.opt.level&&!g.stun){g.goal=g.loc;g.hunt=max(g.hunt,duration);}
}
constexpr u32 assembled=7u<<18;
bool fullGun(int i){return i==27&&(g.events&assembled)==assembled;}
void releaseItem(int i){
    auto& b=bodies[i];b={};b.floor=g.pos;g.items[i]=g.loc;
    b.flying=true;b.lift=max(.25f,(g.crouch?.72f:2.32f)+.95f*sinf(g.pitch));
    b.roll=.67f;b.yaw=g.yaw-.85f;
    float s=sinf(g.yaw),c=cosf(g.yaw);
    // Trace out to the hand, stopping short of closed doors and walls.
    for(int k=0;k<6;k++){
        V p=b.floor+V{.14f*s+.06f*c,0,.14f*c-.06f*s};
        int loc=polygon(g.items[i],p);
        if(loc<0||barrier(p)>=0||fabsf(p.y-b.floor.y)>.45f)break;
        b.lift+=b.floor.y-p.y;b.floor=p;g.items[i]=loc;
    }
    b.velocity={2.75f*s,.55f+1.4f*sinf(g.pitch),2.75f*c};
}
void falling(float dt){
    for(int i=0;i<NI;i++){
        auto& b=bodies[i];if(!b.flying||g.items[i]<0)continue;
        for(float t=dt;t>0&&b.flying;t-=.016f){
            float h=min(t,.016f);
            V p=b.floor+V{b.velocity.x*h,0,b.velocity.z*h};
            int loc=polygon(g.items[i],p);
            if(loc<0||barrier(p)>=0||fabsf(p.y-b.floor.y)>.6f){
                b.velocity.x*=-.23f;b.velocity.z*=-.23f;
            }else{
                // Short-range contact against props already resting on this floor.
                // Slide a falling object off the pile instead of stacking identical poses.
                if(b.lift<.42f&&b.velocity.y<=0)for(int j=0;j<NI;j++){
                    if(i==j||g.items[j]<0||bodies[j].flying)continue;
                    V d=p-bodies[j].floor;
                    if(fabsf(d.y)>.35f)continue;
                    d.y=0;float r=fullGun(i)||fullGun(j)?.89f:.54f;
                    if(d.dot(d)>=r*r)continue;
                    float len=d.len();d=len<.01f?V{1,0,0}:d*(1.f/len);
                    V shifted=p+d*min(.12f,r-len);
                    int other=polygon(loc,shifted);
                    if(other<0||barrier(shifted)>=0||fabsf(shifted.y-p.y)>.3f)continue;
                    p=shifted;loc=other;
                    b.velocity=b.velocity-d*min(0.f,1.3f*b.velocity.dot(d));
                }
                b.lift+=b.floor.y-p.y;b.floor=p;
                if(g.items[i]!=loc)b.sampled=false;
                g.items[i]=loc;
            }
            b.velocity.y-=20.f*h;b.lift+=b.velocity.y*h;
            b.yaw+=h*(b.impact?.6f:2.3f);b.roll=max(0.f,b.roll-h*1.52f);
            if(b.lift>.2f||b.velocity.y>0)continue;
            if(b.lift>b.surface+(b.sampled?0.f:.05f))continue;
            b.surface=surfaceAt(b.floor);
            b.sampled=page==g.loc;
            if(b.lift>b.surface)continue;
            if(!b.impact){
                bool key=i==2||i==3||i==6||i==12||i==16||i==17||i==24||i==30;
                play(i==0?40:i==1?42:key?41:i==32?26:i==19?11:i==23?62:27);
                if(g.opt.level&&!g.stun){g.goal=g.items[i];g.hunt=max(10.f,g.hunt);}
                b.impact=true;
            }
            b.lift=b.surface;b.roll=0;
            b.velocity=b.velocity*.31f;b.velocity.y*=-.59f;
            if(b.velocity.y<.65f){b.flying=false;b.velocity={};}
        }
    }
}
void drop(){
    if(g.held<0)return;
    releaseItem(g.held==gun?27:g.held);
    g.held=-1;
}
bool has(int i){return g.done&bit(i);}
int need(int which){
    if(which==0){
        for(int i:{0,1,2})if(!has(i))return i;
        if(g.opt.extra){
            if(!has(4))return 4;
            if(!has(5))return 5;
            if(!(g.events&bit(16)))return 1;
        }
        if(!has(3))return 3;
    }else if(which==1){
        for(int i:{7,8,10,9,11,6})if(!has(i))return i;
    }else for(int i:{13,14,12})if(!has(i))return i;
    return -1;
}
int guidedItem=-1;
V destination(){
    return guidedItem>=0&&g.items[guidedItem]>=0?bodies[guidedItem].floor:centerOf(routeTarget);
}
void guide(){
    guidedItem=-1;
    int obj=need(g.route),goal=nodes[g.route];
    if(g.route==0&&obj==1&&has(1)){obj=1;goal=nodes[16];}
    for(int n=0;n<4&&obj>=0;n++){
        if(obj==g.held)break;
        if(g.items[obj]>=0){goal=g.items[obj];guidedItem=obj;break;}
        bool found=false;
        for(int k=0;k<7;k++)if(rewards[k]==obj){
            goal=nodes[sources[k]];obj=requirements[k];
            if(k==4){if(g.events&bit(24))obj=(g.events&bit(25))?26:25;}
            found=true;break;
        }
        if(!found)break;
    }
    routeTarget=goal;
    say(obj<0||g.held==obj?(goal==nodes[16]?target(76):goal==nodes[g.route]?target(60+g.route):item(obj)):item(obj));
}
int nearby(){
    if(g.hidden)return 75;
    for(float d:{.08f,.32f,.60f}){
        int blocking=barrier(g.pos+V{sinf(g.yaw)*d,0,cosf(g.yaw)*d});
        if(blocking>=0)return NI+blocking;
    }
    int best=-1;float score=100;
    auto test=[&](int i,V p,float limit,float bias){
        V v=p-g.pos;float dist=v.len();
        if(dist>limit||fabsf(v.y)>2.0f)return;
        float front=v.x*sinf(g.yaw)+v.z*cosf(g.yaw);
        float s=dist+.7f*(dist-front)+bias;
        if((dist<1.6f||front>dist*.22f)&&s<score){score=s;best=i;}
    };
    for(int i=0;i<NI;i++)if(g.items[i]>=0&&!bodies[i].flying)test(i,bodies[i].floor,3.4f,-.5f);
    for(int i=0;i<ND;i++){
        if(i==17||i==18)continue;
        if(i<17)test(doorID(i),doors[i].p-V{0,2.1f,0},3.6f,.2f);
        else{
            V p=doors[i].p;
            if(fabsf(g.pos.y+2-p.y)>2.6f)continue;
            p.y=g.pos.y;test(doorID(i),p,2.9f,.85f+fabsf(doors[i].p.y-g.pos.y-2.6f)*.2f);
        }
    }
    for(int i=0;i<18;i++)if(i!=14&&i!=15&&i!=17){
        bool apply=(i<3&&g.held==need(i))||(i==16&&g.held==1&&!(g.events&bit(16)))||
            (i==8&&g.held>=27&&g.held<30)||(i==7&&(g.held==25||g.held==26));
        for(int k=0;k<7;k++)if(i==sources[k]&&requirements[k]==g.held&&!(g.events&bit(i)))apply=true;
        test(60+i,centerOf(nodes[i]),3.3f,apply?-1.4f:.6f);
    }
    for(int i:hiding)test(74,centerOf(i),2.6f,1);
    for(int j=0;j<9;j++)for(int k=0;k<2;k++)test(100+j*2+k,centerOf(bridges[j][k]),2.2f,.2f);
    return best;
}
void interact(int id){
    if(id<0)return;
    if(id<NI){
        if(g.held>=0)drop();
        g.items[id]=-1;g.held=fullGun(id)?gun:id;play(id==2||id==3||id==16||id==17?39:44);notice=0;return;
    }
    if(id<NI+17||id>=137){
        int j=doorIndex(id);g.opened^=doorBit(j);play(g.opened&doorBit(j)?7:38);noise(3);return;
    }
    if(id>=100){
        int j=(id-100)/2;
        if(j==8&&g.loc!=739&&g.held!=13&&!has(13)&&!(g.events&bit(17))){say(item(13));return;}
        g.events|=bit(j==8?17:15);
        g.loc=bridges[j][1-(id&1)];g.pos=centerOf(g.loc);play(31);return;
    }
    int n=id-60,h=g.held;
    auto fail=[&](int i){play(8);say("",i>=0?uiNeed+opt.en*35+i:uiMessage+opt.en*4+1);};
    auto done=[&](int soundID){play(soundID);say(tr("ГОТОВО","DONE"));noise(4);store();};
    if(n==14||n==15){g.hidden=!g.hidden;g.seen=g.hidden&&chasing;play(g.hidden?54:52);return;}
    if(n<3){
        int required=need(n);
        if(required<0){finish(n+1);return;}
        bool valid=h>=0&&h<15&&!has(h)&&(n==0?(h<3||(h==3&&required==3)||(g.opt.extra&&(h==4||h==5))):
                   n==1?(h>=7&&h<=11&&(h!=10||has(8)))||(h==6&&required==6):h>=12&&h<=14);
        if(!valid){fail(required);return;}
        g.done|=bit(h);
        if(h!=1&&h!=0&&h!=10&&h!=13)g.held=-1;
        done(h==0?9:h==1?35:h==6?14:h==7?56:h==11?49:h==14?50:22);
        if(need(n)<0)finish(n+1);
        return;
    }
    if(n==16){
        if(h!=1){fail(1);return;}g.events|=bit(16);done(35);return;
    }
    if(n==8){
        if(fullGun(27)&&g.items[27]>=0){say("",uiMessage+opt.en*4);return;}
        if(h>=27&&h<=29){
            g.events|=bit(h-27+18);g.held=-1;
            if(fullGun(27)){g.held=gun;g.ammo=2;}
            done(g.held==gun?15:18);
        }else if(!fullGun(27))fail(!(g.events&bit(18))?27:!(g.events&bit(19))?28:29);
        else if(g.held<0){g.held=gun;g.ammo=2;play(15);}
        return;
    }
    if(n>=11&&n<=13){
        int req=n==11?18:n==12?33:32;
        if(h!=req){fail(req);return;}
        g.events|=bit(n);g.held=-1;
        if(n==11)g.day=max(1,g.day-1);
        if(n==12)g.stun=40;
        if(n==13)g.done|=bit(6);
        done(n==13?28:21);if(n==11)say("",uiMessage+opt.en*4+3);return;
    }
    for(int k=0;k<7;k++)if(sources[k]==n){
        if(g.events&bit(n)){say("",uiMessage+opt.en*4);return;}
        if(n==7){
            int req=!(g.events&bit(24))?24:!(g.events&bit(25))?25:26;
            if(h!=req){fail(req);return;}
            g.events|=bit(req);g.held=-1;
            if(h!=26){done(22);return;}
        }else{
            if(h!=requirements[k]){fail(requirements[k]);return;}
            g.held=-1;
        }
        g.events|=bit(n);
        if(n==3||n==4)g.opened|=doorBit(n+14);
        if(k<2||g.opt.level>=2){
            int i=rewards[k];g.items[i]=g.loc;bodies[i]={};bodies[i].floor=g.pos;
        }
        done(n==5?46:n==6?47:n==7?45:n==9?48:10);return;
    }
}
void caught(int which=0){
    if(mode!=Game)return;
    attacker=which;enter(Hit);play(which==1?61:which==2?20:12);g.hidden=0;
}
void animals(float dt){
    if(!g.opt.level||g.hidden)return;
    if((g.pos-centerOf(416)).len()<2.6f&&!(g.events&bit(10))&&g.held!=20){
        if(animalWarning==0)play(20);
        animalWarning+=dt;
        if(animalWarning>2.2f) caught(2);
    }else if((g.pos-centerOf(10)).len()<2.8f&&!(g.events&bit(9))&&g.held!=21){
        if(animalWarning==0){play(34);noise(12);}
        animalWarning+=dt;
        if(animalWarning>1.8f){drop();animalWarning=0;}
    }else animalWarning=0;
    g.beastRest=max(0.f,g.beastRest-dt);
    if(g.loc<701||g.beastRest>0)return;
    int next=route(g.beastNode,g.loc,false);if(next<0)return;
    V to=(g.beastNode==g.loc?g.pos:portal(g.beastNode,next))-g.beast;
    float len=to.len(),step=dt*(1.55f+g.opt.level*.37f);
    if(len<=step){g.beast=g.beast+to;g.beastNode=next;}
    else g.beast=g.beast+to*(step/len);
    float dist=(g.beast-g.pos).len();
    if(dist<8&&(footstep-=dt)<=0){footstep=.8f;play(53);}
    if(dist<1.6f&&sight(g.beast,g.beastNode,g.pos)){
        if(g.held==20){g.held=-1;g.beastRest=30;play(61);}
        else caught(1);
    }
}
void enemy(float dt){
    if(!g.opt.level)return;
    if(g.stun>0){g.stun=max(0.f,g.stun-dt);chasing=false;return;}
    V d=g.pos-g.foe;float dist=d.len();
    bool sees=dist<15&&(!g.hidden||g.seen)&&sight(g.foe,g.enemy,g.pos);
    if(sees){g.hunt=6;g.goal=g.loc;if(!chasing)play(30);}
    chasing=sees;
    if(sees&&dist<1.65f){caught();return;}
    if(dist<11&&g.loc<701&&(footstep-=dt)<=0){footstep=sees?.43f:.7f;play(17);}
    if(g.hunt>0)g.hunt=max(0.f,g.hunt-dt);
    if(!g.hunt&&g.enemy==g.goal){
        constexpr int patrol[]={359,107,477,580,591,667,505,424,115,649,344,151,656,196,533};
        g.goal=patrol[(int(clockTime*2)+g.day*3)%15];
    }
    int next=route(g.enemy,g.goal,false);
    if(next<0){g.goal=359;g.hunt=0;return;}
    V goal=g.enemy==g.goal?(sees?g.pos:centerOf(g.goal)):portal(g.enemy,next);
    V diff=goal-g.foe;float len=diff.len();
    if(len>.01f)aiYaw=atan2f(diff.x,diff.z);
    float step=(g.hunt?2.45f+g.opt.level*1.1f:2.f+g.opt.level*.45f)*dt;
    if(len<=step){g.foe=goal;g.enemy=next;}
    else g.foe=g.foe+diff*(step/len);
    int door=barrier(g.foe);if(door>=0)g.opened|=bit(door);
    trapDelay-=dt;
    if(trapDelay<0&&dist>5){g.trap=g.enemy;trapDelay=24-g.opt.level*3;}
    if(g.trap>=0&&(centerOf(g.trap)-g.pos).len()<1.15f){
        g.trap=-1;trapTime=4;noise(12);play(32);
    }
}
void simulate(unsigned keys,unsigned tap,float dt,bool opponents=true){
    if(tap&Pause){memcpy(memory,screen,sizeof screen);page=-1;enter(Paused);return;}
    falling(dt);
    if(tap&SaveGame)saveNow();
    if(tap&Map){
        if(routeTarget>=0)g.route=(g.route+1)%3;
        guide();
    }
    if(tap&Duck){g.crouch=!g.crouch;play(51);}
    float turn=(.95f+.35f*opt.speed)*dt;
    g.yaw+=turn*(int(bool(keys&(Right|LookRight)))-int(bool(keys&(Left|LookLeft))));
    g.pitch=clamp(g.pitch+turn*.7f*(int(bool(keys&DoorKey))-int(bool(keys&Job))),-1.18f,1.18f);
    if(tap&CameraKey)g.pitch=0;
    float fwd=int(bool(keys&Gas))-int(bool(keys&Brake)),side=int(bool(keys&NextWeapon))-int(bool(keys&PrevWeapon));
    moving=(fwd||side)&&!g.hidden&&trapTime<=0;
    if(moving){
        float s=sinf(g.yaw),c=cosf(g.yaw);
        V delta=V{s*fwd+c*side,0,c*fwd-s*side}*((g.crouch?2.45f:5.95f)*dt*(fwd&&side?.7071f:1));
        int steps=int(delta.len()*6)+1;delta=delta*(1.f/steps);
        for(int k=0;k<steps;k++)if(!walk(delta)&&!walk({delta.x,0,0}))walk({0,0,delta.z});
        stepTime+=dt;if(stepTime>.49f){
            stepTime=0;if(!g.crouch&&g.opt.level>=2&&(g.loc%7==0||g.held==18)){play(37);noise(5);}
        }
    }
    for(int i=0;i<ND;i++)doorAngle[i]=clamp(doorAngle[i]+(g.opened&doorBit(i)?dt:-dt)*3.9f,0.f,1.54f);
    focus=nearby();
    if(trapTime>0){trapTime=max(0.f,trapTime-dt-(tap&Action?.7f:0.f));}
    else if(tap&(Action|Start)){
        int old=focus;interact(focus);focus=nearby();
        if(routeTarget>=0&&(old<NI||noticeArt<0||notice<=0))guide();
    }
    else if(tap&Use){drop();if(routeTarget>=0)guide();}
    if(mode!=Game)return;
    if(g.held==15||g.held==gun){
        if(tap&Reset){g.ammo=g.held==gun?2:1;play(15);noise(4);}
        if((tap&Hand)&&g.ammo){
            g.ammo--;noise(10);play(g.held==gun?19:43);
            bool cellar=g.loc>=701;
            V v=(cellar?g.beast:g.foe)-g.pos;
            if(g.opt.level&&v.x*sinf(g.yaw)+v.z*cosf(g.yaw)>.94f*v.len()&&sight(cellar?g.beast:g.foe,cellar?g.beastNode:g.enemy,g.pos)){
                if(cellar)g.beastRest=g.held==gun?48:25;
                else{g.stun=(g.held==gun?95:65)-g.opt.level*10;g.hunt=0;}
                say(tr("ЦЕЛЬ ОГЛУШЕНА","TARGET STUNNED"));
            }
        }
    }
    if(opponents){
        enemy(dt);
        if(mode==Game)animals(dt);
    }
}
