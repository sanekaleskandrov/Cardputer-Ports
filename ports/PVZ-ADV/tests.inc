#include <string>
namespace {
string folder;
FILE* film;
void capture(FILE* f){
    static u16 frame[135][240];
    for(int y=0;y<135;y++)for(int x=0;x<240;x++)frame[y][x]=lcd(screen[y][x]);
    fwrite(frame,1,sizeof frame,f);
}
void shot(const char* name){
    draw();auto f=fopen((folder+"/"+name+".rgb").c_str(),"wb");assert(f);capture(f);fclose(f);
}
void frame(unsigned keys=0){tick(keys,.04f);assert(!error);if(film)capture(film);}
void tap(unsigned key){frame(key);frame();}
void run(int n){while(n--)frame();}
void advance(int ticks){for(int i=0;i<ticks&&page==Play;i++)step();}
void putCard(int id,int r,int c){
    for(int i=0;i<b.slots;i++)if(cardId(i)==id){
        b.slot=i;b.row=r;b.col=c;controls(Go);return;
    }
}
void checkSaves(){
    setup(Quick,24);controls(Grab);advance(155);
    auto old=b.ticks;
    controls(Pause);controls(Down);controls(Go);
    assert(page==Home&&user.resume&&!saveError);
    restore();controls(Go);assert(page==Play&&b.ticks==old&&b.level==24);
    advance(80);save();int newer=activeBank;
    saves[newer][600]^=1;restore();assert(b.ticks==old&&activeBank!=newer);
    saves[newer][600]^=1;restore();assert(b.ticks==old+80&&activeBank==newer);
    user.resume=false;
}
void checkAnimation(){
    // Read every frame through the target's actual cache, including large
    // frames that overlap several previously occupied sectors on ring wrap.
    unsigned long long bytes=0;int strips=0,total=0;
    static u16 expected[cacheBlocks*256];
    auto file=fopen(DATA "MOTION.BIN","rb");assert(file);
    for(int id=0;id<effectEnd;id++){
        assert(readDirectory(id)&&directory.strip[0].count&&directory.strip[31].count);
        bool visible=false;
        for(int slot=0;slot<32;slot++){
            auto s=directory.strip[slot];if(!s.count)continue;
            bool duplicate=false;
            for(int j=0;j<slot;j++)duplicate|=directory.strip[j].block==s.block;
            if(duplicate)continue;
            strips++;
            auto strip=stripFor(id,slot);assert(!error&&strip.count==s.count);
            assert(!fseek(file,512*s.block,SEEK_SET));
            for(int k=0;k<s.count;k++){
                assert(fread(expected,512,s.stride,file)==s.stride);
                auto frame=filmFrame(strip,k);
                assert(frame&&!memcmp(expected,frame,512*s.stride)&&filmFrame(strip,k)==frame);
                visible|=any_of(frame,frame+s.w*s.h,[](u16 c){return c!=0;});
                total++;bytes+=512*s.stride;
            }
        }
        if(!visible){printf("Blank: %s\n",directory.name);fflush(stdout);}
        assert(visible);
    }
    fclose(file);
    assert(bytes+266*512==bankBlocks*512);
    printf("Stream validation: %d actors/effects, %d strips, %d frames, %llu bytes\n",effectEnd,strips,total,bytes);
    menu=9;home();controls(Go);controls(Go);assert(page==Theater);
    controls(Down);assert(actionSlot==1);controls(Grab);assert(actionSlot==31);
    for(int i=0;i<effectEnd;i++){draw();assert(!error);controls(Right);}
    controls(Pause);assert(page==Book);
    controls(Grab);assert(page==Article);
    for(int i=0;i<75;i++){
        assert(copyText.pages>0&&copyText.pages<=4);
        for(int p=0;p<copyText.pages;p++){
            assert(copyText.lines[0]);draw();controls(Down);
        }
        controls(Next);
    }
    controls(Pause);controls(Clear);assert(page==Speaking);
    for(int i=0;i<talkCount;i++){draw();controls(Right);}
    controls(Pause);controls(Pause);
    menu=10;controls(Go);controls(Grab);
    for(int i=0;i<awardCount;i++){
        assert(page==Article&&copyText.lines[0]);draw();controls(Next);
    }
    controls(Pause);controls(Pause);
    setup(Adventure,9);win();controls(Go);assert(page==Letter);shot("letter");
    controls(Go);assert(b.level==10&&page==Play);
}
void skipTalk(){
    if(page==Speaking)controls(Grab);
    if(page==Digging){
        controls(Dig);controls(Down);controls(Dig);controls(Down);controls(Dig);
        assert(page==Speaking);controls(Grab);
    }
}
void checkInteractions(){
    assert(boundKeys(1ULL<<1)==Num&&boundKeys(1ULL<<19)==Auto&&boundKeys(1ULL<<41)==Go);
    setup(Quick,27);start();
    assert(!canPlace(2,0,PEA));putCard(LILY,2,0);assert(canPlace(2,0,PEA));
    place(2,0,PEA);place(2,0,PUMPKIN);assert(b.cells[2][0].armor==4000);
    setup(Quick,42);start();assert(!canPlace(0,6,PEA));place(0,6,POT);assert(canPlace(0,6,PEA));
    place(0,2,PUFF);assert(b.cells[0][2].asleep);place(0,2,COFFEE);assert(!b.cells[0][2].asleep);
    setup(Quick,9);start();auto z=spawn(0,2,19);advance(1);assert(!live()&&b.mowers[2]>1);
    b.mowers[2]=0;z=spawn(0,2,6);advance(1);assert(page==Loss);
    setup(Quick,12);start();place(3,3,HYPNO);z=spawn(0,3,X(3));advance(70);assert(z->ally);
    setup(Quick,24);start();
    for(int p=0;p<49;p++){
        put(b.cells[0][1],p);b.cells[0][1].asleep=false;b.cells[0][1].wait=0;
        spawn(0,0,X(1)+8);plantAction(b.cells[0][1],0,1);draw();
    }
    for(int i=0;i<26;i++){setup(Quick,29);start();spawn(i,2,X(5));advance(120);draw();}
    printf("Placement, mowers, defeat, hypnotism, plants, enemies and torn saves passed\n");fflush(stdout);
}
// Campaign regression: decisions use visible cards, cooldowns, cells and enemies.
// No free money, forced damage, skipped waves or pre-filled squares.
void defend(int strategy){
    controls(Grab);
    auto action=[](int slot,int r,int c){
        while(b.row!=r)controls(Down);
        while(b.col!=c)controls(Right);
        if(slot>=0)controls(Num<<slot);
        controls(Go);
    };
    if(b.rule==Whack||bowling()){
        for(auto& z:b.zombies)if(z.hp>0&&z.x<224){
            if(bowling()){if(b.cards[0]>=0)action(0,z.row,1);}
            else action(0,z.row,colAt(z.x));
            return;
        }
        return;
    }
    if(b.rule==Vases){
        if(b.cards[0]>=0){
            int p=b.cards[0];
            for(int r=0;r<5;r++)for(int c=0;c<9;c++){
                int y=(b.row+r)%5;
                if(canPlace(y,c,p)){action(0,y,c);return;}
            }
        }else if(!live()&&b.ticks%32<8){
            for(int c=0;c<9;c++)for(int j=0;j<5;j++){
                int r=(j+strategy)%5;
                if(!b.cells[r][c].vase)continue;
                if(strategy&&b.cells[r][1].type<0&&b.cells[r][0].type>=0){
                    for(int k=c;k<9;k++)if((r+k)%5==0&&b.cells[r][k].vase>0){action(-1,r,k);return;}
                    if(strategy>=5&&b.cells[r][8].vase){action(-1,r,8);return;}
                }
                action(-1,r,c);return;
            }
        }
        return;
    }
    int risk[6]={},guns[6]={},income=0,air=0,nearest[6]={300,300,300,300,300,300};
    for(auto& z:b.zombies)if(z.hp>0&&!z.ally&&z.type!=BOSS){
        risk[z.row]+=max(1,270-int(z.x))+(z.hp+z.guard)/16;
        nearest[z.row]=min(nearest[z.row],int(z.x));
        if(flying(z))air++;
    }
    for(int r=0;r<b.rows;r++)for(auto& t:b.cells[r]){
        if(t.type==FLOWER||t.type==SUNSH)income++;
        if(t.type==PEA||t.type==CACTUS||t.type==CABBAGE||t.type==FUME||t.type==CORN||t.type==SNOW)guns[r]+=2;
        if(t.type==DOUBLE||t.type==MELON)guns[r]+=4;
        if(t.type==PUFF)guns[r]++;
    }
    int best=0,slot=-1,row=0,col=0;
    for(int s=0;s<b.slots;s++){
        int p=cardId(s);if(p<0||b.cool[s]||price(s)>b.sun)continue;
        for(int j=0;j<b.rows;j++)for(int c=0;c<9;c++){
            int r=(j+strategy)%b.rows;
            if(!canPlace(r,c,p))continue;
            int score=0,need=300-35*guns[r]+risk[r]*2;
            if(p==FLOWER||p==SUNSH){
                if(c<2&&income<10&&(!wet(r)||guns[r]>=2)&&
                   (income<3+strategy%3||(!live()||b.sun>=150||b.wave>6||night())))score=900-income*25-c*80;
            }else if(p==LILY){
                if(c>=2&&c<6&&(b.belt||risk[r]||b.sun>=150||night())&&(c<3||guns[r]||b.belt||night()))score=need-12*c;
            }else if(p==POT){
                if(c<7&&(b.sun>=125||b.belt))score=80+20*(6-c);
            }else if(p==CHERRY||p==PEPPER||p==SQUASH||p==MINE||p==ICE){
                for(auto& z:b.zombies)if(z.hp>0&&!z.ally&&abs(r-z.row)<=(p==CHERRY?1:0)){
                    int dx=int(z.x)-X(c);
                    if(p==PEPPER||p==ICE||(p==MINE?dx>88&&dx<125:dx>=0&&dx<26))
                        score+=120+(z.hp+z.guard)/4;
                }
                if(p==ICE)score=b.rule==DrZ?50:0;
                if(!b.belt&&p!=MINE&&p!=SQUASH&&score<380&&nearest[r]>102)score=0;
                if(p==SQUASH&&score>0)score+=1200;
                if(score&&nearest[r]<110)score+=1600;
            }else if(p==KELP){if(nearest[r]>=X(c)-6)for(auto& z:b.zombies)if(z.hp>0&&z.row==r&&z.x-X(c)<50)score=1700+c;}
            else if(p==SPIKE){
                for(auto& z:b.zombies)if(z.hp>0&&z.row==r&&z.type==ZAMBONI&&X(c)<z.x)score=1800+c;
            }
            else if(p==BLOW)score=air?1200:0;
            else if(p==NUT||p==LEAF||p==CHOMP){
                if(c==(p==LEAF?1:5)&&(b.belt||income>4))score=80+risk[r];
                if(p==NUT&&nearest[r]<160&&X(c)<nearest[r]&&X(c)+30>nearest[r])score=1200;
            }else if(p==PUFF)score=c>1?need+150-abs(4-c)*34:0;
            else if(p==PEA||p==CACTUS||p==SNOW||p==DOUBLE||p==FUME||p==CABBAGE||p==CORN||p==MELON){
                int targetCol=b.belt?0:p==FUME?4:2;
                score=need-abs(c-targetCol)*22+(p==DOUBLE||p==MELON?60:0);
                if(!b.belt&&c<2&&nearest[r]>115)score=0;
                if(!b.belt&&X(c)+12>=nearest[r])score=0;
                if(!b.belt&&guns[r]>=2&&income<5&&risk[r]<150)score=0;
                if(!b.belt&&!risk[r]&&income<5)score=0;
                if(!b.belt&&income<4&&p==CORN&&b.sun<150)score=0;
                if(pool()&&!night()&&!b.belt&&guns[r]>=2&&p==PEA&&strategy>=3&&nearest[r]>125)score=0;
            }
            if(score>best){best=score;slot=s;row=r;col=c;}
        }
    }
    if(slot>=0)action(slot,row,col);
}
void campaignCheck(){
    user={};user.slots=6;user.automatic=true;
    int won=0,attempts=0;
    for(int i=1;i<=50;i++){
      if(i==21||i==26){
          menu=8;openMenu();if(shopPrice(0)<=user.coins)controls(Go);controls(Pause);
      }
      for(int strategy=0;strategy<18;strategy++){
        attempts++;
        setup(Adventure,i);
        skipTalk();
        if(page==Seeds){
            int slot=0;
            for(int p:{night()?PUFF:FLOWER,night()?SUNSH:roof()?CABBAGE:PEA,pool()?LILY:roof()?CORN:MINE,
                       b.field==3?BLOW:roof()?POT:pool()&&strategy>=6?SNOW:DOUBLE,night()?FUME:roof()?MELON:pool()?KELP:CHERRY,
                       strategy%3==0?PEPPER:strategy%3==1?NUT:SQUASH,
                       b.field==2?SQUASH:-1,b.field==2?SPIKE:-1}){
                if(available(p)&&slot<b.slots&&find(b.cards,b.cards+slot,p)==b.cards+slot){
                    controls(Num<<slot++);seedCursor=p;controls(Go);
                }
            }
            controls(Grab);
        }
        for(int t=0;t<27000&&page==Play;t++){
            if(t%8==0)defend(strategy);
            step();
        }
        if(page==Win){won++;break;}
        else if(strategy==17){
            printf("Stage %d: page %d wave %d time %d sun %d alive %d\n",i,page,b.wave,b.ticks,b.sun,live());
            if(i==9||i==24||i==35||i==49||i==39){
                for(int r=0;r<b.rows;r++){
                    for(auto& t:b.cells[r])printf("%3d",int(t.type));
                    printf(" / ");for(auto& z:b.zombies)if(z.hp>0&&z.row==r)printf("%d:%d ",z.type,int(z.x));puts("");
                }
            }
        }
      }
    }
    printf("Campaign bot wins %d/50 in %d attempts\n",won,attempts);fflush(stdout);
    assert(won==50);
}
void smoke(){
    int total=0;
    for(int k=0;k<=Stand;k++)for(int l=1;l<=maxLevels[k];l++){
        setup(Kind(k),l);assert(!error);draw();
        skipTalk();
        if(page==Seeds)controls(Grab);
        assert(page==Play);if(b.planning)controls(Grab);
        for(int i=0;i<2400&&page==Play;i++){
            if(i%31==0)controls((i%2?Right:Down)|Go);
            if(i%43==0)controls(Next);
            if(i%67==0)controls(Grab);
            if(i%217==0)draw();
            step();
        }
        total++;
    }
    printf("Loaded and exercised %d mode/level combinations\n",total);fflush(stdout);
}
// Demonstration boards are mid-game fixtures; they run normal combat and input.
void showcase(){
    recording=fopen((folder+"/preview.pcm").c_str(),"wb");film=fopen((folder+"/preview.raw").c_str(),"wb");
    assert(recording&&film);user={};user.slots=6;user.automatic=true;user.pots[0]={MARIGOLD+1,1,0};menu=0;home();
    run(36);tap(Go);run(20);tap(Go);tap(Go);tap(Fast);run(188);tap(Right);tap(Go);run(65);
    user.fast=false;
    for(int id:{9,18,29,39,49,50}){
        setup(Quick,id);
        if(id==9){shot("seeds");run(28);}
        if(page==Seeds)tap(Grab);
        b.sun=425;b.ticks=280;b.timer=115;b.wave=6;b.col=4;b.row=2;
        for(int r=0;r<b.rows;r++){
            if(wet(r))for(int j=0;j<4;j++)b.cells[r][j].base=LILY;
            place(r,0,night()?SUNSH:FLOWER);
            int p=roof()?r%2?CORN:CABBAGE:night()?r%2?FUME:PUFF:r%2?SNOW:PEA;
            place(r,1,p);
            if(r%2==0||pool())place(r,2,roof()?MELON:pool()?CACTUS:night()?FUME:DOUBLE);
            if(r%2)place(r,5,NUT);
            if(b.field==3)place(r,3,LAMP);
            int enemyType=wet(r)?DUCK:id==18?(r==1?DANCE:PAPER):id==49?LADDER:r==2?CONE:r==0?BUCKET:0;
            if(id!=50||r==0||r==4)spawn(enemyType,r,150+(r*31)%76);
        }
        if(id==50)b.zombies[0].age=88;
        run(30);shot(id==9?"day":id==18?"night":id==29?"pool":id==39?"fog":id==49?"roof":"boss");
        run(56);
        if(id==9){
            tap(Num<<3);tap(Right);tap(Right);tap(Go);run(20);shot("explosion");
        }
        run(20);
        if(id==50)run(110);
    }
    setup(Vase,4);run(34);shot("vases");tap(Left);tap(Go);run(22);
    setup(Invasion,3);run(30);tap(Go);run(25);shot("invasion");
    setup(Mini,2);b.col=1;run(44);tap(Go);run(56);shot("bowling");
    setup(Mini,Aquarium);run(52);shot("aquarium");
    setup(Mini,Portal);tap(Grab);run(44);shot("portals");
    setup(Survive,3);tap(Grab);tap(Pause);shot("pause");
    home();menu=9;tap(Go);run(26);shot("almanac");tap(Next);run(27);
    tap(Grab);run(35);shot("article");tap(Pause);
    tap(Go);run(35);tap(Down);run(40);shot("motion");tap(Down);run(53);
    tap(Pause);tap(Pause);menu=8;tap(Go);run(38);shot("shop");tap(Down);tap(Go);run(48);
    tap(Pause);menu=7;tap(Go);tap(Go);run(14);shot("garden");run(28);
    setup(Adventure,9);win();tap(Go);run(51);tap(Go);
    setup(Adventure,11);run(26);tap(Go);run(22);shot("dave");tap(Go);run(32);
    setup(Quick,8);start();b.ticks=120;b.mowers[2]=0;spawn(0,2,9);run(80);shot("loss");
    fclose(film);film=nullptr;fclose(recording);recording=nullptr;
}
}
int main(int argc,char** argv){
    folder=argv[1];
    auto f=fopen(DATA "LAWN.SAV","rb");assert(f&&fread(saves,1,sizeof saves,f)==sizeof saves);fclose(f);
    frame();shot("title");tap(Go);tap(Go);assert(page==Play&&b.level==1);
    user.fast=true;run(145);assert(b.sun>=100);
    tap(Go);assert(b.cells[2][0].type==PEA);shot("first");
    advance(4000);assert(page==Win&&user.cleared==1);shot("win");
    printf("First level won, kills %d, wave %d\n",user.kills,b.wave);fflush(stdout);
    checkSaves();checkAnimation();checkInteractions();smoke();campaignCheck();assert(!error);
    if(argc==2)showcase();
    return 0;
}
