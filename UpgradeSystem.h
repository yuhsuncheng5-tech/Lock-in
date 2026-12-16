#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

namespace upgrades {
enum Slot { Auto, Yellow, Green, Slots };
enum Style { Shot, Chain, Orbit, Slash, Frost, Energy, Split, Pierce, Bounce, Gravity,
             Wave, Fire, Thunder, Hole, Ice, Styles };
enum Stat { Health, Speed, Power, Haste, Focus, Magnet, Precision, Regen, Armor, Stats };
struct Trait { const char* label; int cap; };
struct Form {
    Slot slot;
    const char* name;
    const char* effect;
    Trait traits[6];
};
inline constexpr const char* slotNames[] = {"AUTO","YELLOW","GREEN"};
inline constexpr Trait stats[] = {
    {"Max HP +20 / heal 20",5},{"Move speed +10%",5},{"All damage +15%",5},
    {"Auto delay -10%",5},{"Skill cooldown -8%",4},{"Loot range +35%",4},
    {"Perfect width +12%",4},{"Heal 2 HP every 5s",5},{"Damage taken -5%",5}
};
inline constexpr Form forms[] = {
    {Auto,"Precision","Instant nearest hit",{{"Extra target +1",3},{"Critical chance +10%",5},{"Extra shot +1",2}}},
    {Auto,"Chain lightning","Arc to 2 more enemies",{{"Extra jump +1",4},{"Jump range +40",3},{"Falloff -5%",3}}},
    {Auto,"Orbit","Two circling orbs",{{"Orb count +1",3},{"Spin speed +25%",4},{"Orbit radius +15",3}}},
    {Auto,"Cleave","Slash a 120 degree fan",{{"Arc +30 degrees",4},{"Extra slash +1",2},{"Reach +30",4}}},
    {Auto,"Frost shot","Slow by 25% for 2s",{{"Extra shot +1",4},{"Slow +10%",3},{"Freeze on third hit",3},{"Ball size +25%",3}}},
    {Yellow,"Energy","Straight energy shot",{{"Extra shot +1",4},{"Blast radius +30",4},{"Splash damage +20%",4},{"Ball size +25%",3}}},
    {Yellow,"Split","Fork into two on contact",{{"Extra shot +1",4},{"Split depth +1",2},{"Child damage +10%",3},{"Ball size +25%",3}}},
    {Yellow,"Pierce","Pass through 1 enemy",{{"Extra shot +1",4},{"Pierce count +1",3},{"Per-hit power +10%",3},{"Ball size +25%",3}}},
    {Yellow,"Ricochet","Seek another enemy",{{"Extra shot +1",4},{"Extra bounce +1",3},{"Seek radius +50",3},{"Ball size +25%",3}}},
    {Yellow,"Gravity","Pull targets for 1.5s",{{"Extra shot +1",4},{"Pull radius +25",3},{"Duration +0.5s",3},{"Ball size +25%",3}}},
    {Green,"Shockwave","Burst around you",{{"Extra wave / 0.3s",4},{"Radius +20%",4},{"Knockback +25",3},{"Aftershock +1s",3}}},
    {Green,"Fireball","Burn the ground for 3s",{{"Extra shot +1",4},{"Fire radius +25%",3},{"Ground time +1s",3},{"Burn damage +10%",3},{"Spread fire on kill",3},{"Ball size +25%",3}}},
    {Green,"Thunder","Mark then strike",{{"Extra target +1",4},{"Repeat strike +1",2},{"Arc to +1 enemy",3},{"Stun +0.25s",3}}},
    {Green,"Black hole","Pull then detonate",{{"Pull speed +40",3},{"Pull radius +30",4},{"Duration +0.5s",3},{"Blast power +25%",3}}},
    {Green,"Ice nova","Freeze nearby enemies",{{"Freeze time +0.4s",3},{"Radius +25%",4},{"Frozen damage +15%",3},{"Death shards +2",3}}}
};
static_assert(std::size(forms)==Styles && std::size(stats)==Stats);
enum Kind { StatUp, Swap, Enhance, Rhythm };
struct Card {
    Kind kind;
    int id;
    int trait = 0;
    bool operator==(const Card& b) const { return kind==b.kind && id==b.id && trait==b.trait; }
};
using Levels = std::array<int,6>;

struct Build {
    std::array<Style,Slots> equipped{Shot,Energy,Wave};
    std::array<Levels,Styles> rank{};
    std::array<int,Stats> stat{};
    int combo = 0, resonance = 0;
    int rerolls = 2;
    Style lastSwap = Wave;
    std::array<Card,3> cards{};
    float power() const { return 1 + 0.15f*stat[Power]; }
    float tolerance() const { return 6 * (1 + 0.12f*stat[Precision]); }
    float cooldown() const { return 1 - 0.08f*stat[Focus]; }
    float tempo() const { return 1 - 0.10f*stat[Haste]; }

    void deal(int level, std::mt19937& rng, bool reroll=false) {
        if (reroll && !rerolls) return;
        std::vector<Card> pool;
        for (int i=0;i<Stats;++i)
            if (stat[i]<stats[i].cap) pool.push_back({StatUp,i});
        for (int i=0;i<Styles;++i) {
            if (equipped[forms[i].slot]!=i) pool.push_back({Swap,i});
            else for (int j=0;j<int(rank[i].size());++j)
                if (rank[i][j]<forms[i].traits[j].cap) pool.push_back({Enhance,i,j});
        }
        if (level%5==0) {
            if (combo<3) pool.push_back({Rhythm,0});
            if (resonance<2) pool.push_back({Rhythm,1});
        }
        std::shuffle(pool.begin(),pool.end(),rng);
        if (level==2 && !reroll) {
            // Show both new projectile families on the first offer.
            std::stable_partition(pool.begin(),pool.end(),[](Card c) {
                return c.kind==Swap && (c.id==Fire || c.id==Split);
            });
        }
        if (level==3 && !reroll) {
            std::stable_partition(pool.begin(),pool.end(),[&](Card c) {
                return c.kind==Enhance && c.id==lastSwap && c.trait==0;
            });
        }
        if (reroll) {
            --rerolls;
            std::stable_partition(pool.begin(),pool.end(),[&](Card c) {
                return std::find(cards.begin(),cards.end(),c)==cards.end();
            });
        }
        int n=0;
        auto pick = [&](Kind kind,int id=-1) {
            auto it=std::find_if(pool.begin(),pool.end(),[&](Card c) {
                return c.kind==kind && (id<0 || (kind==Swap ? int(forms[c.id].slot) : c.id)==id);
            });
            // At least twelve unequipped forms are always available as fallback.
            size_t index=it==pool.end()?0:static_cast<size_t>(it-pool.begin());
            cards[n++]=pool.at(index);
            pool.erase(pool.begin()+index);
        };
        if (level==2) {
            pick(Swap,Auto); pick(Swap,Yellow); pick(Swap,Green);
        } else if (level==3) {
            pick(Enhance,lastSwap); pick(StatUp); pick(Enhance);
        } else {
            pick(level%5==0 ? Rhythm : StatUp);
            pick(level>=6 && rng()%2 ? Enhance : Swap);
            pick(Enhance);
        }
    }
    void apply(Card c) {
        switch (c.kind) {
            case StatUp: ++stat[c.id]; break;
            case Swap:
                lastSwap=static_cast<Style>(c.id);
                equipped[forms[c.id].slot]=lastSwap;
                break;
            case Enhance: ++rank[c.id][c.trait]; break;
            case Rhythm: ++(c.id==0 ? combo : resonance); break;
        }
    }
};
}
