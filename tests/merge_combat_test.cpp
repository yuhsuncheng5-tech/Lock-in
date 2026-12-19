// Enemy and battle integration tests.

#include "WaveSpawner.h"
#include <cassert>
#include <cmath>
#include <vector>

// Check how difficulty settings affect combat.
static void difficultyScaling() {
    PlayerSnapshot player{{1200, 1200}};
    WaveSpawner standard(2400, 2400), custom(2400, 2400);
    custom.reset({1, {2, 2, 2}});
    for (int frame = 0; frame < 90; ++frame) {
        standard.update(1.f / 60, player);
        custom.update(1.f / 60, player);
    }
    assert(custom.getEnemies().size() > standard.getEnemies().size());
    assert(std::abs(custom.getEnemies().front()->getHp() / standard.getEnemies().front()->getHp() - 1.3f) <
           0.001f);
    StageConfig maximum{3, {2, 2, 2}};
    assert(maximum.bonus() == 160 && std::abs(maximum.frequency() - 1.5f) < 0.001f);
    custom.reset(maximum);
    custom.startBossFight(player);
    auto &boss = *custom.getEnemies().back();
    custom.displace(boss, {0, 200});
    float damage = 0;
    for (int i = 0; i < 30; ++i)
        damage += custom.update(1.f / 60, player).damageToPlayer;
    assert(std::abs(damage - 1.4f * boss.getContactDamage()) < 0.001f);
}

// Run difficulty and combat assertions through the spawner interface.
int main() {
    difficultyScaling();
    PlayerSnapshot player;
    player.pos = {1200.0f, 1200.0f};
    WaveSpawner waves(2400.0f, 2400.0f);
    // Spawning before the boss and forcing it must preserve existing enemies.
    waves.update(0.6f, player);
    const auto before = waves.getEnemies().size();
    assert(before > 0);
    waves.startBossFight(player);
    assert(waves.getPhase() == GamePhase::BOSS_FIGHT);
    assert(waves.getEnemies().size() == before + 1);
    waves.startBossFight(player);
    assert(waves.getEnemies().size() == before + 1);
    // No extra enemies are spawned on boss phase changes.
    Vec2 boss = waves.getEnemies().back()->getPos();
    waves.damageEnemiesInCircle(boss, 0.0f, 2700.0f);
    waves.update(1.0f / 60.0f, player);
    assert(waves.isArenaShrinking());
    assert(waves.getEnemies().size() <= before + 1);

    WaveSpawner natural(2400.0f, 2400.0f);
    constexpr float dt = 1.0f / 60;
    for (int frame = 1; frame < 90 * 60; ++frame) natural.update(dt, player);
    assert(natural.getPhase() == GamePhase::SURVIVAL);
    auto existing = natural.getEnemies().size();
    natural.update(dt, player);
    assert(natural.getPhase() == GamePhase::BOSS_FIGHT);
    assert(natural.getElapsedTime() == 90 && natural.getBossRemainingTime() == 90);
    assert(natural.getEnemies().size() == existing + 1);
    assert(natural.getEnemies().back()->isBoss());
    for (int frame = 1; frame < 90 * 60; ++frame) natural.update(dt, player);
    assert(natural.getPhase() == GamePhase::BOSS_FIGHT);
    assert(natural.getEnemies().size() == existing + 1);
    natural.update(dt, player);
    assert(natural.getPhase() == GamePhase::GAME_OVER);

    Charger charger({1000.0f, 1200.0f});
    charger.update(1.0f, player);
    assert(charger.getAIState() == EnemyAIState::CHARGE);
    charger.update(0.8f, player);
    assert(charger.getAIState() == EnemyAIState::DASH);

    Boss bossEnemy({0.0f, 0.0f});
    assert(bossEnemy.getBossPhase() == 1);
    bossEnemy.takeDamage(1500.0f);
    assert(bossEnemy.getBossPhase() == 2);
    bossEnemy.takeDamage(1100.0f);
    assert(bossEnemy.getBossPhase() == 3);

    EnemyList enemies;
    enemies.push_back(makeEnemy(EnemyType::NORMAL, Vec2{0, 0}));
    auto firstId = enemies.front()->getId();
    for (int i = 0; i < 100; ++i)
        enemies.push_back(makeEnemy(EnemyType::CHARGER, Vec2{0, 0}));
    assert(enemies.front()->getId() == firstId);
    assert(enemies.back()->getId() != firstId);
}
