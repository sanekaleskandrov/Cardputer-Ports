// The original EnemyAI advances through the state list only once per turn.
// Retain the selected physical pill across use animations and slot removals.
int influence(int i){return rules.defs[pills[i].type].change*pills[i].mult;}
bool tested(int i){return pills[i].known&(1<<turn);}
bool killer(int i){return tested(i)&&pills[i].bad;}
bool safe(int i){return (tested(i)&&!pills[i].bad)||(pills[i].inferredSafe&(1u<<turn));}
int decidePill(){
    auto& p=patient[turn];
    int amount[6]={},dead[6]={},best[6]={};
    for(int i=0;i<total;i++){
        if(pills[i].place==ai.place)return i;
        int t=pills[i].type;
        amount[t]++;dead[t]+=pills[i].bad;
    }
    int next=goal[p.progress],sure=-1,high=-1,positive[24],quest[24],n=0,q=0;
    bool finish=enabled(Quest)&&p.progress==2;
    for(int i=0;i<total;i++){
        auto& pill=pills[i];int t=pill.type;
        if(amount[t]==dead[t])pill.known|=1<<turn;
        if(t==next&&(finish||!killer(i)))quest[q++]=i;
        if(safe(i)&&(sure<0||influence(i)>influence(sure)))sure=i;
        if(killer(i)){amount[t]--;dead[t]--;continue;}
        if(influence(i)>0)positive[n++]=i;
        if(high<0||influence(i)>influence(high))high=i;
        if(amount[t]&&(!best[t]||influence(i)>influence(best[t]-1)))best[t]=i+1;
    }
    if(finish&&q)return quest[randomN(q)];
    if(sure>=0&&p.res+influence(sure)>0)return sure;
    if(p.res<=2&&n)return positive[randomN(n)];
    if(high<0)return randomN(total);
    if(p.res<=2)return high;
    if(enabled(Quest)&&randomN(2)&&q)return quest[randomN(q)];
    int type=-1;
    for(int i=0;i<total;i++){
        int t=pills[i].type;if(!amount[t])continue;
        int diff=type<0?-1:dead[t]*amount[type]-dead[type]*amount[t];
        if(diff<0||(!diff&&influence(best[t]-1)>influence(best[type]-1)))type=t;
    }
    int k=randomN(amount[type]);
    for(int i=0;i<total;i++)if(pills[i].type==type&&!killer(i)&&k--==0)return i;
    return high;
}
void botMove(){
    auto& p=patient[turn];auto& rival=patient[1-turn];
    int pick=decidePill();ai.place=pills[pick].place;
    int poisons[24],n=0,harmless=0,low=0,needed=goal[p.progress];
    bool available=false;
    for(int i=0;i<total;i++){
        if(killer(i))poisons[n++]=i;
        if(safe(i))harmless++;
        if(influence(i)<influence(low))low=i;
        if(pills[i].type==needed&&!killer(i))available=true;
    }
    int effect=influence(pick);
    auto wants=[&](int id){
        switch(id){
        case Shock:return !p.invert&&effect<=0&&p.res<=3;
        case Spider:return p.hp>=3;
        case Test:return !safe(pick)&&!killer(pick);
        case Spin:return killer(pick)||(safe(pick)&&((total==2&&harmless==2)||p.find(Serum)>=0));
        case Serum:return n>0;
        case Clamp:return n>0||rival.res+influence(low)<=0;
        case Lobotomy:return p.find(Hammer)>=0;
        case Rx:return (p.res+effect<=0&&p.find(Vaccine)<0&&p.res+rules.defs[needed].change>0)||
                       (killer(pick)&&!p.cure)||(p.progress==2&&!available);
        case Hammer:return (killer(pick)&&total==1)||(total==3&&harmless==2&&n==1);
        case Mint:return !p.cure&&(killer(pick)||(p.res<=2&&effect<0)||(!safe(pick)&&randomN(10)<5));
        case Vaccine:return !p.invert&&!p.cure&&effect<=0&&p.res<=3;
        case Boost:return (!p.cure&&p.res<=3&&(effect>0||p.invert))||
                           (total==2&&harmless==2&&rival.res<=3&&influence(1-pick)*2>=rival.res);
        default:return true;
        }
    };
    constexpr int order[]={Shock,Spider,Copy,Test,Spin,Serum,Clamp,Lobotomy,Rx,Hammer,Mint,Pliers,Vaccine,Swap,Boost};
    while(ai.extra>=0||ai.step<15){
        int id=ai.extra>=0?ai.extra:order[ai.step++];ai.extra=-1;
        int j=p.find(id),which=pick,other=0;
        if(j<0||!canUse(id)||!wants(id))continue;
        if(id==Swap){
            other=-1;
            for(int k:{Serum,Clamp,Spin,Shock,Vaccine,Pliers,Lobotomy,Hammer,Mint,Copy}){
                if(rival.find(k)<0||(!wants(k)&&!(k==Hammer&&p.find(Lobotomy)>=0)))continue;
                other=rival.find(k);ai.extra=k==Hammer&&p.find(Lobotomy)>=0?Lobotomy:k;break;
            }
            if(other<0)continue;
        }
        if(id==Clamp)which=n?poisons[randomN(n)]:low;
        if(id==Hammer)which=poisons[0];
        if(id==Serum)ai.place=pills[poisons[randomN(n)]].place;
        if(id==Boost&&(p.cure||p.res>3||(effect<=0&&!p.invert)))which=1-pick;
        beginAction(j,which,other);return;
    }
    beginAction(-1,pick);
}
