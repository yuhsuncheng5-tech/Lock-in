// Wave timing, enemy updates, hostile shots and rewards.

#include "WaveSpawner.h"
#include <cstdlib>
#include <cmath>
#include <algorithm>

// Set the world bounds used for spawning and movement.
WaveSpawner::WaveSpawner(float screenWidth, float screenHeight)
    : screenW(screenWidth), screenH(screenHeight) {
    reset();
}

// Clear arena state and start survival with the supplied difficulty.
void WaveSpawner::reset(StageConfig config) {
    difficulty = config;
    phase = GamePhase::SURVIVAL;
    elapsedTime = 0.0f;
    bossRemainingTime = StageConfig::bossSeconds;
    spawnTimer = 0.5f;
    killCount = 0;
    lastBossPhase = 1;
    arenaShrinking = false;
    arenaCenter = {screenW * 0.5f, screenH * 0.5f};
    arenaRadius = 1100.0f;
    enemies.clear();
    drops.clear();
    enemyProjectiles.clear();
    impacts.clear();
}

// Stop wave spawning and add the boss without removing surviving enemies.
void WaveSpawner::startBossFight(const PlayerSnapshot &player) {
    if (phase != GamePhase::SURVIVAL || !player.isAlive) return;
    phase = GamePhase::BOSS_FIGHT;
    lastBossPhase = 1;
    arenaShrinking = false;
    arenaRadius = 1100.0f;
    spawnBoss(player);
}

// Advance the arena by dt seconds and return hits and pickups for the player.
WaveSpawner::FrameCombatResult WaveSpawner::update(float dt, const PlayerSnapshot &player,
                                                   float magnetRadius) {
    FrameCombatResult result;

    if (phase == GamePhase::VICTORY || phase == GamePhase::GAME_OVER) {
        return result;
    }

    if (!player.isAlive) {
        phase = GamePhase::GAME_OVER;
        return result;
    }

    // 1. 階段時間與生怪控制
    if (phase == GamePhase::SURVIVAL) {
        elapsedTime += dt;

        // 進入 Boss 戰時保留場上敵人，停止增援。
        if (elapsedTime >= StageConfig::survivalSeconds) {
            elapsedTime = StageConfig::survivalSeconds;
            startBossFight(player);
        } else {
            float progress = elapsedTime / 300.0f;
            float currentInterval = std::max(0.25f, (1.1f - progress * 0.85f) / difficulty.frequency());

            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                spawnWaveEnemy(player);
                if (elapsedTime > StageConfig::survivalSeconds * 0.8) {
                    spawnWaveEnemy(player);
                }
                spawnTimer = currentInterval;
            }
        }
    } else if (phase == GamePhase::BOSS_FIGHT) {
        bossRemainingTime -= dt;
        if (bossRemainingTime <= 0.0f) {
            bossRemainingTime = 0.0f;
            phase = GamePhase::GAME_OVER;
            return result;
        }
    }

    // 2. 更新所有怪物移動、玩家碰撞傷害與 Boss 階段切換
    Vec2 bossCurrentPos{screenW * 0.5f, screenH * 0.5f};

    for (auto &enemy : enemies) {
        if (!enemy->isAlive()) continue;

        result.damageToPlayer += enemy->update(dt, player) * difficulty.damage();

        Vec2 castOrigin, castDir;
        if (enemy->consumeProjectileRequest(castOrigin, castDir)) {
            enemyProjectiles.push_back(
                {castOrigin, {castDir.x * 290.0f, castDir.y * 290.0f}, 560.0f, 10.0f * difficulty.damage()});
        }

        if (enemy->isBoss()) {
            int currentBossPhase = enemy->getBossPhase();
            if (currentBossPhase > lastBossPhase) {
                lastBossPhase = currentBossPhase;
                bossCurrentPos = enemy->getPos();

                // Boss 血量剩最後 1/3（進入第三階段）時開啟地圖縮圈
                if (currentBossPhase == 3 && !arenaShrinking) {
                    arenaShrinking = true;
                    arenaCenter = {std::clamp(bossCurrentPos.x, 420.0f, screenW - 420.0f),
                                   std::clamp(bossCurrentPos.y, 420.0f, screenH - 420.0f)};
                    arenaRadius = 850.0f;
                }
            }
        }
    }

    // 縮圈更新與圈外毒圈傷害
    if (arenaShrinking && phase == GamePhase::BOSS_FIGHT) {
        if (arenaRadius > minArenaRadius) {
            arenaRadius = std::max(minArenaRadius, arenaRadius - 35.0f * dt);
        }

        float dx = player.pos.x - arenaCenter.x;
        float dy = player.pos.y - arenaCenter.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist > arenaRadius) {
            result.damageToPlayer += 18.0f * dt;
        }
    }

    // Remove defeated enemies after processing their rewards.
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const auto &e) { return !e->isAlive(); }),
                  enemies.end());

    // 2.5 更新遠程法師減速法術彈
    updateEnemyProjectiles(dt, player, result);

    // 3. 更新掉落物磁吸與撿取
    for (auto &drop : drops) {
        if (drop.isCollected()) continue;

        drop.update(dt, player, magnetRadius);
        if (drop.checkPickup(player)) {
            if (drop.getType() == DropType::EXP_GEM) {
                result.expGained += drop.getValue();
            } else if (drop.getType() == DropType::HEAL_PACK) {
                result.healGained += drop.getValue();
            }
        }
    }

    // Remove pickups already claimed by the player.
    drops.erase(std::remove_if(drops.begin(), drops.end(), [](const DropItem &d) { return d.isCollected(); }),
                drops.end());

    return result;
}

