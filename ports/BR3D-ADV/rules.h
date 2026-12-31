#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace br {
using std::min;
using std::max;
using u8 = uint8_t;
enum Item : u8 { Empty, Saw, Glass, Beer, Smoke, Cuffs, Pills, Phone, Adrenaline, Invert, Remote };
enum Mode { Classic, Double, Local };
struct Load { u8 hp,live,blank,items; };
struct Player {
    int hp;
    Item bag[8];
    bool cut,skip,protectedTurn;
    unsigned known;
    int find(Item what) const {
        for(int i=0;i<8;i++) if(bag[i]==what) return i;
        return -1;
    }
};
struct Stats { int shots, ejected, smokes, beers, doors, wins, items; };

struct Match {
    unsigned seed=1234567;
    Mode mode=Classic;
    int players=2, stage=0, batch=0, limit=0, turn=0, direction=1;
    int count=0, live=0, money=0;
    float elapsed=0;
    unsigned shells=0;
    Player p[4]{};
    Stats stats{};
    bool saw=false, skipped=false;
    int infoIndex=-1, effect=0;
    bool infoLive=false;
    int random(int n){
        seed ^= seed<<13; seed ^= seed>>17; seed ^= seed<<5;
        return seed%unsigned(n);
    }
    void give(Player& who,int n){
        static constexpr u8 cap[][11]={
            {0,8,8,8,2,8,0,0,0,0,0},
            {0,3,3,2,1,1,1,1,2,8,0},
            {0,3,3,2,1,1,0,1,2,4,1}
        };
        for(Item& slot:who.bag){
            if(!n) break;
            if(slot!=Empty) continue;
            int kinds=0;
            Item possible[10];
            for(int i=1;i<=Remote;i++){
                if(i==Saw && !batch && limit==2) continue;
                int have=0;
                for(auto it:who.bag) have+=it==i;
                if(have<cap[mode][i]) possible[kinds++]=Item(i);
            }
            if(!kinds) break;
            slot=possible[random(kinds)];
            --n;
        }
    }
    void reload(const Load* campaign,bool fresh){
        batch=fresh?0:min(4,batch+1);
        Load load=campaign[stage*5+batch];
        if(mode!=Classic){
            int total=mode==Local?4+random(5):2+random(7);
            load={u8(2+random(3)),u8(total/2),u8(total-total/2),u8(2+random(4))};
        }
        if(fresh){
            limit=load.hp;
            direction=1;
            turn=mode==Local?random(players):0;
            for(int i=0;i<players;i++){ p[i]={}; p[i].hp=limit; }
        }else if(mode!=Local) turn=0;
        count=load.live+load.blank;
        live=load.live;
        shells=0;
        for(int i=0,left=live;i<count;i++){
            if(random(count-i)<left){ shells|=1u<<i; --left; }
        }
        saw=skipped=false;
        for(int i=0;i<players;i++){
            p[i].known=0;
            p[i].skip=p[i].protectedTurn=false;
            if(p[i].hp) give(p[i],load.items);
        }
    }
    int survivors() const {
        int n=0;
        for(int i=0;i<players;i++) n+=p[i].hp>0;
        return n;
    }
    int next(int from) const {
        do from=(from+players+direction)%players; while(!p[from].hp);
        return from;
    }
    void pass(){
        skipped=false;
        p[turn].protectedTurn=false;
        do {
            turn=next(turn);
            if(!p[turn].skip) break;
            p[turn].skip=false;
            p[turn].protectedTurn=true;
            skipped=true;
        } while(true);
    }
    bool pop(){
        bool hit=shells&1;
        live-=hit; --count; shells>>=1;
        for(auto& who:p) who.known>>=1;
        return hit;
    }
    bool shoot(int target){
        bool hit=pop();
        if(turn==0 && hit) stats.shots++;
        if(hit){
            Player& victim=p[target];
            victim.hp=max(0,victim.hp-(saw?2:1));
            if(mode==Classic && stage==2 && !victim.cut && victim.hp<=2){
                victim.hp=1; victim.cut=true;
            }
        }
        saw=false; skipped=false;
        if((hit || target!=turn) && survivors()>1) pass();
        return hit;
    }
    bool legal(Item item,int other) const {
        switch(item){
        case Empty: return false;
        case Saw: return !saw;
        case Cuffs: return other!=turn && p[other].hp && !p[other].skip && !p[other].protectedTurn;
        case Adrenaline:
            for(Item t:p[other].bag) if(t!=Adrenaline && legal(t,other)) return true;
            return false;
        default: return true;
        }
    }
    // The target slot can belong to the other side after an adrenaline injection.
    bool use(int owner,int slot,int other){
        Player& me=p[turn];
        Item& src=p[owner].bag[slot];
        if(!legal(src,other) || (turn!=owner && src==Adrenaline)) return false;
        Item item=src;
        src=Empty;
        effect=0; infoIndex=-1;
        if(!turn) stats.items++;
        switch(item){
        case Saw: saw=true; break;
        case Glass: infoIndex=0; break;
        case Beer:
            infoLive=pop();
            if(!turn){ stats.ejected++; stats.beers++; }
            break;
        case Smoke:
            if(!turn) stats.smokes++;
            if(!me.cut && me.hp<limit){ ++me.hp; effect=1; }
            break;
        case Cuffs: p[other].skip=true; break;
        case Pills:{
            int before=me.hp;
            me.hp=std::clamp(me.hp+(random(2)?2:-1),0,limit);
            effect=me.hp-before;
            break;
        }
        case Phone: if(count>1) infoIndex=1+random(count-1); break;
        case Invert: shells^=1; live+=(shells&1)?1:-1; break;
        case Remote: direction=-direction; break;
        default: break;
        }
        if(infoIndex>=0){
            me.known|=1u<<infoIndex;
            infoLive=(shells>>infoIndex)&1;
        }
        return true;
    }
    // Resolve only the information the dealer could infer from public counts,
    // remembered phone calls and the inspection of the current shell.
    int knowledge() const {
        if(count==1 || (p[1].known&1)) return shells&1;
        if(mode!=Double) return -1;
        int red=live, blue=count-live;
        for(int i=1;i<count;i++) if((p[1].known>>i)&1){
            if((shells>>i)&1) --red; else --blue;
        }
        return !red?0:!blue?1:-1;
    }
    struct Decision { int owner,slot,target; };
    Decision decide(){
        const auto& d=p[1];
        int known=knowledge();
        int steal=d.find(Adrenaline);
        for(int owner=1;owner>=(steal>=0?0:1);--owner){
            for(int i=0;i<8;i++){
                Item it=p[owner].bag[i];
                if(it==Adrenaline || !legal(it,0)) continue;
                if((it==Glass && known<0) || (it==Smoke && d.hp<limit && !d.cut)
                  || (it==Pills && d.hp>1 && d.hp<limit && d.find(Smoke)<0)
                  || (it==Beer && known!=1 && count>1) || (it==Cuffs && count>1)
                  || (it==Saw && known==1) || (it==Phone && count>2) || (it==Invert && known==0))
                    return {owner,i,0};
            }
        }
        bool attack=known>=0?known:(mode==Double && live*2!=count?live*2>count:random(2));
        if(attack && !saw && d.find(Saw)>=0) return {1,d.find(Saw),0};
        return {1,-1,attack?0:1};
    }
    void score(){
        if(mode==Classic)
            money=max(0,70000-stats.smokes*220-stats.beers*495-(stats.doors>2?stats.doors*1000:0));
        else if(!money) money=max(10,70000-int(elapsed*(40000.f/600)));
        else money=money>1073741823?2147483647:money*2;
        stats.wins++;
    }
};
}
