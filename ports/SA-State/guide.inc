// Paths are for navigation only. Success conditions are evaluated at the target.
struct Guide {u32 n;int16_t pt[384][2];} path;
int routeId=-1,closest;
constexpr int lateGuides=58368+192*192*512;
float leader;
Point at(int i){
    i=clamp(i,0,int(path.n)-1);
    return {path.pt[i][0]*.5f,path.pt[i][1]*.5f};
}
void guidance(float dt){
    int id=stage==HOME?0:stage==UNDERPASS?1:stage==GROVE?2:stage==BARBER||stage==BACK?3:
           stage==BDUP?4:stage==DEALER?5:stage==DEN?6:stage==HOMEWARD?7:stage==ORDER?8:
           stage==TAIL||stage==DROP_CREW?9:stage==DROP_SMOKE?10:stage==EMMET?11:
           stage==SMOKE_HOME?12:stage==BINCO?13:stage>=ROLLIN&&stage<=GETAWAY?14+stage-ROLLIN:
           stage==ESCAPE?22:stage>=SEVILLE&&stage<ESCAPE?21:
           stage==WILLOW?23:stage==UNITY?24:stage==LSPD?25:stage==FREDDY?26:
           stage==BIKE_CHASE?27:stage==BURGER?28:stage==JEFFERSON?29:stage==RUNNER?30:-1;
    if(id!=routeId){
        routeId=id;path.n=0;leader=0;
        if(id>=0){
            int offset=id>=21?lateGuides+(id-21)*2048+(id>=23?1024:0):id*2048;
            if(!readAt(travel,offset,&path,sizeof path)||path.n<2||path.n>384){path.n=0;fault="ROUTES.BIN";}
        }
    }
    if(!path.n)return;
    float best=1e9f;
    for(unsigned i=0;i<path.n;i++){
        auto p=at(i);float d=range(p.x,p.y);
        if(d<best){best=d;closest=i;}
    }
    if(id==1||id==2){
        // The group rides ahead, slowing down if CJ falls behind.
        leader=clamp(leader+dt*(leader>closest+4?.18f:2.1f),float(closest+1),float(closest+6));
    }
}
