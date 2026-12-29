// Points 0..11 match the two sides of the exported Unity pose. 12 and 13 are
// the ends of the shins, used to keep the feet on the pegs and to resolve falls.
struct Point {
    float x,y,oldX,oldY,homeX,homeY,span,rest;
};
struct Body {
    Point joint[14];
    int pose;
};
static Body bodies[2];
constexpr int8_t parent[]={5,0,5,2,3,-1,5,5,7,5,9,10,1,8};
constexpr int8_t order[]={6,0,1,12,2,3,4,7,8,13,9,10,11};
static float direction(const Point& a,const Point& b){return atan2f(b.y-a.y,b.x-a.x);}
static void rigBody(int who){
    auto& body=bodies[who];
    body.pose=who?run.pillion+10:run.pose;
    auto bones=rig.poses[body.pose];
    for(int j=0;j<14;j++){
        auto& p=body.joint[j];
        auto& b=bones[j<12?j:parent[j]];
        p.x=b.x*.001f;p.y=b.y*.001f;
        if(j>=12){
            p.x+=.99f*sinf(b.rot*.001f);
            p.y-=.99f*cosf(b.rot*.001f);
        }
        p.homeX=p.oldX=p.x;p.homeY=p.oldY=p.y;
    }
    for(auto j:order){
        auto& b=body.joint[j];
        auto& a=body.joint[parent[j]];
        b.span=sqrtf(sq(b.x-a.x)+sq(b.y-a.y));
        b.rest=direction(a,b);
    }
}
static float swing(const Body& body,int j){
    auto& p=body.joint[j];
    return angle(direction(body.joint[parent[j]],p)-p.rest);
}
static float rotation(const Body& body,int j){
    constexpr int8_t ends[]={1,12,3,4,4,6,6,8,13,10,11,11};
    float a=swing(body,ends[j]);
    if(j==6){
        auto& h=body.joint[j];
        a+=limit((h.x-h.oldX)*-4.f,-.0873f,.0873f);
    }
    return a;
}
static void constrain(Body& body,bool falling){
    for(auto j:order){
        auto& a=body.joint[parent[j]];auto& b=body.joint[j];
        float x=b.x-a.x,y=b.y-a.y;
        float f=b.span/sqrtf(x*x+y*y+.000001f);
        float dx=x*(1-f),dy=y*(1-f);
        if(falling&&j!=6){
            // Limit the relative turning of each pair around the posed rest angle.
            int base=parent[j]==5?6:parent[j];
            float ref=swing(body,base)+b.rest;
            float delta=angle(atan2f(y,x)-ref);
            constexpr int8_t limits[]={67,100,85,90,64,0,5,67,100,85,90,64,75,75};
            float bound=limits[j]*(pi/180.f);
            if(fabsf(delta)>bound){
                float t=ref+limit(delta,-bound,bound);
                dx=x-b.span*cosf(t);dy=y-b.span*sinf(t);
            }
        }
        float aShare=parent[j]==5?.22f:.5f;
        if(!falling&&(j==4||j==11||j>=12))aShare=.92f;
        a.x+=dx*aShare;a.y+=dy*aShare;
        b.x-=dx*(1-aShare);b.y-=dy*(1-aShare);
    }
}
static void riding(float accel,float impulse,float torque,int lean){
    for(int who=0;who<=profile.passenger;who++){
        auto& b=bodies[who];
        float inertia=1.f+.06f*(profile.people[who].weight-2)+.18f*who;
        float pull=limit(-accel*.012f+torque*.005f-.15f*lean-.055f*sinf(run.pitch),-.33f,.33f);
        for(int j=0;j<14;j++){
            auto& p=b.joint[j];
            int k=j>6?j-7:j;
            bool fixed=k==4||j>=12;
            float weight=fixed?0.f:k==6?1.f:k==5||k==2?.69f:k==3?.37f:.22f;
            float targetX=p.homeX+weight*pull*inertia;
            float targetY=p.homeY-weight*limit(fabsf(pull)*.32f+run.shock[0].travel*.6f,-.08f,.21f);
            float rate=fixed?.74f:(k==6?.025f:.044f)/inertia;
            float damping=fixed?.05f:.76f;
            float dx=(p.x-p.oldX)*damping+(targetX-p.x)*rate;
            float dy=(p.y-p.oldY)*damping+(targetY-p.y)*rate-impulse*weight*.0035f;
            p.oldX=p.x;p.oldY=p.y;
            p.x+=dx;p.y+=dy;
        }
        constrain(b,false);
    }
}
static void releaseRiders(){
    float a=chassisAngle(),c=cosf(a),s=sinf(a);
    for(int who=0;who<=profile.passenger;who++){
        auto& body=bodies[who];
        for(auto& p:body.joint){
            float u=p.x-rearU(),v=p.y+frameLift();
            float x=c*u-s*v,y=s*u+c*v;
            float vx=limit(run.v*.45f,0.f,11.f)+(who?-1.f:0)-y*run.omega;
            float vy=limit(run.vy+x*run.omega,-10.f,5.f);
            p.x=x;p.y=y;p.oldX=x-vx/120;p.oldY=y-vy/120;
        }
    }
}
static void fallStep(){
    run.fall+=1.f/120;
    for(int who=0;who<=profile.passenger;who++){
        auto& body=bodies[who];
        for(auto& p:body.joint){
            float vx=limit((p.x-p.oldX)*.997f,-.14f,.14f);
            float vy=limit((p.y-p.oldY)*.997f,-.18f,.18f);
            p.oldX=p.x;p.oldY=p.y;
            p.x+=vx;p.y+=vy-gravity*step*step;
        }
        for(int i=0;i<4;i++){
            constrain(body,true);
            for(int j=0;j<14;j++){
                auto& p=body.joint[j];
                float floor=height(run.fallX+p.x)-run.fallY+(j==6?.4f:j==5?.29f:.13f);
                if(p.y<floor){
                    p.oldX=mix(p.oldX,p.x,.16f);
                    p.oldY=floor+limit((p.y-p.oldY)*.22f,-.04f,0.f);
                    p.y=floor;
                }
            }
        }
    }
}
