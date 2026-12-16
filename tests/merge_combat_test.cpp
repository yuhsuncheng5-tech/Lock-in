#include "../WaveSpawner.h"
#include <cassert>
#include <vector>

int main() {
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
    Vec2 boss = waves.getEnemies().back().getPos();
    waves.damageEnemiesInCircle(boss, 0.0f, 2700.0f);
    waves.update(1.0f / 60.0f, player);
    assert(waves.isArenaShrinking());
    assert(waves.getEnemies().size() <= before + 1);

    WaveSpawner natural(2400.0f, 2400.0f);
    natural.update(149.0f, player);
    auto existing = natural.getEnemies().size();
    natural.update(1.0f, player);
    assert(natural.getPhase() == GamePhase::BOSS_FIGHT);
    assert(natural.getEnemies().size() == existing + 1);

    Enemy charger(EnemyType::CHARGER, {1000.0f, 1200.0f});
    charger.update(1.0f, player);
    assert(charger.getAIState() == EnemyAIState::CHARGE);
    charger.update(0.8f, player);
    assert(charger.getAIState() == EnemyAIState::DASH);

    Enemy bossEnemy(EnemyType::BOSS, {0.0f, 0.0f});
    assert(bossEnemy.getBossPhase() == 1);
    bossEnemy.takeDamage(1500.0f);
    assert(bossEnemy.getBossPhase() == 2);
    bossEnemy.takeDamage(1100.0f);
    assert(bossEnemy.getBossPhase() == 3);

    std::vector<Enemy> enemies;
    enemies.emplace_back(EnemyType::NORMAL, Vec2{0, 0});
    auto firstId = enemies.front().getId();
    for (int i = 0; i < 100; ++i) enemies.emplace_back(EnemyType::CHARGER, Vec2{0, 0});
    assert(enemies.front().getId() == firstId);
    assert(enemies.back().getId() != firstId);
}
