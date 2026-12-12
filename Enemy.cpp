#include "Enemy.h"
#include "SpriteAssets.h"
#include <cmath>
#include <algorithm>

namespace {
constexpr float normalWindup = 0.275f;
constexpr float fastWindup = 0.21f;
constexpr float bossWindup = 0.35f;
constexpr float strikeDuration = 0.09f;
constexpr float recoveryDuration = 0.35f;
}

Enemy::Enemy(EnemyType type, Vec2 spawnPos, float hpScale)
    : type(type), pos(spawnPos) {
    switch (type) {
        case EnemyType::NORMAL:
            radius = 16.0f;
            speed = 95.0f;
            maxHp = 30.0f * hpScale;
            contactDamage = 10.0f;
            expReward = 10;
            break;

        case EnemyType::FAST:
            radius = 12.0f;
            speed = 165.0f;
            maxHp = 18.0f * hpScale;
            contactDamage = 8.0f;
            expReward = 15;
            break;

        case EnemyType::TANK:
            radius = 26.0f;
            speed = 55.0f;
            maxHp = 110.0f * hpScale;
            contactDamage = 20.0f;
            expReward = 35;
            break;

        case EnemyType::BOSS:
            radius = 46.0f;
            speed = 80.0f;
            maxHp = 1800.0f * hpScale;
            contactDamage = 30.0f;
            expReward = 500;
            break;
    }
    // Apply the same difficulty multiplier to every enemy, including the boss.
    maxHp *= 2.0f;
    contactDamage *= 2.0f;
    hp = maxHp;
}

float Enemy::update(float dt, const PlayerSnapshot& player) {
    if (hitFlashTimer > 0.0f) {
        hitFlashTimer = std::max(0.0f, hitFlashTimer - dt);
    }

    if (!isAlive() || !player.isAlive) return 0.0f;

    float dx = player.pos.x - pos.x;
    float dy = player.pos.y - pos.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (attackState == AttackState::WINDUP) {
        attackTimer -= dt;
        if (attackTimer <= 0.0f) {
            attackState = AttackState::STRIKE;
            attackTimer = strikeDuration;
            CircleCollider strike{{pos.x + attackDirection.x * (radius + 14.0f), pos.y + attackDirection.y * (radius + 14.0f)}, radius + 10.0f};
            return strike.overlaps({player.pos, player.radius}) ? contactDamage : 0.0f;
        }
        return 0.0f;
    }
    if (attackState == AttackState::STRIKE || attackState == AttackState::RECOVER) {
        attackTimer -= dt;
        if (attackTimer <= 0.0f) {
            if (attackState == AttackState::STRIKE) { attackState = AttackState::RECOVER; attackTimer = recoveryDuration; }
            else attackState = AttackState::CHASE;
        }
        return 0.0f;
    }
    if (dist <= radius + player.radius + 28.0f) {
        attackDirection = dist > 0.001f ? Vec2{dx / dist, dy / dist} : Vec2{1.0f, 0.0f};
        facing = spriteDirection(attackDirection.x, attackDirection.y, facing);
        attackState = AttackState::WINDUP;
        attackTimer = type == EnemyType::FAST ? fastWindup : type == EnemyType::BOSS ? bossWindup : normalWindup;
        return 0.0f;
    }
    if (dist > 0.001f) {
        animationTime += dt;
        facing = spriteDirection(dx, dy, facing);
        float dirX = dx / dist;
        float dirY = dy / dist;
        float currentSpeed = speed;

        // Boss 特殊機制：每 4 秒進行一次 0.6 秒的加速衝刺
        if (type == EnemyType::BOSS) {
            aiTimer += dt;
            float cycle = std::fmod(aiTimer, 4.0f);
            if (cycle > 3.4f) {
                currentSpeed *= 2.6f;
            }
        }

        pos.x += dirX * currentSpeed * dt;
        pos.y += dirY * currentSpeed * dt;
    }
    return 0.0f;
}

