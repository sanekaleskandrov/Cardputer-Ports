#include <string>
#include <queue>
namespace {
string folder;
FILE* film;
void pixels(FILE* f){
    static u16 frame[135][240];
    for(int y=0;y<135;y++)for(int x=0;x<240;x++)frame[y][x]=lcd(screen[y][x]);
    fwrite(frame,1,sizeof frame,f);
}
void frame(unsigned keys=0){
    tick(keys,.04f);assert(!error);
    if(film)pixels(film);
}
void run(int n,unsigned keys=0){while(n--)frame(keys);}
void tap(unsigned key){frame();frame(key);frame();}
void shot(const char* name){
    auto f=fopen((folder+"/"+name+".rgb").c_str(),"wb");assert(f);
    pixels(f);fclose(f);
}
void route(initializer_list<pair<float,float>> points){
    int start=driver;
    tap(Start);assert(mode==Drive);
    for(auto pt:points){
        int frames=0;
        while(mode==Drive && ++frames<540 && sq(player.x-pt.first)+sq(player.z-pt.second)>11){
            float diff=wrap(atan2f(pt.first-player.x,player.z-pt.second)-player.a);
            unsigned steer=abs(diff)<.083f?0:diff>0?Right:Left;
            if(abs(diff)>.65f)steer|=Brake;
            frame(steer);
            if(start==0&&step==88)shot("drive");
            if(start==1&&step==110)shot("traffic");
        }
    }
    if(driver!=start+1){
        printf("Missed trip %d: mode %d step %d pos %.2f %.2f target %.1f %.1f\n",
               start,mode,step,player.x,player.z,cars[start].gx,cars[start].gz);fflush(stdout);
    }
    assert(driver==start+1&&mode==Brief&&!saveError);
}
// A host-only driver uses a cost field for steering. It has no access to the
// previous cars' trajectories and must reach the gate using the input bits.
bool autoTrip(int strategy){
    constexpr int stride=280,size=stride*120;
    static int cost[size],next[size],risk[size];
    auto& c=cars[driver];
    auto index=[](float x,float z){return int(z+60)*stride+int(x+48);};
    int goal=index(c.gx,c.gz);
    for(int k=0;k<size;k++){
        float x=k%stride-47.5f,z=k/stride-59.5f;
        risk[k]=0;cost[k]=10000000;
        if(obstacle(x,z,c.flags))continue;
        risk[k]=10+(tile(x,z)==1?(strategy==3?50:6):0);
        for(int d:{1,2,3,4})for(int a:{-1,1})for(int b:{-1,1})
            if(blocked(tile(x+a*d,z+b*d),c.flags))risk[k]+=6-d;
        if(strategy==3)for(int d=1;d<=6;d++)for(int s:{-1,1})
            if(blocked(tile(x+s*d,z),c.flags)||blocked(tile(x,z+s*d),c.flags))risk[k]+=(7-d)*3;
    }
    priority_queue<pair<int,int>> q;
    next[goal]=goal;cost[goal]=0;q.push({0,goal});
    while(!q.empty()){
        auto [neg,k]=q.top();q.pop();if(-neg!=cost[k])continue;
        for(int d:{-281,-280,-279,-1,1,279,280,281}){
            int j=k+d;if(j<0||j>=size||!risk[j])continue;
            int n=cost[k]+risk[j]*(d%stride&&abs(d)>1?14:10);
            if(n<cost[j]){next[j]=k;cost[j]=n;q.push({-n,j});}
        }
    }
    int start=driver;
    perk=strategy==2?2:strategy==1||strategy==3?1:3;resetCar();launch();
    while(mode==Drive){
        int k=index(player.x,player.z);
        if(cost[k]>=10000000){
            int best=k;
            for(int d:{-281,-280,-279,-1,1,279,280,281})if(cost[k+d]<cost[best])best=k+d;
            if(best==k)return false;
            k=best;
        }
        float dx=0,dz=0;
        for(int i=0;i<12&&k!=goal;i++){
            k=next[k];dx=k%stride-47.5f-player.x;dz=k/stride-59.5f-player.z;
            if(dx*dx+dz*dz>=sq(strategy==1?4.5f:strategy==2?6.f:strategy==3?3.5f:8.f))break;
        }
        float delta=wrap(atan2f(dx,-dz)-player.a-turn*.08f);
        unsigned command=abs(delta)<.036f?0:delta>0?Right:Left;
        if(abs(delta)>(strategy==1?.17f:strategy==3?.22f:.34f))command|=Brake;
        physics(command);
        if(mode==Drive)physics(command);
    }
    return driver==start+1;
}
void playthrough(){
    int wins=0;
    for(int id=0;id<8;id++){
        practice=false;level=id;beginLevel(false);int total=0;
        while(driver<carCount){
            bool won=false;int current=driver;
            for(int strategy:{0,1,2,3}){
                if(autoTrip(strategy)){won=true;break;}
                assert(mode==Rewind);
            }
            if(!won){
                printf("Driver stuck %d/%d at %.1f %.1f\n",level+1,current+1,player.x,player.z);
                fflush(stdout);assert(won);
            }else{
                wins++;total+=game.length[current]-1;
                if(mode==Complete&&id==0){draw();shot("clear");}
                if(mode==Brief&&id==7&&driver==8){draw();shot("longstory");}
                assert(!saveError&&game.remaining>0&&game.done==driver);
                auto expected=checksum();restore();
                assert(game.level==id&&game.done==driver&&checksum()==expected);
            }
        }
        assert(mode==Complete);
        printf("District %d: %.1f s driving, %.1f s left\n",id+1,total*.1,game.remaining/50.);
    }
    assert(wins==125&&game.cleared==255);
    printf("Steering bot finished %d/125 on the clock, reloaded every checkpoint\n",wins);fflush(stdout);
}
}
int main(int argc,char** argv){
    folder=argv[1];
    auto f=fopen(DATA "TRIPS.SAV","rb");assert(f&&fread(simulation,1,sizeof simulation,f)==sizeof simulation);fclose(f);
    recording=fopen((folder+"/preview.pcm").c_str(),"wb");film=fopen((folder+"/preview.raw").c_str(),"wb");
    frame();assert(mode==Radio);shot("title");run(32);
    tap(Start);assert(mode==Brief&&driver==0);shot("brief");run(44);
    route({{82.5f,5},{109.5f,-3},{109.5f,-45}});
    run(27);tap(CameraKey);
    route({{145,21},{134,11},{131,0},{113,0},{109.5f,-45}});
    run(20);tap(CameraKey);
    route({{55.5f,5},{82.5f,-3},{82.5f,-45}});
    run(20);tap(Action);assert(mode==Replay);run(62);shot("replay");run(75);
    if(mode==Replay)tap(Pause);
    assert(game.done==3);
    auto hash=checksum();restore();assert(game.done==3&&checksum()==hash);
    simulation[game.bank][514]^=8;restore();assert(game.done==2);
    simulation[game.bank^1][514]^=8;restore();assert(game.done==3);
    beginLevel(true);
    tap(Start);run(11);tap(Pause);assert(mode==Paused);shot("pause");
    int old=step;run(12);assert(step==old);tap(Pause);
    int remaining=game.remaining;tap(Reset);run(18);
    assert(mode==Brief&&game.remaining==remaining-50&&step==0);
    tap(Pause);tap(Brake);tap(Right);tap(Start);assert(practice&&level==1);
    run(18);tap(Start);run(80);shot("city");tap(CameraKey);shot("close");run(45);shot("bridge");
    run(30);tap(CameraKey);tap(Pause);tap(Gas);tap(Start);assert(mode==Radio&&game.done==3&&game.level==0);
    fclose(film);film=nullptr;fclose(recording);recording=nullptr;
    printf("Three trips on steering inputs, replay, pause, rewind, practice, journal and torn save fallback passed\n");
    int trips=0;
    for(int id=0;id<8;id++){
        practice=true;level=id;beginLevel(false);assert(!error);
        for(driver=0;driver<carCount;driver++){
            resetCar();auto& c=cars[driver];trips++;
            assert(!obstacle(player.x,player.z,c.flags)&&!obstacle(c.gx,c.gz,c.flags));
            auto a=unpackPose(packPose(player));assert(abs(player.x-a.x)<.04f&&abs(player.z-a.z)<.04f);
            draw();
            for(Pose point:{player,Pose{c.gx,c.gz,0}}){
                auto marker=view.project(point.x,0,point.z);
                assert(marker.x>=7&&marker.x<=233&&marker.y>=24&&marker.y<=114-story(c.story,false));
            }
            launch();physics(0);assert(mode==Drive);
            for(bool close:{true,false}){
                wide=close;draw();
                auto q=view.project(player.x,altitude(player,driver),player.z);
                assert(q.x>=8&&q.x<=232&&q.y>=8&&q.y<=127);
            }
            if((id==2&&driver==6)||(id==4&&driver==1)||(id==7&&driver==0)){
                draw();shot(id==2?"boat":id==4?"night":"future");
            }
        }
    }
    assert(trips==125);
    level=0;beginLevel(false);launch();player.x=bonus[10].x;player.z=bonus[10].z;
    bonus[10].first=1;physics(0);assert(earned==4);int ticks=clockTicks;physics(0);assert(clockTicks==ticks);
    game.length[0]=4;ghosts.frame[0][0]=packPose({82,0,0});ghosts.frame[0][1]=packPose({84,0,0});
    assert(abs(replay(0,2).x-82.8f)<.01f);
    driver=1;resetCar();launch();step=39;game.length[0]=12;player={80,0,0};
    ghosts.frame[0][8]=ghosts.frame[0][9]=packPose(player);physics(0);assert(damage);
    resetCar();launch();for(int i=0;i<1995;i++)physics(Left);
    assert(mode==Rewind&&game.length[driver]==limit);
    resetCar();practice=false;launch();clockTicks=1;physics(0);assert(mode==TimeUp);
    assert(boundKeys((1ULL<<30)|(1ULL<<41))==(Left|Start));
    printf("125 vehicle starts and destinations, clock pickups, ghost impact, timeout and max path length passed\n");
    playthrough();
    return 0;
}
