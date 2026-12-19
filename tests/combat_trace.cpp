// Deterministic combat regression trace.

#include "WeaponSystem.h"
#include <cstdio>
using namespace upgrades;
// Repeatable 20-second encounters. Keep the seed, update order and output format stable.
// Write frame data for all 125 attack combinations to standard output.
int main() {
    for (int seed = 0; seed < 125; seed++) {
        std::srand(seed);
        WaveSpawner world(2400, 2400);
        WeaponSystem weapon(world);
        Build build;
        build.equipped = {Style(seed % 5), Style(5 + seed / 5 % 5), Style(10 + seed / 25)};
        for (auto &r : build.rank)
            r.fill(1);
        PlayerSnapshot player{{1200, 1200}};
        for (int frame = 0; frame < 1200; frame++) {
            if (frame == 850) world.startBossFight(player);
            if (frame % 61 == 0) weapon.strong(frame % 2, player.pos, build, 1);
            weapon.update(1.f / 60, player.pos, build, 1);
            auto result = world.update(1.f / 60, player);
            printf("%d %d %d %a %d %d %d %zu\n", seed, frame, world.getKillCount(), result.damageToPlayer,
                   result.expGained, result.healGained, result.slowDebuffApplied, weapon.projectileCount());
            if (frame % 10 == 0)
                for (auto &enemy : world.getEnemies())
                    printf("%d %a %a %a %d\n", int(enemy->getType()), enemy->getPos().x, enemy->getPos().y,
                           enemy->getHp(), int(enemy->getAIState()));
        }
    }
}
