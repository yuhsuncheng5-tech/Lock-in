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
    lastBossPhase = 1;
    enemies.clear();
    drops.clear();
    projectiles.clear();
    particles.clear();
    ripples.clear();
}

void WaveSpawner::startBossFight(const PlayerSnapshot& player) {
    if (phase != GamePhase::SURVIVAL || !player.isAlive) return;
    phase = GamePhase::BOSS_FIGHT;
    lastBossPhase = 1;
    spawnBoss(player);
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

        // 2:30 進入 Boss 戰；保留場上敵人，不再生成一般怪。
        if (elapsedTime >= 150.0f) {
            elapsedTime = 150.0f;
            startBossFight(player);
        } else {
            // 生怪間隔隨時間縮短
            float progress = elapsedTime / 300.0f;
            float currentInterval = std::max(0.25f, 1.1f - progress * 0.85f);

            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                spawnWaveEnemy(player);
                if (elapsedTime > 120.0f) {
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

    updateProjectiles(dt);
    if (phase == GamePhase::VICTORY) return result;

    // 2. 更新所有怪物移動、玩家碰撞傷害與 Boss 階段切換
    int triggeredBossPhase = 0;
    Vec2 bossCurrentPos{ screenW * 0.5f, screenH * 0.5f };

    for (auto& enemy : enemies) {
        if (!enemy.isAlive()) continue;

        result.damageToPlayer += enemy.update(dt, player);

        // 偵測 Boss 血量下降進入新階段
        if (enemy.isBoss()) {
            int currentBossPhase = enemy.getBossPhase();
            if (currentBossPhase > lastBossPhase) {
                lastBossPhase = currentBossPhase;
                triggeredBossPhase = currentBossPhase;
                bossCurrentPos = enemy.getPos();
            }
        }
    }

    // 若 Boss 剛進入第二或第三階段，在周圍召喚護衛小怪
    if (triggeredBossPhase >= 2) {
        spawnBossMinions(bossCurrentPos, triggeredBossPhase);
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
        al_draw_circle(ripple.pos.x, ripple.pos.y, 8.0f + (ripple.maxRadius - 8.0f) * progress,
                       al_map_rgb(static_cast<int>(255 * fade), static_cast<int>(210 * fade), 30), 3.0f);
    }
}

bool WaveSpawner::fireYellowProjectile(Vec2 origin, float targetRange, const ProjectileUpgrade& upgrade) {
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

    Projectile proj;
    proj.pos = origin;
    proj.direction = direction;
    proj.remaining = 650.0f;
    proj.trailTimer = 0.0f;
    proj.damage = 40.0f;
    proj.pierceLeft = upgrade.pierceCount;
    proj.splitCount = upgrade.splitCount;
    proj.explosionRadius = upgrade.explosionRadius;
    proj.explosionDamage = upgrade.explosionDamage;
    projectiles.push_back(std::move(proj));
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

    std::vector<Projectile> spawnedSplits;

    for (auto& projectile : projectiles) {
        float step = std::min(speed * dt, projectile.remaining);
        float earliest = step + 1.0f;
        Enemy* hit = nullptr;

        // Sweep the complete movement segment to avoid tunnelling through enemies.
        for (auto& enemy : enemies) {
            if (!enemy.isAlive()) continue;
            // 若已穿透過此敵人則跳過
            if (std::find(projectile.hitHistory.begin(), projectile.hitHistory.end(), &enemy) != projectile.hitHistory.end()) {
                continue;
            }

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
            projectile.hitHistory.push_back(hit);
            float rippleRadius = (projectile.explosionRadius > 0.0f) ? projectile.explosionRadius : 63.0f;
            ripples.push_back({projectile.pos, 0.3f, rippleRadius});

            if (hit->takeDamage(projectile.damage)) {
                onEnemyKilled(*hit);
            }

            // 效果 A：命中範圍爆炸（AOE）
            if (projectile.explosionRadius > 0.0f) {
                CircleCollider boom{projectile.pos, projectile.explosionRadius};
                for (auto& other : enemies) {
                    if (!other.isAlive() || &other == hit) continue;
                    if (other.getCollider().overlaps(boom)) {
                        if (other.takeDamage(projectile.explosionDamage)) {
                            onEnemyKilled(other);
                        }
                    }
                }
            }

            // 效果 B：命中後分裂出小彈（僅首次命中觸發）
            if (projectile.splitCount > 0) {
                float baseAngle = std::atan2(projectile.direction.y, projectile.direction.x);
                for (int i = 0; i < projectile.splitCount; ++i) {
                    float spread = (i % 2 == 0 ? 1.0f : -1.0f) * (0.48f + (i / 2) * 0.25f);
                    float newAngle = baseAngle + spread;
                    Projectile splitProj;
                    splitProj.pos = projectile.pos;
                    splitProj.direction = {std::cos(newAngle), std::sin(newAngle)};
                    splitProj.remaining = 360.0f;
                    splitProj.trailTimer = 0.0f;
                    splitProj.damage = projectile.damage * 0.6f;
                    splitProj.hitHistory.push_back(hit);
                    spawnedSplits.push_back(std::move(splitProj));
                }
                projectile.splitCount = 0;
            }

            // 效果 C：穿透判定
            if (projectile.pierceLeft > 0) {
                --projectile.pierceLeft;
            } else {
                projectile.remaining = 0.0f;
            }
        }

        if (projectile.pos.x < -projectileRadius || projectile.pos.x > screenW + projectileRadius ||
            projectile.pos.y < -projectileRadius || projectile.pos.y > screenH + projectileRadius)
            projectile.remaining = 0.0f;
    }

    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return p.remaining <= 0.0f; }), projectiles.end());

    // 將本幀分裂出來的子彈加入清單
    for (auto& s : spawnedSplits) {
        projectiles.push_back(std::move(s));
    }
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

    if (elapsedTime < 25.0f) {
        // 開局前 25 秒：80% 一般怪、20% 快速怪
        chosenType = (roll < 80) ? EnemyType::NORMAL : EnemyType::FAST;
    } else if (elapsedTime < 75.0f) {
        // 25s ~ 75s：加入衝刺怪（CHARGER）展示預警線與衝刺狀態機
        if (roll < 50) chosenType = EnemyType::NORMAL;
        else if (roll < 75) chosenType = EnemyType::FAST;
        else chosenType = EnemyType::CHARGER;
    } else {
        // 75s 後：四種怪物混合進攻（一般 35%、快速 25%、衝刺 25%、坦克 15%）
        if (roll < 35) chosenType = EnemyType::NORMAL;
        else if (roll < 60) chosenType = EnemyType::FAST;
        else if (roll < 85) chosenType = EnemyType::CHARGER;
        else chosenType = EnemyType::TANK;
    }

    enemies.emplace_back(chosenType, spawnPos, hpScale);
}