// Draw the arena boundary, enemies, hostile effects and drops.
void WaveSpawner::draw(const SpriteAssets &spriteAssets) const {
    if (arenaShrinking && phase == GamePhase::BOSS_FIGHT) {
        al_draw_circle(arenaCenter.x, arenaCenter.y, arenaRadius + 120.0f, al_map_rgba(180, 30, 30, 35),
                       240.0f);
        al_draw_circle(arenaCenter.x, arenaCenter.y, arenaRadius, al_map_rgb(245, 55, 55), 5.0f);
        al_draw_circle(arenaCenter.x, arenaCenter.y, arenaRadius - 6.0f, al_map_rgba(255, 140, 140, 120),
                       2.0f);
    }

    for (const auto &drop : drops) {
        drop.draw();
    }
    for (const auto &enemy : enemies) {
        enemy->draw(spriteAssets);
    }
    for (const auto &ep : enemyProjectiles) {
        al_draw_filled_circle(ep.pos.x, ep.pos.y, 8.0f, al_map_rgb(165, 65, 245));
        al_draw_filled_circle(ep.pos.x, ep.pos.y, 4.0f, al_map_rgb(235, 195, 255));
    }
    for (auto &impact : impacts)
        al_draw_circle(impact.pos.x, impact.pos.y, 52 * (1 - impact.life / 0.3f), al_map_rgb(193, 115, 255),
                       2);
}

// Overlay enemy hitboxes for debugging.
void WaveSpawner::drawColliders() const {
    for (const auto &enemy : enemies)
        if (enemy->isAlive()) {
            CircleCollider c = enemy->getCollider();
            al_draw_circle(c.center.x, c.center.y, c.radius, al_map_rgb(255, 80, 220), 1.5f);
        }
}

// Move hostile shots and accumulate player hit effects in the supplied result.
void WaveSpawner::updateEnemyProjectiles(float dt, const PlayerSnapshot &player, FrameCombatResult &result) {
    constexpr float epRadius = 8.0f;
    for (auto &impact : impacts)
        impact.life -= dt;
    // Remove impact animations that have finished.
    impacts.erase(std::remove_if(impacts.begin(), impacts.end(), [](auto &i) { return i.life <= 0; }),
                  impacts.end());
    for (auto &ep : enemyProjectiles) {
        float dx = ep.velocity.x * dt;
        float dy = ep.velocity.y * dt;
        ep.pos.x += dx;
        ep.pos.y += dy;
        ep.remaining -= std::hypot(dx, dy);

        CircleCollider epCol{ep.pos, epRadius};
        if (epCol.overlaps({player.pos, player.radius})) {
            result.damageToPlayer += ep.damage;
            result.slowDebuffApplied = true;
            ep.remaining = 0.0f;
            impacts.push_back({player.pos, 0.3f});
        }

        if (ep.pos.x < -epRadius || ep.pos.x > screenW + epRadius || ep.pos.y < -epRadius ||
            ep.pos.y > screenH + epRadius) {
            ep.remaining = 0.0f;
        }
    }

    // Discard hostile shots with no remaining travel.
    enemyProjectiles.erase(std::remove_if(enemyProjectiles.begin(), enemyProjectiles.end(),
                                          [](const EnemyProjectile &ep) { return ep.remaining <= 0.0f; }),
                           enemyProjectiles.end());
}

