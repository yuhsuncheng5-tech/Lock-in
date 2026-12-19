// Drop attraction, rendering and one-time collection.

#include "DropItem.h"
#include <cmath>

// Create an uncollected drop with the given reward and position.
DropItem::DropItem(DropType type, Vec2 spawnPos, int value) : type(type), pos(spawnPos), value(value) {
    radius = (type == DropType::EXP_GEM) ? 6.0f : 9.0f;
}

// Move toward the player for dt seconds when inside magnet range.
void DropItem::update(float dt, const PlayerSnapshot &player, float magnetRadius) {
    if (collected || !player.isAlive) return;

    float dx = player.pos.x - pos.x;
    float dy = player.pos.y - pos.y;
    float distSq = dx * dx + dy * dy;

    // 進入磁吸範圍後鎖定玩家並持續加速飛過去
    if (!isMagnetized && distSq <= magnetRadius * magnetRadius) {
        isMagnetized = true;
    }

    if (isMagnetized) {
        float dist = std::sqrt(distSq);
        if (dist > 0.001f) {
            flySpeed += 450.0f * dt; // 越吸越快，避免玩家跑太快甩掉經驗球
            pos.x += (dx / dist) * flySpeed * dt;
            pos.y += (dy / dist) * flySpeed * dt;
        }
    }
}

// Draw the pickup according to its reward type.
void DropItem::draw() const {
    if (collected) return;

    if (type == DropType::EXP_GEM) {
        // 經驗值結晶：青藍色菱形
        al_draw_filled_triangle(pos.x, pos.y - radius - 2.0f, pos.x - radius, pos.y, pos.x + radius, pos.y,
                                al_map_rgb(80, 220, 255));
        al_draw_filled_triangle(pos.x, pos.y + radius + 2.0f, pos.x - radius, pos.y, pos.x + radius, pos.y,
                                al_map_rgb(40, 160, 230));
    } else {
        // 補血包：綠色圓底加白色十字
        al_draw_filled_circle(pos.x, pos.y, radius, al_map_rgb(60, 210, 100));
        al_draw_filled_rectangle(pos.x - 5.0f, pos.y - 2.0f, pos.x + 5.0f, pos.y + 2.0f,
                                 al_map_rgb(255, 255, 255));
        al_draw_filled_rectangle(pos.x - 2.0f, pos.y - 5.0f, pos.x + 2.0f, pos.y + 5.0f,
                                 al_map_rgb(255, 255, 255));
    }
}

// Mark the first live player overlap as collected and return true only then.
bool DropItem::checkPickup(const PlayerSnapshot &player) {
    if (collected || !player.isAlive) return false;

    CircleCollider itemCol{pos, radius};
    CircleCollider playerCol{player.pos, player.radius};

    if (itemCol.overlaps(playerCol)) {
        collected = true;
        return true;
    }
    return false;
}
