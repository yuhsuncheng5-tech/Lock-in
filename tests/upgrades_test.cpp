// Upgrade offers and weapon behavior tests.

#include "WeaponSystem.h"
#include "UpgradeUI.h"
#include <cassert>
#include <cmath>
using namespace upgrades;

// Check card eligibility, rerolls, layout and fallback offers.
static void cards() {
    std::mt19937 rng(123);
    Build b;
    b.deal(2, rng);
    assert(b.cards[1].id == Split && b.cards[2].id == Fire);
    b.apply(b.cards[2]);
    b.deal(3, rng);
    assert(b.cards[0].kind == Enhance && b.cards[0].id == Fire && b.cards[0].trait == 0);
    b.apply(b.cards[0]);
    b.apply({Swap, Wave});
    b.apply({Swap, Fire});
    assert(b.rank[Fire][0] == 1 && !b.rank[Energy][0]);
    b.deal(4, rng);
    b.deal(4, rng, true);
    b.deal(4, rng, true);
    auto last = b.cards;
    b.deal(4, rng, true);
    assert(b.cards == last && !b.rerolls);
    for (int level = 5; level < 500; ++level) {
        b.deal(level, rng);
        for (int i = 0; i < 3; ++i) {
            Card c = b.cards[i];
            assert(!(c == b.cards[(i + 1) % 3]));
            if (c.kind == Swap) assert(c.id != b.equipped[forms[c.id].slot]);
            if (c.kind == Enhance) {
                assert(c.id == b.equipped[forms[c.id].slot]);
                assert(b.rank[c.id][c.trait] < forms[c.id].traits[c.trait].cap);
            }
            if (c.kind == StatUp) assert(b.stat[c.id] < stats[c.id].cap);
        }
        b.apply(b.cards[rng() % 3]);
    }
    assert(cardAt(210, 350) == 0 && cardAt(512, 350) == 1 && cardAt(814, 350) == 2);
    assert(cardAt(360, 350) == -1 && rerollAt(512, 505));
    for (int i = 0; i < Stats; ++i)
        b.stat[i] = stats[i].cap;
    for (int s = 0; s < Styles; ++s)
        for (int i = 0; i < int(b.rank[s].size()); ++i)
            b.rank[s][i] = forms[s].traits[i].cap;
    b.combo = 3;
    b.resonance = 2;
    b.deal(50, rng);
    for (Card c : b.cards)
        assert(c.kind == Swap);
}

// Keep the boss stationary to measure damage independently of AI and auto shots.
// Provide a repeatable boss encounter for weapon tests.
struct Arena {
    WaveSpawner world{2400, 2400};
    WeaponSystem weapons{world};
    Build b;
    Vec2 p{1200, 1200};
    // Spawn a boss and equip the initial test loadout.
    Arena() {
        world.startBossFight({p});
        b.equipped = {Orbit, Split, Fire};
    }
    // Advance weapon simulation for the requested number of frames at 60 Hz.
    void run(int frames) {
        for (int i = 0; i < frames; ++i)
            weapons.update(1.f / 60, p, b, 1);
    }
    // Return the HP lost by the test boss.
    float dealt() const { return 3600 - world.getEnemies().front()->getHp(); }
};
// Check projectile counts, damage timing, combos and lethal hits.
static void combat() {
    // A narrow test arena makes all spawn points coincide. Each generation
    // must skip its ancestors' targets and stop even with more enemies present.
    WaveSpawner group(60, 60);
    PlayerSnapshot center{{30, 30}};
    for (int i = 0; i < 10; ++i)
        group.update(1.1f, center);
    WeaponSystem forks(group);
    Build forkBuild;
    forkBuild.equipped = {Orbit, Split, Wave};
    forkBuild.rank[Split][1] = 2;
    assert(forks.strong(false, center.pos, forkBuild, 1));
    for (size_t expected : {2, 4, 8, 0}) {
        forks.update(1.f / 60, center.pos, forkBuild, 1);
        assert(forks.projectileCount() == expected);
    }
    Arena a;
    assert(a.weapons.strong(true, a.p, a.b, 1));
    a.run(21);
    assert(a.dealt() == 80);
    a.run(179);
    assert(std::abs(a.dealt() - 113.333f) < 0.01f);
    a.run(181);
    assert(std::abs(a.dealt() - 120) < 0.01f);
    Arena overlap;
    overlap.b.rank[Fire][2] = 1;
    for (int i = 0; i < 2; ++i)
        overlap.weapons.strong(true, overlap.p, overlap.b, 1);
    overlap.run(21 + 360);
    assert(std::abs(overlap.dealt() - 240) < 0.01f); // two direct hits, two consecutive burns
    Arena split;
    split.b.rank[Split][1] = 2;
    split.weapons.strong(false, split.p, split.b, 1);
    split.run(21);
    assert(split.weapons.projectileCount() == 2);
    split.run(60);
    assert(split.dealt() == 40 && !split.weapons.projectileCount());
    split.b.rank[Fire][0] = 4;
    split.weapons.strong(true, split.p, split.b, 1);
    assert(split.weapons.projectileCount() == 5);
    split.weapons.reset();
    assert(!split.weapons.projectileCount() && !split.weapons.perfectCount());
    Arena wave;
    wave.b.equipped[Green] = Wave;
    wave.b.rank[Wave][0] = 4;
    wave.weapons.strong(true, wave.p, wave.b, 1);
    assert(wave.dealt() == 0);
    wave.p.y -= 260;
    wave.run(17);
    assert(wave.dealt() == 0);
    wave.run(1);
    assert(wave.dealt() == 48);
    wave.run(54);
    assert(wave.dealt() == 192);
    Arena combo;
    combo.b.combo = 1;
    combo.weapons.strong(false, combo.p, combo.b, 1);
    combo.weapons.strong(true, combo.p, combo.b, 1);
    combo.run(21);
    assert(combo.dealt() == 144);
    Arena lethal;
    lethal.world.damageEnemiesInCircle({1200, 940}, 1, 3490);
    lethal.weapons.strong(true, lethal.p, lethal.b, 1);
    lethal.run(210);
    assert(lethal.world.getKillCount() == 1 && lethal.world.getPhase() == GamePhase::VICTORY);
}
// Run offer and combat checks across weapon combinations.
int main() {
    cards();
    combat();
    for (int i = Shot; i <= Frost; ++i)
        for (int j = Energy; j <= Gravity; ++j)
            for (int k = Wave; k <= Ice; ++k) {
                Arena a;
                a.b.equipped = {Style(i), Style(j), Style(k)};
                for (auto s : a.b.equipped)
                    for (int t = 0; t < int(a.b.rank[s].size()); ++t)
                        a.b.rank[s][t] = forms[s].traits[t].cap;
                a.b.resonance = 2;
                for (int n = 0; n < 4; ++n) {
                    assert(a.weapons.strong(n > 0, a.p, a.b, 1));
                    a.run(60);
                }
                assert(a.dealt() > 0);
            }
}