void Enemy::draw() const {
    if (!isAlive()) return;

    ALLEGRO_COLOR bodyColor;
    switch (type) {
        case EnemyType::NORMAL: bodyColor = al_map_rgb(220, 75, 75);   break; // 紅色
        case EnemyType::FAST:   bodyColor = al_map_rgb(245, 190, 50);  break; // 黃色
        case EnemyType::TANK:   bodyColor = al_map_rgb(130, 80, 190);  break; // 紫色
        case EnemyType::BOSS:   bodyColor = al_map_rgb(185, 25, 45);   break; // 深紅巨怪
    }

    // 受擊瞬間閃白
    if (hitFlashTimer > 0.0f) {
        bodyColor = al_map_rgb(255, 255, 255);
    }

    int spriteType = type == EnemyType::NORMAL ? 2 : type == EnemyType::FAST ? 1 : type == EnemyType::TANK ? 0 : 3;
    float poseOffset = attackState == AttackState::WINDUP ? -5.0f : attackState == AttackState::STRIKE ? 12.0f : 0.0f;
    float drawX = pos.x + attackDirection.x * poseOffset, drawY = pos.y + attackDirection.y * poseOffset;
    if (attackState == AttackState::WINDUP || attackState == AttackState::STRIKE) {
        float x = pos.x + attackDirection.x * (radius + 14.0f), y = pos.y + attackDirection.y * (radius + 14.0f);
        ALLEGRO_COLOR color = attackState == AttackState::WINDUP ? al_map_rgb(240, 100, 70) : al_map_rgb(255, 220, 120);
        al_draw_circle(x, y, radius + 10.0f, color, attackState == AttackState::WINDUP ? 2.0f : 4.0f);
    }
    bool drawn = false;
    if (type == EnemyType::NORMAL) {
        SpriteAssets::SlimeAction action = SpriteAssets::IDLE;
        int frame = 0;
        if (attackState == AttackState::WINDUP) {
            action = SpriteAssets::ATTACK;
            frame = std::min(4, static_cast<int>((normalWindup - attackTimer) / normalWindup * 5.0f));
        } else if (attackState == AttackState::STRIKE) {
            action = SpriteAssets::ATTACK;
            frame = 5 + std::min(4, static_cast<int>((strikeDuration - attackTimer) / strikeDuration * 5.0f));
        } else if (hitFlashTimer > 0.0f) {
            action = SpriteAssets::HURT;
            frame = std::min(4, static_cast<int>((0.25f - hitFlashTimer) / 0.25f * 5.0f));
        } else if (attackState == AttackState::CHASE) {
            action = SpriteAssets::WALK;
            frame = static_cast<int>(animationTime * 10.0f) % 8;
        } else {
            frame = static_cast<int>(animationTime * 6.0f) % 6;
        }
        drawn = spriteAssets.drawSlime(action, facing, frame, drawX, drawY, radius * 6.0f);
    }
    if (!drawn) drawn = spriteAssets.draw(spriteType, facing, animationTime, drawX, drawY, radius * 3.0f, attackState == AttackState::CHASE);
    if (!drawn) {
        al_draw_filled_circle(pos.x, pos.y, radius, bodyColor);
        al_draw_circle(pos.x, pos.y, radius, al_map_rgb(255, 255, 255), (type == EnemyType::BOSS) ? 3.0f : 1.5f);
    } else if (hitFlashTimer > 0.0f) {
        al_draw_circle(pos.x, pos.y, radius * 1.15f, al_map_rgb(255, 255, 255), 2.0f);
    }

    // 血條顯示（Boss 永遠顯示；小怪受傷後顯示）
    if (type == EnemyType::BOSS || hp < maxHp) {
        float barWidth = radius * 2.2f;
        float barHeight = (type == EnemyType::BOSS) ? 8.0f : 5.0f;
        float barX = pos.x - barWidth * 0.5f;
        float barY = pos.y - radius - 12.0f;
        float hpRatio = std::max(0.0f, hp / maxHp);

        al_draw_filled_rectangle(barX, barY, barX + barWidth, barY + barHeight, al_map_rgb(40, 40, 40));
        al_draw_filled_rectangle(barX, barY, barX + barWidth * hpRatio, barY + barHeight, al_map_rgb(230, 55, 55));
    }
}

bool Enemy::takeDamage(float amount) {
    if (!isAlive()) return false;

    hp -= amount;
    hitFlashTimer = 0.25f;

    if (hp <= 0.0f) {
        hp = 0.0f;
        return true;
    }
    return false;
}
