// All cursors count 16 kHz samples. Scratch is available after rendering the HUD.
struct Channel {
    u32 start,len,loop,pos;
    int id;
    void play(int clip){
        pos=0;id=clip;
        if(id&&(!readAt(effects,512+12*id,this,12)||!len||len>160000||loop>=len)){
            id=0;fault="EFFECT INDEX";
        }
    }
    void mix(int* sum,int n,int gain,int step=256,bool repeat=false){
        if(!id)return;
        auto buf=reinterpret_cast<int16_t*>(depth[20]);
        int count=((pos&255)+(n-1)*step)/256+1;
        int done=0;
        // Even the shortest horn is read just once per period, then tiled in RAM.
        unsigned off=pos>>8;
        while(done<count){
            int amount=min(count-done,int(len-off));
            if(!readAt(effects,start+2*off,buf+done,amount*2)){fault="EFFECT READ";return;}
            done+=amount;
            if(!repeat||done==count)break;
            if(off<=loop){
                int span=len-loop;
                for(;done<count;done++)buf[done]=buf[done-span];
                break;
            }
            off=loop;
        }
        for(int i=0,k=pos&255;i<n&&k/256<done;i++,k+=step)sum[i]+=buf[k/256]*gain;
        pos+=n*step;
        if(repeat){while(pos>=len*256)pos-=(len-loop)*256;}
        else if(pos>=len*256)id=0;
    }
};
Channel motorFx,environment,oneShot;
void audio(unsigned keys,float dt,bool menu=false){
    static int modelId,foot;
    static u8 carSound[2];
    static float steps;
    if(menu&&keys)effect=keys&Start?6:keys&(Pause|Map)?7:5;
    if(!menu){
        if(reloadDelay>0&&(reloadDelay-=dt)<=0&&!effect)effect=23;
        if(!effect&&bump>0)effect=bump<=.08f?19:driving?9+(int(timeGame)&1):26;
        if(!effect&&ding>0)effect=8;
        if(!driving&&speed&&jump==0){
            steps-=fabsf(speed)*dt;
            if(steps<=0){
                steps=fabsf(speed)>3?1.38f:.86f;
                if(!effect&&!oneShot.id)effect=1+(foot^=1)+2*(room>=0);
            }
        }else steps=0;
        bump=ding=0;
    }
    if(menu&&!effect&&!oneShot.id)return;
#ifdef __XTENSA__
    if(!::FX::canMix())return;
#endif
    int n=clamp(int(dt*16000),160,1280);
    auto sum=reinterpret_cast<int*>(depth);
    auto pcm=reinterpret_cast<int16_t*>(depth[20]);
    memset(sum,0,n*sizeof(int));
    if(effect){oneShot.play(effect);effect=0;}
    int take=0;
    bool speech=!menu&&talking>=0;
    bool contest=!menu&&stage==BOUNCE;
    if(!menu){
        if(driving&&modelId!=active.id){
            modelId=active.id;
            if(!readAt(effects,4+2*(modelId-400),carSound,2)){fault="CAR SOUND";return;}
        }
        float rev=clamp(motorState.rev,0.f,1.f);
        int engine=driving&&!contest&&vehicleHP&&(active.kind!=2||fabsf(speed)>1)?carSound[0]:0;
        int ambient=driving&&(keys&Horn)?carSound[1]:
            driving&&active.kind<2&&(keys&Hand)&&fabsf(speed)>6?13:
            stars&&room<0?25:rain>.3f&&room<0?24:0;
        if(engine!=motorFx.id)motorFx.play(engine);
        if(ambient!=environment.id)environment.play(ambient);
        if(options[1]){
            motorFx.mix(sum,n,speech?2:4+int(rev*3),188+int(rev*240),true);
            environment.mix(sum,n,ambient==24?2:ambient==25?3:9,256,true);
        }
        if(contest){
            if(!readAt(effects,songStart+2*int(pursuit),pcm,n*2)){fault="BEATS READ";return;}
            for(int i=0;i<n;i++)sum[i]+=pcm[i]*10;
        }
        if(speech){
            take=min(n,int(line.count-spoken));
            if(!readAt(voices,line.offset+10240+spoken*2,pcm,take*2)){talking=-1;notice("SPEECH READ");return;}
            for(int i=0;i<take;i++)sum[i]+=pcm[i]*15;
        }
    }
    oneShot.mix(sum,n,speech?5:oneShot.id<=4?5:12);
    for(int i=0;i<n;i++)samples[i*2]=samples[i*2+1]=options[1]?clamp(sum[i]/16,-32768,32767):0;
    if(effectSamples(samples,n)){
        if(contest)pursuit+=n;
        if(speech){
            spoken+=take;
            if(spoken>=line.count)startLine(line.left>1?talking+1:-1);
        }
    }
}
