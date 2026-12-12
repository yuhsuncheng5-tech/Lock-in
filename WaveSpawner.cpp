#include "WaveSpawner.h"
#include <cstdlib>
#include <cmath>
#include <algorithm>

WaveSpawner::WaveSpawner(float screenWidth, float screenHeight)
    : screenW(screenWidth), screenH(screenHeight) {
    reset();
}

void WaveSpawner::reset() {
    phase = GamePhase::SURVIVAL;
    elapsedTime = 0.0f;
    bossRemainingTime = 90.0f;
    spawnTimer = 0.5f;
    killCount = 0;
    enemies.clear();
    drops.clear();
    projectiles.clear();
    particles.clear();
    ripples.clear();
}

WaveSpawner::FrameCombatResult WaveSpawner::update(float dt, const PlayerSnapshot& player, float magnetRadius) {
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

        // 滿 5 分鐘（300 秒）準時進入 Boss 戰
        if (elapsedTime >= 300.0f) {
            elapsedTime = 300.0f;
            phase = GamePhase::BOSS_FIGHT;
            enemies.clear(); // 清空場上雜魚，讓玩家專心單挑 Boss
            spawnBoss(player);
        } else {
            // 生怪間隔隨時間縮短：開局每 1.1 秒 1 隻 -> 4 分鐘後最快每 0.25 秒 1 隻
            float progress = elapsedTime / 300.0f; // 0.0 ~ 1.0
            float currentInterval = std::max(0.25f, 1.1f - progress * 0.85f);

            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                spawnWaveEnemy(player);
                // 3 分鐘後每次額外多刷 1 隻，營造後期怪海壓迫感
                if (elapsedTime > 180.0f) {
                    spawnWaveEnemy(player);
                }
                spawnTimer = currentInterval;
            }
        }
    } else if (phase == GamePhase::BOSS_FIGHT) {
        bossRemainingTime -= dt;
        if (bossRemainingTime <= 0.0f) {
            bossRemainingTime = 0.0f;
            phase = GamePhase::GAME_OVER; // 90 秒內未擊殺 Boss 判定失敗
            return result;
        }
    }

    updateProjectiles(dt);
    if (phase == GamePhase::VICTORY) return result;

    // 2. 更新所有怪物移動與玩家碰撞傷害
    CircleCollider playerCol{ player.pos, player.radius };
    for (auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;

        enemy.update(dt, player);

        if (enemy.getCollider().overlaps(playerCol)) {
            // 回傳每秒接觸傷害（由玩家端決定無敵幀或扣血邏輯）
            result.damageToPlayer += enemy.getContactDamage() * dt;
        }
    }

    // 移除已死亡的怪物
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return !e.isAlive(); }),
        enemies.end()
    );

    // 3. 更新掉落物磁吸與撿取
    for (auto& drop : drops) {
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

    // 移除已撿取的掉落物
    drops.erase(
        std::remove_if(drops.begin(), drops.end(), [](const DropItem& d) { return d.isCollected(); }),
        drops.end()
    );

    return result;
}

void WaveSpawner::draw() const {
    for (const auto& drop : drops) {
        drop.draw();
    }
    for (const auto& enemy : enemies) {
        enemy.draw();
    }
    for (const auto& particle : particles) {
        float fade = std::max(0.0f, particle.life / 0.3f);
        al_draw_filled_circle(particle.pos.x, particle.pos.y, 2.5f * fade,
                              al_map_rgb(static_cast<int>(255 * fade), static_cast<int>(200 * fade), 25));
    }
    for (const auto& projectile : projectiles) {
        al_draw_filled_circle(projectile.pos.x, projectile.pos.y, 9.0f, al_map_rgb(255, 185, 30));
        al_draw_filled_circle(projectile.pos.x, projectile.pos.y, 5.0f, al_map_rgb(255, 245, 150));
    }
    for (const auto& ripple : ripples) {
        float progress = 1.0f - ripple.life / 0.3f;
        float fade = std::max(0.0f, ripple.life / 0.3f);
        al_draw_circle(ripple.pos.x, ripple.pos.y, 8.0f + 55.0f * progress,
                       al_map_rgb(static_cast<int>(255 * fade), static_cast<int>(210 * fade), 30), 3.0f);
    }
}