// Apply damage, handle rewards and return whether this hit killed the enemy.
bool WaveSpawner::dealDamage(Enemy &enemy, float damage) {
    if (!enemy.takeDamage(damage)) return false;
    onEnemyKilled(enemy);
    return true;
}
// Damage overlapping live enemies and return the number hit.
int WaveSpawner::damageEnemiesInCircle(Vec2 center, float radius, float damage) {
    int hitCount = 0;
    CircleCollider attackCol{center, radius};

    for (auto &enemy : enemies) {
        if (!enemy->isAlive()) continue;

        if (enemy->getCollider().overlaps(attackCol)) {
            hitCount++;
            dealDamage(*enemy, damage);
        }
    }
    return hitCount;
}

// Choose a wave enemy and spawn it relative to the player.
void WaveSpawner::spawnWaveEnemy(const PlayerSnapshot &player) {
    Vec2 spawnPos = getRandomOffscreenPos(player);

    float hpScale = 1.0f + (elapsedTime / 60.0f) * 0.25f;

    int roll = std::rand() % 100;
    EnemyType chosenType = EnemyType::NORMAL;

    if (difficulty.stage == 3 && roll < 40) {
        // Alternate ranged pressure and charges every 15 seconds.
        chosenType = int(elapsedTime / 15) % 2 ? EnemyType::CHARGER : EnemyType::RANGED;
    } else if (elapsedTime >= StageConfig::survivalSeconds * 0.5) {
        if (roll < 45)
            chosenType = EnemyType::NORMAL;
        else if (roll < 65)
            chosenType = EnemyType::CHARGER;
        else if (roll < 85)
            chosenType = EnemyType::RANGED;
        else
            chosenType = EnemyType::TANK;
    } else if (elapsedTime >= 25.0f) {
        if (roll >= 80)
            chosenType = EnemyType::RANGED;
        else if (roll >= 60)
            chosenType = EnemyType::CHARGER;
    } else if (difficulty.stage == 2 && roll >= 80) {
        chosenType = EnemyType::RANGED;
    }
    enemies.push_back(makeEnemy(chosenType, spawnPos, hpScale * difficulty.health()));
}

// Create the stage boss with difficulty-adjusted HP near the player.
void WaveSpawner::spawnBoss(const PlayerSnapshot &player) {
    Vec2 bossPos{std::clamp(player.pos.x, 120.0f, screenW - 120.0f),
                 std::clamp(player.pos.y - 260.0f, 120.0f, screenH - 120.0f)};
    if (player.pos.y < 320.0f) {
        bossPos.y = std::clamp(player.pos.y + 260.0f, 120.0f, screenH - 120.0f);
    }
    enemies.push_back(makeEnemy(EnemyType::BOSS, bossPos, difficulty.bossHealth()));
}

// Count the kill and handle drops or boss victory.
void WaveSpawner::onEnemyKilled(const Enemy &enemy) {
    killCount++;

    if (enemy.isBoss()) {
        phase = GamePhase::VICTORY;
        return;
    }

    drops.emplace_back(DropType::EXP_GEM, enemy.getPos(), enemy.getExpReward());

    if ((std::rand() % 100) < 5) {
        Vec2 offsetPos{enemy.getPos().x + 10.0f, enemy.getPos().y + 10.0f};
        drops.emplace_back(DropType::HEAL_PACK, offsetPos, 20);
    }
}

// Return a random spawn point relative to the player within world bounds.
Vec2 WaveSpawner::getRandomOffscreenPos(const PlayerSnapshot &player) const {
    float angle = (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * 6.283185f;
    float spawnRadius = 660.0f;

    float x = player.pos.x + std::cos(angle) * spawnRadius;
    float y = player.pos.y + std::sin(angle) * spawnRadius;

    x = std::clamp(x, 30.0f, screenW - 30.0f);
    y = std::clamp(y, 30.0f, screenH - 30.0f);
    return {x, y};
}
