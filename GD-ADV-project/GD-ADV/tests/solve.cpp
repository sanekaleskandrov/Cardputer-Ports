// Find input-only replays, then play them back with a fresh Player. No state editing.
#include "physics.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
using namespace gd;

struct Link { int prev, frame; };
struct Candidate { Player p; int tail=-1; float score=0; };
struct Slot { int frame=0, index=0; };
constexpr int N=262144;
static Slot slots[N];

static bool nearOrb(const Level& l, const Player& p) {
    for (int j=p.near; j<l.size && l.objects[j].x<p.x+40; j++) {
        const auto& o=l.objects[j];
        if (isOrb(o.id) && j!=p.lastOrb && absolute(p.y-o.y)<47) return true;
    }
    return false;
}

static int solve(int idx, int limit, FILE* out) {
    const Level& l=levels[idx];
    int want=getenv("GD_COINS") ? atoi(getenv("GD_COINS")):0;
    int coins[3]={};
    for (int i=0;i<l.size;++i) if (l.objects[i].id==142)
        coins[l.objects[i].flags>>4]=l.objects[i].x;
    std::vector<Candidate> cur(1), next;
    std::vector<Link> links;
    int peak=0;
    for (int f=0; f<6000; ++f) {
        next.clear();
        for (const auto& c:cur) {
            const Player& p=c.p;
            bool fly=p.mode==Ship;
            bool allow=fly ? f%6==0 : p.grounded || p.grace || nearOrb(l,p);
            for (int t=0;t<=int(allow);++t) {
                bool button=fly ? (p.held!=bool(t)) : bool(t);
                Candidate child=c;
                Player& v=child.p;
                Result result=Running;
                for (int k=0;k<4 && result==Running;++k) result=v.step(l,button);
                if (result==Dead) continue;
                bool missed=false;
                for (int j=0;j<3;++j) if ((want&~v.coins)&(1<<j)) missed|=v.x>coins[j]+30;
                if (missed) continue;
                if (v.coins!=p.coins) child.score-=60;
                if (button!=p.held) child.score+=1;
                if (button && !fly) child.score+=.045f;
                if (fly) child.score+=absolute(v.vy)*.023f+absolute(v.y-(v.bottom+150))*.00035f;
                // Prefer routes with a margin on both sides of each spike.
                for (int j=v.near;j<l.size && l.objects[j].x<v.x+26;++j) {
                    auto& o=l.objects[j];
                    float ax=absolute(v.x-o.x), ay=absolute(v.y-o.y);
                    if ((o.id==8 || o.id==39 || o.id==103) && ax<23 && ay<26)
                        child.score+=.07f*(23-ax)*(26-ay);
                    if (isSolid(o.id) && ax<27 && ay<23) child.score+=.28f;
                }
                unsigned key = int((v.y+60)/(fly ? 4.5f:1.75f));
                key=key*73u+int((v.vy+16)/(fly ? .59f:.32f));
                key=key*11u+int(v.mode)*2+v.inverted;
                key=key*11u+int(v.grounded)*2+v.held+4*(v.buffer!=0);
                Slot& slot=slots[(key*2654435761u)>>(32-18)];
                int gen=(idx+1)*10000+f;
                if (slot.frame==gen && next[slot.index].score<=child.score) continue;
                if (button!=p.held) {
                    links.push_back({c.tail,f});
                    child.tail=int(links.size())-1;
                }
                if (slot.frame==gen) next[slot.index]=child;
                else {
                    slot={gen,int(next.size())};
                    next.push_back(child);
                }
            }
        }
        if (next.empty()) {
            auto& p=cur[0].p;
            printf("FAIL %2d %-17s frame %d x=%.1f y=%.1f vy=%.1f mode=%d inv=%d floor=%.0f\n",
                   idx+1,l.name,f,p.x,p.y,p.vy,int(p.mode),p.inverted,p.bottom);
            if (getenv("GD_TRACE")) {
                std::vector<int> changes;
                for (int n=cur[0].tail;n>=0;n=links[n].prev) changes.push_back(links[n].frame);
                Player a;
                bool button=false;
                for (int j=0;j<=f;++j) {
                    if (changes.size() && changes.back()==j) {button=!button;changes.pop_back();}
                    if (j>=f-72 && (j%4==0 || button))
                        printf("  x%5.0f y%4.0f v%5.1f %c%c pad%d orb%d\n", a.x,a.y,a.vy,
                         button?'+':' ',a.grounded?'G':' ',a.lastPad,a.lastOrb);
                    for(int k=0;k<4;++k) a.step(l,button);
                }
            }
            return 1;
        }
        auto best=[](const Candidate& a,const Candidate& b){return a.score<b.score;};
        if (int(next.size())>limit) {
            std::nth_element(next.begin(),next.begin()+limit,next.end(),best);
            next.resize(limit);
        }
        peak=std::max(peak,int(next.size()));
        cur.swap(next);
        if (cur[0].p.x>=l.finish) {
            auto winner=std::min_element(cur.begin(),cur.end(),best);
            std::vector<int> changes;
            for (int n=winner->tail;n>=0;n=links[n].prev) changes.push_back(links[n].frame);
            std::reverse(changes.begin(),changes.end());
            Player playback;
            Result result=Running;
            bool down=false;
            unsigned pos=0;
            for (int frame=0;frame<=f;++frame) {
                if (pos<changes.size() && changes[pos]==frame) {down=!down; ++pos;}
                for (int k=0;k<4 && result==Running;++k) result=playback.step(l,down);
            }
            if (result!=Won || playback.percent(l)!=100) return 1;
            printf("PASS %2d %-17s %5d ticks, coins=%d, %3d changes (peak %d)\n",
                   idx+1,l.name,playback.tick,playback.coins,int(changes.size()),peak);
            if (out) {
                fprintf(out,"static const uint16_t demo%d[] = {",idx);
                for (int t: changes) fprintf(out,"%d,",t);
                fprintf(out,"65535};\n");
            }
            return 0;
        }
    }
    return 1;
}

int main(int argc, char** argv) {
    int failures=0;
    int which=argc>1 ? atoi(argv[1]):0;
    int states=argc>2 ? atoi(argv[2]):380;
    FILE* out=argc>3 ? fopen(argv[3],"w"):nullptr;
    if (argc>3 && (!out || which)) return 2;
    for (int i=0;i<Count;++i) {
        if (!which || which==i+1) failures+=solve(i,states,out);
        fflush(stdout);
    }
    if (out) {
        if (!failures) {
            fprintf(out,"static const uint16_t* const demos[Count] = {");
            for (int i=0;i<Count;++i) fprintf(out,"demo%d,",i);
            fprintf(out,"};\n");
        }
        fclose(out);
    }
    return failures;
}