bool WaveSpawner::fireYellowProjectile(Vec2 origin, float targetRange) {
    if (phase != GamePhase::SURVIVAL && phase != GamePhase::BOSS_FIGHT) return false;
    const Enemy* target = nullptr;
    float closestSq = targetRange * targetRange;
    for (const auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;
        float dx = enemy.getPos().x - origin.x, dy = enemy.getPos().y - origin.y;
        float distanceSq = dx * dx + dy * dy;
        if (distanceSq <= closestSq) { closestSq = distanceSq; target = &enemy; }
    }
    if (!target) return false;
    float dx = target->getPos().x - origin.x, dy = target->getPos().y - origin.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    Vec2 direction = distance > 0.001f ? Vec2{dx / distance, dy / distance} : Vec2{1.0f, 0.0f};
    projectiles.push_back({origin, direction, 600.0f, 0.0f});
    return true;
}

void WaveSpawner::updateProjectiles(float dt) {
    constexpr float speed = 600.0f, projectileRadius = 9.0f;
    for (auto& particle : particles) {
        particle.pos.x += particle.velocity.x * dt;
        particle.pos.y += particle.velocity.y * dt;
        particle.life -= dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.0f; }), particles.end());
    for (auto& ripple : ripples) ripple.life -= dt;
    ripples.erase(std::remove_if(ripples.begin(), ripples.end(), [](const Ripple& r) { return r.life <= 0.0f; }), ripples.end());

    for (auto& projectile : projectiles) {
        float step = std::min(speed * dt, projectile.remaining);
        float earliest = step + 1.0f;
        Enemy* hit = nullptr;
        // Sweep the complete movement segment to avoid tunnelling through enemies.
        for (auto& enemy : enemies) {
            if (!enemy.isAlive()) continue;
            float dx = enemy.getPos().x - projectile.pos.x, dy = enemy.getPos().y - projectile.pos.y;
            float along = dx * projectile.direction.x + dy * projectile.direction.y;
            float radius = enemy.getCollider().radius + projectileRadius;
            float perpendicularSq = dx * dx + dy * dy - along * along;
            if (perpendicularSq > radius * radius) continue;
            float offset = std::sqrt(std::max(0.0f, radius * radius - perpendicularSq));
            float entry = along - offset;
            if (along + offset < 0.0f || entry > step) continue;
            entry = std::max(0.0f, entry);
            if (entry < earliest) { earliest = entry; hit = &enemy; }
        }
        float distance = hit ? earliest : step;
        projectile.pos.x += projectile.direction.x * distance;
        projectile.pos.y += projectile.direction.y * distance;
        projectile.remaining -= distance;
        projectile.trailTimer -= dt;
        if (projectile.trailTimer <= 0.0f) {
            Vec2 side{-projectile.direction.y, projectile.direction.x};
            particles.push_back({projectile.pos, {side.x * 45.0f, side.y * 45.0f}, 0.3f});
            particles.push_back({projectile.pos, {-side.x * 45.0f, -side.y * 45.0f}, 0.3f});
            projectile.trailTimer = 0.05f;
        }
        if (hit) {
            ripples.push_back({projectile.pos, 0.3f});
            if (hit->takeDamage(40.0f)) onEnemyKilled(*hit);
            projectile.remaining = 0.0f;
        }
        if (projectile.pos.x < -projectileRadius || projectile.pos.x > screenW + projectileRadius ||
            projectile.pos.y < -projectileRadius || projectile.pos.y > screenH + projectileRadius)
            projectile.remaining = 0.0f;
    }
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return p.remaining <= 0.0f; }), projectiles.end());
}

int WaveSpawner::damageEnemiesInSector(Vec2 origin, float radius, float damage, Vec2* outDirection) {
    Vec2 direction{1.0f, 0.0f};
    float closestSq = radius * radius;
    for (const auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;
        float dx = enemy.getPos().x - origin.x, dy = enemy.getPos().y - origin.y;
        float d = dx * dx + dy * dy;
        if (d > 0.0001f && d <= closestSq) {
            closestSq = d;
            float length = std::sqrt(d);
            direction = {dx / length, dy / length};
        }
    }
    if (outDirection) *outDirection = direction;
    int hits = 0;
    for (auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;
        float dx = enemy.getPos().x - origin.x, dy = enemy.getPos().y - origin.y;
        float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= radius + enemy.getCollider().radius &&
            (distance < 0.001f || (dx * direction.x + dy * direction.y) / distance >= 0.7071f)) {
            ++hits;
            if (enemy.takeDamage(damage)) onEnemyKilled(enemy);
        }
    }
    return hits;
}