void WaveSpawner::spawnBoss(const PlayerSnapshot& player) {
    Vec2 bossPos{ screenW * 0.5f, 90.0f };
    if (player.pos.y < 200.0f) {
        bossPos.y = screenH - 90.0f;
    }
    enemies.emplace_back(EnemyType::BOSS, bossPos, 1.0f);
}

void WaveSpawner::spawnBossMinions(Vec2 bossPos, int bossPhase) {
    int count = (bossPhase == 2) ? 4 : 5;
    for (int i = 0; i < count; ++i) {
        float angle = (6.28318f / count) * i;
        Vec2 offset{
            std::clamp(bossPos.x + std::cos(angle) * 85.0f, 30.0f, screenW - 30.0f),
            std::clamp(bossPos.y + std::sin(angle) * 85.0f, 30.0f, screenH - 30.0f)
        };

        EnemyType minionType = EnemyType::CHARGER;
        if (bossPhase == 2) {
            minionType = (i % 2 == 0) ? EnemyType::CHARGER : EnemyType::FAST;
        } else {
            minionType = (i < 2) ? EnemyType::TANK : EnemyType::CHARGER;
        }
        enemies.emplace_back(minionType, offset, 1.0f);
    }

    // 召喚時產生擴散波紋視覺提示
    ripples.push_back({bossPos, 0.3f, 140.0f});
}

void WaveSpawner::onEnemyKilled(const Enemy& enemy) {
    killCount++;

    if (enemy.isBoss()) {
        phase = GamePhase::VICTORY;
        return;
    }

    drops.emplace_back(DropType::EXP_GEM, enemy.getPos(), enemy.getExpReward());

    if ((std::rand() % 100) < 5) {
        Vec2 offsetPos{ enemy.getPos().x + 10.0f, enemy.getPos().y + 10.0f };
        drops.emplace_back(DropType::HEAL_PACK, offsetPos, 20);
    }
}

Vec2 WaveSpawner::getRandomOffscreenPos(const PlayerSnapshot& player) const {
    (void)player;
    int side = std::rand() % 4;
    float margin = 35.0f;

    switch (side) {
        case 0: return { static_cast<float>(std::rand() % static_cast<int>(screenW)), -margin };
        case 1: return { static_cast<float>(std::rand() % static_cast<int>(screenW)), screenH + margin };
        case 2: return { -margin, static_cast<float>(std::rand() % static_cast<int>(screenH)) };
        default: return { screenW + margin, static_cast<float>(std::rand() % static_cast<int>(screenH)) };
    }
}