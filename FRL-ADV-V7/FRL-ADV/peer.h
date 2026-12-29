// Second player: same CPU renderer and physics in a freestanding WASM module.
#define EXPORT(name) __attribute__((export_name(#name)))
EXPORT(assets) void *assets(void){return pack;}
static int webHeld;
EXPORT(boot) int boot(int course,int vehicleId,int second){
    webHeld=0;
    guest=second;
    initGame();
    if(!loaded||course<0||course>=NTRACKS||vehicleId<0||vehicleId>=24)return 0;
    track=course;model=vehicleId;
    if(!loadCar())return 0;
    mode=second==2?PRACTICE:LINK;guest=second==1;page=RACE;prepareScene();reset();return loaded;
}
EXPORT(tick) void *tick(int keys,float dt){
    update(keys,keys&~webHeld,dt);webHeld=keys;render();return frame;
}
EXPORT(sendPose) const char *sendPose(void){return position();}
EXPORT(acceptByte) void acceptByte(int c){linkByte(c);}
EXPORT(online) int online(void){return peerTTL>0;}
