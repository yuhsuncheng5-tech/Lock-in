#include "Enemy.h"
#include <cmath>
#include <algorithm>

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
    hp = maxHp;
}

void Enemy::update(float dt, const PlayerSnapshot& player) {
    if (hitFlashTimer > 0.0f) {
        hitFlashTimer = std::max(0.0f, hitFlashTimer - dt);
    }

    if (!isAlive() || !player.isAlive) return;

    float dx = player.pos.x - pos.x;
    float dy = player.pos.y - pos.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (dist > 0.001f) {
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

    al_draw_filled_circle(pos.x, pos.y, radius, bodyColor);
    al_draw_circle(pos.x, pos.y, radius, al_map_rgb(255, 255, 255), (type == EnemyType::BOSS) ? 3.0f : 1.5f);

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
    hitFlashTimer = 0.08f;

    if (hp <= 0.0f) {
        hp = 0.0f;
        return true;
    }
    return false;
}