// Pack vertices: 11/10/11 position bits + UV8. Each batch has local u8 indices.
static void triangles(const uint8_t *v,const uint8_t *f,int nt,int mat,int color);
static void deform(float *x,float *y,float *z){
    if(*y>1.17f)return;
    for(int i=0;i<4;i++){
        float crush=damage.crush[i];if(!crush)continue;
        float sign=(i==0||i==3)?1:-1;
        float *axis=i<2?z:x;
        float edge=*axis*sign-(i<2?1.13f:.28f);
        if(edge<0)continue;
        float d=(i<2?*x:*z)-damage.offset[i];
        float amount=crush*minf(1,edge*1.6f)*maxf(0,1-.48f*d*d)*minf(1,(1.17f-*y)*2.5f);
        *axis-=sign*amount;
        *y+=amount*(*y>.45f?.31f:-.19f);
    }
}
static void drawPart(int slot,int side,int wheel,int glass){
    bool cast=slot==SLOTS;
    const uint8_t *p=cast?ground:part[slot],*end=p+(cast?CAST_MESH:fitted[slot].bytes);
    const int8_t *motion=(const int8_t*)ground+CAST_MESH;
    if(cast)p+=2080;
    if(slot==MODEL)p+=19632;
    if(slot==MOTOR)p+=144;
    float sa=sn(car.yaw),ca=cs(car.yaw);
    bool player=page==RACE&&!opponent&&!loose;
    float floor=0;
    if(loose){sa=sn(loose->yaw);ca=cs(loose->yaw);floor=height(loose->x,loose->z);}
    bool dangling=player&&(slot==CHARM||slot==RING);
    float ax=0,az=0;
    if(dangling){
        Pendulum *p=damage.swing[slot==RING];ax=p[0].angle;az=p[1].angle;
    }
    bool brake=car.keys&(BRAKE|HAND);
    bool inside=page==GARAGE&&section==3;
    float spin=(wheel&1)?car.wheel:car.rear,turn=(wheel&1)?car.lock:0;
    if(slot==CALIPER||slot==DAMPER)spin=0;
    if(slot==STEERING)spin=car.lock*5;
    float sw=sn(spin),cw=cs(spin),st=sn(turn),ct=cs(turn);
    // Rotate around the hub axis; the dish and the mounting boss keep their depth.
    if(slot==STEERING&&(reverseHub[model]&(1u<<tune[STEERING]))){sw=-sw;cw=-cw;}
    while(p<end){
        int mat=p[0],nv=p[1],nt=p[2],color=p[4]+256*p[5];
        const uint8_t *v=p+6,*faces=v+nv*6;
        p=faces+4*nt;
        if((mat==WIN||mat==LENS)!=glass||(mat==STOP&&!brake)||(mat==UNLIT&&brake)||
           (mat==REVERSE&&car.speed>=0)||(mat==HEADON&&!car.lamps)||(mat==HEADOFF&&car.lamps))continue;
        if(inside&&(mat==DRIVER||mat==WIN||mat==PAINT))continue;
        if(page==HOME&&mat==DRIVER&&!cast)continue;
        if(cast&&mat==SEAT)color=1;
        float w1=0,w2=0;
        if(cast){
            float t=1-cs(phase*(mat==DRIVER?1:12));
            w2=maxf(0,t-1)/320;w1=minf(t,2-t)/320;
        }
        if(slot==RIM)color=paints[tune[RIM_COLOR]];
        for(int i=0;i<nv;i++,v+=6){
            uint32_t bits=v[0]|(v[1]<<8)|(v[2]<<16)|((uint32_t)v[3]<<24);
            float x=((int)(bits&2047)-1024)/320.f,y=((int)((bits>>11)&1023)-180)/320.f;
            float z=((int)(bits>>21)-1024)/320.f;
            V a;
            if(slot>=RIM&&slot<=LUG){
                if(slot==RIM){float scale=1+.064f*tune[RIM_SIZE];x*=scale;y*=scale;}
                if(slot==LUG){
                    x+=.05f*sn(wheel/2*1.256637f);y+=.05f*cs(wheel/2*1.256637f);z+=.144f;
                }
                a=wheelPoint(x,y,z,side,wheel&1,sw,cw,st,ct,sa,ca);
            }else{
                if(dangling){
                    float pivot=slot==CHARM?1.205f:.015f;
                    float depth=slot==CHARM?.12f:0;
                    float h=y-pivot,d=z-depth;
                    y=h*cs(az)+d*sn(az);z=depth+d*cs(az)-h*sn(az);
                    h=y;y=pivot+h*cs(ax)+x*sn(ax);x=x*cs(ax)-h*sn(ax);
                }
                if(slot==WING&&fitted[slot].flags==1){y+=anchor(4);z+=anchor(5);}
                if((slot==4||slot==5)&&fitted[slot].flags==2){y+=.44f;z+=slot==4?1.8f:anchor(5);}
                if(slot==HOOK){x+=.43f;y+=.42f;z=1.96f-z;}
                if(slot==RING){x+=.56f;y+=.34f;z+=anchor(5)-.14f;}
                if(slot==PLATE)z+=anchor(5)+1.86f;
                if(cast){
                    x+=motion[0]*w1+motion[3]*w2;
                    y+=motion[1]*w1+motion[4]*w2;
                    z+=motion[2]*w1+motion[5]*w2;
                    motion+=6;
                }else if(mat==DRIVER||(slot>=CHAIR&&slot<=CHARM)){
                    if(model==1&&mat==DRIVER)y-=.085f;
                    if(slot==CHAIR)x+=side*.4f;
                    if(slot==STEERING||slot==SPEEDO){
                        const int16_t *loc=columns[model]+(slot==SPEEDO?3:0);
                        if(slot==STEERING){
                            float h=y*cw-x*sw;x=x*cw+y*sw;
                            y=.975f*h-.222f*z;z=.222f*h+.975f*z;
                        }
                        x+=loc[0]*(tune[DRIVE_SIDE]?-.001f:.001f);y+=loc[1]*.001f;z+=loc[2]*.001f;
                    }else{
                        y+=anchor(6);z+=anchor(7);
                        if(tune[DRIVE_SIDE])x=-x;
                    }
                }
                if(loose){
                    x-=loose->px;z-=loose->pz;
                    a=world(loose->x+ca*x+sa*z,floor+loose->y+(y-loose->py)*maxf(.42f,1-loose->age),loose->z+ca*z-sa*x);
                }else{
                    if(player&&slot<RIM&&mat!=DRIVER)deform(&x,&y,&z);
                    y+=carY+(cast?0:.025f+car.roll*x+car.pitch*z-.02f*tune[LOWER]);
                    a=world(car.x+ca*x+sa*z,y,car.z+ca*z-sa*x);
                }
            }
            masks[i]=a.z<nearZ;
            if(!masks[i])vertices[i]=project(a);
        }
        triangles(faces-6*nv,faces,nt,mat,color);
    }
}
static void drawDebris(void){
    layerCount=0;
    for(int i=0;i<5;i++){
        Debris *p=damage.piece+i;
        if(!p->slot||p->age>=9)continue;
        V v=world(p->x,carY+p->y,p->z);
        if(v.z<-.6f||v.z>45||absf(v.x)>v.z*.8f+2)continue;
        loose=p;drawPart(p->slot,0,0,0);loose=NULL;
    }
}
static void vehicle(void){
    float sa=sn(car.yaw),ca=cs(car.yaw);
    decalS=s*ca-c*sa;decalC=c*ca+s*sa;
    decalZ=(camX-car.x)*sa+(camZ-car.z)*ca;
    decalX=(camX-car.x)*ca-(camZ-car.z)*sa;
    layerCount=0;
    for(int i=0;i<LAYERS;i++)if(layers[i].id){
        float scale=decalSize[i]/(.1f+.05f*layers[i].size),angle=layers[i].angle*PI/36;
        rotC[i]=scale*cs(angle);rotS[i]=scale*sn(angle);
        layerCount=i+1;
    }
    mesh(&s13);
    bool inside=page==GARAGE&&section==3,engineView=page==GARAGE&&section==4;
    if(!inside)for(int side=-1;side<=1;side+=2)for(int front=0;front<2;front++){
        accessory(0,side,front);
        accessory(1,side,front);
        // Keep the entire tyre silhouette. From the far side the chassis
        // occludes the rim and brake, except when steering exposes them.
        if(SCALE==1&&page==RACE&&side*decalX<.45f&&(!front||absf(car.lock)<.09f))continue;
        accessory(2,side,front);
        for(int i=RIM;i<=DAMPER;i++)drawPart(i,side,front,0);
        if(page==GARAGE||car.view==3)for(int i=0;i<5;i++)drawPart(LUG,side,front+2*i,0);
    }
    for(int pass=0;pass<2;pass++)for(int j=0;j<SLOTS;j++){
        if((j>=RIM&&j<=LUG)||(j>=DECAL&&j<=KIT)||!fitted[j].bytes)continue;
        if(page==RACE&&!opponent&&damage.missing){
            int attached=j==RING||j==PLATE?5:j==HOOK?4:j;
            if(attached<21&&(damage.missing&(1u<<attached)))continue;
        }
        if(inside&&j&&!(j>=CHAIR&&j<=CHARM)&&j!=17)continue;
        if(j>=MOTOR&&!engineView)continue;
        if(j==6&&engineView)continue;
        if(pass&&j>=RIM)continue;
        drawPart(j,-1,0,pass);
        if(j==CHAIR)drawPart(j,1,0,pass);
    }
}