int WaveSpawner::damageEnemiesInCircle(Vec2 center, float radius, float damage) {
    int hitCount = 0;
    CircleCollider attackCol{ center, radius };

    for (auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;

        if (enemy.getCollider().overlaps(attackCol)) {
            hitCount++;
            if (enemy.takeDamage(damage)) {
                onEnemyKilled(enemy);
            }
        }
    }
    return hitCount;
}

bool WaveSpawner::damageClosestEnemy(Vec2 origin, float maxRange, float damage, Vec2* outHitPos) {
    Enemy* closest = nullptr;
    float bestDistSq = maxRange * maxRange;

    for (auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;

        float dx = enemy.getPos().x - origin.x;
        float dy = enemy.getPos().y - origin.y;
        float distSq = dx * dx + dy * dy;

        if (distSq <= bestDistSq) {
            bestDistSq = distSq;
            closest = &enemy;
        }
    }

    if (closest != nullptr) {
        if (outHitPos != nullptr) {
            *outHitPos = closest->getPos();
        }
        if (closest->takeDamage(damage)) {
            onEnemyKilled(*closest);
        }
        return true;
    }
    return false;
}

void WaveSpawner::spawnWaveEnemy(const PlayerSnapshot& player) {
    Vec2 spawnPos = getRandomOffscreenPos(player);

    // 怪物血量隨經過分鐘數線性成長（每分鐘 +25% 血量）
    float hpScale = 1.0f + (elapsedTime / 60.0f) * 0.25f;

    int roll = std::rand() % 100;
    EnemyType chosenType = EnemyType::NORMAL;

    if (elapsedTime < 60.0f) {
        // 第 1 分鐘：85% 一般怪、15% 快速怪
        chosenType = (roll < 85) ? EnemyType::NORMAL : EnemyType::FAST;
    } else if (elapsedTime < 180.0f) {
        // 第 2~3 分鐘：55% 一般怪、30% 快速怪、15% 坦克怪
        if (roll < 55) chosenType = EnemyType::NORMAL;
        else if (roll < 85) chosenType = EnemyType::FAST;
        else chosenType = EnemyType::TANK;
    } else {
        // 第 4~5 分鐘：40% 一般怪、35% 快速怪、25% 坦克怪
        if (roll < 40) chosenType = EnemyType::NORMAL;
        else if (roll < 75) chosenType = EnemyType::FAST;
        else chosenType = EnemyType::TANK;
    }

    enemies.emplace_back(chosenType, spawnPos, hpScale);
}

void WaveSpawner::spawnBoss(const PlayerSnapshot& player) {
    // 讓 Boss 出現在玩家上方一段距離，給予反應時間
    Vec2 bossPos{ screenW * 0.5f, 90.0f };
    if (player.pos.y < 200.0f) {
        bossPos.y = screenH - 90.0f;
    }
    enemies.emplace_back(EnemyType::BOSS, bossPos, 1.0f);
}

void WaveSpawner::onEnemyKilled(const Enemy& enemy) {
    killCount++;

    if (enemy.isBoss()) {
        phase = GamePhase::VICTORY;
        return;
    }

    // 必定掉落經驗值結晶
    drops.emplace_back(DropType::EXP_GEM, enemy.getPos(), enemy.getExpReward());

    // 5% 機率額外掉落補血包（回 20 點血）
    if ((std::rand() % 100) < 5) {
        Vec2 offsetPos{ enemy.getPos().x + 10.0f, enemy.getPos().y + 10.0f };
        drops.emplace_back(DropType::HEAL_PACK, offsetPos, 20);
    }
}

Vec2 WaveSpawner::getRandomOffscreenPos(const PlayerSnapshot& player) const {
    (void)player; // 保留參數以便未來改為「以玩家為中心的大地圖鏡頭」座標系
    int side = std::rand() % 4;
    float margin = 35.0f;

    switch (side) {
        case 0: return { static_cast<float>(std::rand() % static_cast<int>(screenW)), -margin };           // 上方
        case 1: return { static_cast<float>(std::rand() % static_cast<int>(screenW)), screenH + margin }; // 下方
        case 2: return { -margin, static_cast<float>(std::rand() % static_cast<int>(screenH)) };           // 左側
        default: return { screenW + margin, static_cast<float>(std::rand() % static_cast<int>(screenH)) }; // 右側
    }
}
