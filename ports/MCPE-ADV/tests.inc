#include <string>
std::string output;
FILE* film;
void frame(FILE* f){
    u16 buf[W];
    for(auto& row:screen){
        for(int i=0;i<W;i++)buf[i]=lcd(row[i]);
        assert(fwrite(buf,2,W,f)==W);
    }
}
void shot(const char* label){
    auto file=fopen((output+"/"+label+".rgb").c_str(),"wb");assert(file);frame(file);fclose(file);
}
void run(unsigned key,int n=1){
    for(int i=0;i<n;i++){
        tick(key,.04f);assert(!error);
        if(film)frame(film);
    }
}
void press(unsigned key){run(0);run(key);}
void typeSeed(const char* s){
    constexpr char keys[]=" 1234567890-= " " qwertyuiop[]\\" "  asdfghjkl;' " "   zxcvbnm,./ ";
    for(;*s;s++){
        auto hit=strchr(keys,*s);assert(hit);
        run(boundKeys(0));run(boundKeys(1ULL<<(hit-keys)));
    }
    run(boundKeys(0));
}
void seedTest(){
    assert(parseSeed("-2147483648")==0x80000000u && parseSeed("2147483647")==0x7fffffffu);
    assert(parseSeed("abc")==96354 && parseSeed("0")==0);
    chooseWorld(2,false);press(Down);press(Okay);typeSeed("pocket-adv");shot("seed");
    press(Okay);press(Okay);assert(state==Playing && p.seed==parseSeed("pocket-adv"));
    float x=p.x,z=p.z;assert(fits(x,p.y,z,.295f,1.79f) && (x!=128.5f||z!=128.5f));
    assert(strcmp(p.seedText,"pocket-adv")==0);shot("custom");
    static u8 snapshot[sizeof vox];memcpy(snapshot,vox,sizeof vox);
    resumeGame();assert(!strcmp(p.seedText,"pocket-adv") && !memcmp(snapshot,vox,sizeof vox));
    respawn();assert(x==p.x && z==p.z);
    chooseWorld(2,true);press(East);press(Okay);press(Down);press(Okay);typeSeed("-2026");
    press(Okay);press(Okay);assert(p.seed==u32(-2026) && strcmp(p.seedText,"-2026")==0);
    assert(memcmp(snapshot,vox,sizeof vox));
    printf("Seed input via physical key map, signed range, text, reproducibility, saves and respawn passed\n");
}
void modelTest(){
    const char* shots[]={"pig","cow","sheep","chicken","zombie"};
    for(int k=0;k<5;k++){
        p.x=126.5f;p.z=127.5f;p.yaw=-.32f;p.pitch=k==3?-.54f:-.31f;camera();
        memset(mobs,0,sizeof mobs);spawnMob(0,k,125,130);assert(mobs[0].hp);
        mobs[0].yaw=2.17f;mobs[0].walk=.41f;
        if(k==3){mobs[0].z-=1;mobs[0].x+=.32f;}
        aim();noticeTime=0;draw();shot(shots[k]);
    }
}
void chunkTest(){
    // Straddle both seams with blocks that require the extended material
    // table. Move far enough to evict all four chunks from their ring slots.
    int ids[]={Brick,Glass,TNT,Torch};
    for(int i=0;i<4;i++)assert(change(127+i%2,41,127+i/2,ids[i]));
    assert(save());
    p.x=p.z=135.9f;streamWorld();int before=chunkLoads;
    p.x=p.z=136.1f;streamWorld();
    assert(pendingChunks==6 && chunkLoads==before+1);
    for(int i=0;i<6;i++)streamWorld();
    assert(!pendingChunks && chunkLoads==before+7);
    for(int j=0;j<2;j++)for(int i=0;i<=105;i++){
        p.x=p.z=136+(j?105-i:i)*.69f;
        p.y=37+(j?105-i:i)*.31f;
        before=chunkLoads;streamWorld();
        assert(chunkLoads<=before+1);
        assert(resident(int(p.x),int(p.y),int(p.z)));
        if(!j && i==105)assert(!resident(128,41,128));
    }
    for(int i=0;i<16;i++)streamWorld();
    assert(!pendingChunks);
    for(int i=0;i<4;i++)assert(block(127+i%2,41,127+i/2)==ids[i]);
    static u8 snapshot[sizeof vox];memcpy(snapshot,vox,sizeof vox);streamWorld(true);
    assert(memcmp(snapshot,vox,sizeof vox)==0);
    resumeGame();
    for(int i=0;i<4;i++)assert(block(127+i%2,41,127+i/2)==ids[i]);
    printf("Chunk streaming: diagonal boundary 7 loads, 1 per step; eviction, vertical sections, cold rebuild and save passed\n");
}
int main(int argc,char** argv){
    assert(argc==2);output=argv[1];
    auto key=[](int row,int col){return boundKeys(uint64_t(1)<<(14*row+col));};
    assert(key(3,3)==Fly && key(3,4)==Sneak && key(3,5)==Craft);
    assert(key(1,2)==Up && key(2,5)==Dig && key(2,6)==Build && key(2,13)==Okay);
    for(int i=0;i<3;i++){
        std::string name=DATA "WORLD"+std::to_string(i+1)+".SAV";
        FILE* f=fopen(name.c_str(),"rb");assert(f);
        assert(fread(hostSave[i],1,sizeof hostSave[i],f)==sizeof hostSave[i]);fclose(f);
    }
    film=fopen((output+"/preview.raw").c_str(),"wb");recording=fopen((output+"/preview.pcm").c_str(),"wb");
    assert(film && recording);run(0,20);shot("title");
    press(Okay);run(0,8);press(Okay);press(Up);press(Up);run(0,9);shot("create");press(Okay);
    assert(state==Playing && !p.creative);run(0,42);shot("survival");
    printf("Spawn %.2f %.2f %.2f, target %d %d %d block %d\n",p.x,p.y,p.z,target.x,target.y,target.z,target.b);
    assert(target.b==Log);run(Dig,27);shot("mining");run(Dig,17);run(0,10);
    assert(p.items[Log]==1 && block(128,34,132)==Air);
    press(Craft);assert(state==Recipes);run(0,15);shot("craft");
    for(int i=1;i<=4;i++){press(East);assert(category(focus)==i%4);}
    press(Okay);run(0,8);
    assert(p.items[Plank]==4);press(Craft);run(0,9);run(LookD,12);run(0,8);
    run(Build);run(0,10);assert(p.items[Plank]==3);
    run(LookU,13);run(LookW,12);run(0,10);shot("animals");
    run(LookE,29);run(0,16);shot("lake");
    run(Up,20);run(Up|Hop,14);run(0,14);press(Pause);assert(state==Paused);shot("pause");press(Down);press(Okay);
    assert(state==Title);press(Okay);press(Down);shot("worlds");press(Okay);press(Okay);press(Up);press(Up);press(Okay);
    assert(state==Playing && p.creative);run(0,5);
    press(key(0,9));press(Build);run(0,9);assert(target.b==TNT);
    press(Interact);assert(fuse>0);run(Down,10);run(0,35);shot("tnt");run(0,19);shot("blast");
    assert(block(128,34,131)==Air && p.hp==20);run(0,8);
    press(key(0,7));press(key(3,3));run(Hop|LookE,21);run(Hop|LookD,11);
    run(Up,19);run(0,7);shot("creative");press(Bag);run(0,14);shot("inventory");press(Okay);
    assert(held()==StonePick);run(0,6);
    run(LookW,12);run(Up,22);run(LookD,5);run(0,12);shot("flight");
    fclose(film);fclose(recording);film=recording=nullptr;
    assert(p.flying);assert(save());run(0,12);shot("pickaxe");
    press(Pause);press(Up);press(Okay);assert(state==Options);shot("options");press(Pause);press(Pause);
    assert(state==Playing);
    memset(slots,0,sizeof slots);scan();
    assert(slots[0].serial && slots[1].serial && !slots[2].serial);
    slot=0;resumeGame();assert(!p.creative && p.items[Plank]==3 && p.edits>=2);
    assert(block(128,34,132)==Air);
    p.z=200;streamWorld();p.z=128;streamWorld();
    assert(block(128,34,132)==Air);assert(change(128,34,132,Glass));
    assert(save());int bank=slots[slot].bank;
    hostSave[0][bank][512]^=255;
    memset(slots,0,sizeof slots);scan();assert(slots[slot].bank!=bank);resumeGame();
    assert(block(128,34,132)==Air);
    printf("Survival mine, craft, place, creative flight, streaming, save/reload and torn save fallback passed\n");
    respawn();p.yaw=0;run(Up,30);assert(p.z<131.71f && fits(p.x,p.y,p.z,.295f,1.79f));
    run(Hop,6);assert(p.y>34);run(0,16);
    p.time=.77f;run(0,3);shot("night");
    assert(change(129,33,131,Torch));run(0,3);shot("torch");assert(lightCount==1);
    hurt(20);assert(state==Dead);press(Okay);assert(state==Playing && p.hp==20);
    assert(change(128,33,130,Bench));give(Plank,3);give(Stick,2);crafting();focus=4;make();
    assert(p.items[WoodPick]==1);
    assert(change(128,33,130,TNT));explosive={128,33,130};blast();assert(block(128,33,130)==Air);
    printf("Wall, jump, night, death, respawn, table recipes and TNT passed\n");
    seedTest();
    slot=2;creative=true;newSeed=3032;strcpy(seedInput,"3032");newGame();p.flying=1;
    modelTest();newGame();p.flying=1;
    chunkTest();newGame();p.flying=1;
    for(int q=0;q<3;q++){
        quality=q;distance=24;
        p.x=.35f;p.z=255.6f;p.y=120;p.yaw=-.48f;p.pitch=-1.52f;streamWorld(true);
        run(Up,9);assert(p.x>=.295f && p.z<255.71f);
        p.x=255.65f;p.z=.35f;p.y=65;p.yaw=2.4f;p.pitch=1.5f;streamWorld(true);
        run(Up,9);assert(p.x<255.71f && p.z>=.295f);
    }
    p.x=p.z=128.5f;p.y=37;streamWorld(true);
    for(int y=40;y<44;y++)for(int x=112;x<144;x++)for(int z=112;z<144;z++)
        assert(change(x,y,z,Brick));
    assert(p.edits==editMax && !change(126,46,129,Glass));
    assert(save());scan();resumeGame();assert(p.edits==editMax && block(143,43,143)==Brick);
    printf("World boundaries at all graphics settings and 4096 edits with reload passed\n");
}
