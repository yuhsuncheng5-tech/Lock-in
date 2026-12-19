// Shared world coordinates, collision checks and combat state.

#pragma once
#include <allegro5/allegro.h>

// 2D 向量與座標結構
// Store a position or direction as horizontal and vertical components.
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

// 圓形碰撞盒（適合俯視角動作遊戲的快速距離判定）
// Represent a circular hitbox by its center and radius.
struct CircleCollider {
    Vec2 center;
    float radius = 16.0f;

    // Return whether this circle intersects the other circle.
    bool overlaps(const CircleCollider &other) const {
        float dx = center.x - other.center.x;
        float dy = center.y - other.center.y;
        float rSum = radius + other.radius;
        return (dx * dx + dy * dy) <= (rSum * rSum);
    }
};

// 遊戲進行階段，時間由 StageConfig 設定。
// Identify the active battle phase or its final outcome.
enum class GamePhase {
    SURVIVAL,   // 生存怪海階段
    BOSS_FIGHT, // 限時 90 秒 Boss 戰
    VICTORY,    // 擊敗 Boss 獲勝
    GAME_OVER   // 玩家死亡或 90 秒內未擊殺 Boss
};

// 玩家對外暴露的唯讀狀態（供怪物 AI 追蹤與距離判定使用）
// Share player position, radius and life state without exposing the full player.
struct PlayerSnapshot {
    Vec2 pos;
    float radius = 18.0f;
    bool isAlive = true;
};
