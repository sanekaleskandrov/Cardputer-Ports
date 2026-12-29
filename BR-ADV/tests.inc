#ifdef NDEBUG
#error Host tests require active assertions
#endif
void capture(const char* label){
    char path[1024];
    snprintf(path,sizeof path,"%s/opencode/br-adv-host/%s.rgb",getenv("TEMP"),label);
    FILE* f=fopen(path,"wb"); assert(f);
    for(auto& row:screen) for(auto pixel:row){
        u16 c=flip(pixel);fwrite(&c,sizeof c,1,f);
    }
    fclose(f);
}
void press(unsigned key){
    tick(key,.016f);tick(0,.016f);
}
void checkItems(){
    Profile test{};
    memcpy(test.magic,"BR-ADV-SAVE1",12);
    test.serial=1;test.slot=1;test.checkpoint=2;test.checksum=crc(test);
    assert(valid(test,1) && !valid(test,0));
    test.checkpoint=3;assert(!valid(test,1));
    Match m;
    m.mode=Double;
    m.reload(art.campaign,true);
    m.count=3; m.live=2; m.shells=5; m.limit=4;
    m.p[0].hp=2;m.p[1].hp=4;
    auto apply=[&](Item it){m.p[0].bag[0]=it;assert(m.use(0,0,1));};
    apply(Glass);assert(m.infoLive && m.infoIndex==0);
    apply(Phone);assert(m.infoIndex>0 && m.infoIndex<3);
    apply(Smoke);assert(m.p[0].hp==3);
    apply(Beer);assert(m.infoLive && m.count==2 && m.live==1);
    apply(Invert);assert(m.shells==3 && m.live==2);
    apply(Cuffs);apply(Saw);
    assert(m.shoot(1) && m.p[1].hp==2 && m.turn==0 && !m.saw);
    assert(!m.legal(Cuffs,1));
    apply(Pills);assert(m.p[0].hp==2 || m.p[0].hp==4);
    m.p[1].bag[0]=Glass;
    apply(Adrenaline);assert(m.use(1,0,1) && m.p[1].bag[0]==Empty);
    m.mode=Classic;m.stage=2;m.reload(art.campaign,true);
    m.p[1].hp=3;m.shells=3;m.count=2;m.live=2;
    assert(m.shoot(1) && m.p[1].hp==1 && m.p[1].cut);
    assert(m.shoot(1) && m.survivors()==1);
    m.mode=Double;m.elapsed=300;m.score();assert(m.money==50000);
    m.score();assert(m.money==100000);
    m.count=3;m.live=1;m.shells=4;m.p[1].known=0;assert(m.knowledge()==-1);
    m.p[1].known=4;assert(m.knowledge()==0);
}
void simulate(){
    int total=0;
    for(int trial=0;trial<500;trial++){
        game=Match{};
        game.seed=trial+1;
        game.mode=Mode(trial%3);game.stage=trial/3%3;
        game.players=game.mode==Local?2+trial/9%3:2;
        deal(true);
        for(int step=0;step<1500;step++){
            if(state==Lose || state==RoundWon || state==LocalWin || state==Case || state==DoubleOffer){
                assert(game.survivors()==1); ++total;break;
            }
            assert(game.count>=0 && game.count<=8 && game.live==__builtin_popcount(game.shells));
            for(int i=0;i<game.players;i++) assert(game.p[i].hp>=0 && game.p[i].hp<=game.limit);
            if(state==Human){
                if(game.random(2)) shoot(game.next(actor));
                else {
                    int i=game.random(8);
                    if(game.legal(game.p[actor].bag[i],other)) useItem(actor,i);
                    else shoot(actor);
                }
            }else update(Start,8);
        }
    }
    assert(total==500);
}
int main(){
    tick(0,.02f); assert(!error);capture("menu");
    press(Start);assert(state==Sign);
    press(Start);assert(state==Sign);
    assert(typeKey(30) && typeKey(31) && typeKey(37));
    press(Start);assert(state==Deal && game.count==3 && game.live==1);capture("deal");
    press(Start);assert(state==Human);capture("table");
    press(Left);assert(target==actor);
    game.shells=2;press(Start);
    for(int i=0;i<20;i++) tick(0,.1f);
    assert(state==Human && game.turn==0 && game.count==2);
    game.stage=2; deal(true);press(Start);press(Action);assert(state==Bag);capture("items");
    press(Reset);press(Start);assert(state==Continue);press(Start);
    assert(state==Deal && game.stage==2 && !strcmp(name,"ASK"));
    game.mode=Double;game.money=145000;game.stats.wins=2;
    caseBits=0;enter(Case);press(Left);press(Start);assert(state==Case);
    press(Right);press(Start);assert(state==Payout && profile.best==145000 && profile.checkpoint==3);
    press(Start);assert(state==Title);
    checkItems();simulate();
    puts("PASS: input, round data, items, AI memory, scoring, 500 simulated matches");
}
