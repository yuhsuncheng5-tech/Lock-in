// Player progression and timing regression tests.

#include "Player.h"
#include "TimingRing.h"
#include <cassert>
#include <cmath>

// Check timing grades, cooldowns and penalties.
static void timing() {
    using Result = TimingRing::Result;
    TimingRing ring;
    assert(ring.ready() && ring.judge(6) == Result::Miss);
    ring.update(0.5f);
    assert(ring.judge(6) == Result::Good);
    ring.update(1.f / 6);
    assert(ring.judge(6) == Result::Perfect);
    ring.resolve(Result::NoTarget, 1);
    assert(ring.ready() && ring.judge(6) == Result::Perfect);
    ring.resolve(Result::Perfect, 1);
    assert(!ring.ready());
    ring.update(1);
    assert(ring.ready() && ring.judge(6) == Result::Miss);
    ring.resolve(Result::Miss, 1);
    ring.update(0.25f);
    assert(!ring.ready());
    ring.update(0.25f);
    assert(ring.ready());
    ring.slow();
    ring.update(1);
    assert(ring.slowed() && ring.judge(6) == Result::Good);
}
// Check player progression and upgrade choices.
static void progression() {
    SaveData save;
    save.run = {};
    save.metaHpLv = 2;
    save.metaSpdLv = 0;
    Player hero;
    hero.reset({500, 500}, save);
    assert(hero.health() == 140);
    hero.move(1, 1, 1, 2400, 2400);
    auto pos = hero.snapshot().pos;
    assert(std::abs(std::hypot(pos.x - 500, pos.y - 500) - 230) < 0.001f);
    hero.gainExp(69);
    assert(hero.pending() == 2 && hero.currentLevel() == 3 && hero.offerLevel() == 2);
    assert(hero.experience() == 1 && hero.threshold() == 46);
    hero.chooseUpgrade(3);
    assert(hero.pending() == 2);
    hero.chooseUpgrade(2);
    assert(hero.pending() == 1 && hero.offerLevel() == 3);
    hero.chooseUpgrade(0);
    assert(!hero.pending() && hero.loadout().rank[upgrades::Fire][0] == 1);
    hero.takeDamage(1000);
    hero.heal(20);
    assert(!hero.snapshot().isAlive && hero.health() == 0);
    hero.reset({500, 500}, save);
    assert(hero.snapshot().isAlive && hero.health() == 140 && hero.currentLevel() == 1);
    assert(hero.loadout().rank[upgrades::Fire][0] == 0);
}
// Run timing and player progression assertions.
int main() {
    timing();
    progression();
}
