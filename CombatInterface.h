#pragma once
#include <allegro5/allegro.h>

// 2D 向量與座標結構
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

// 圓形碰撞盒（適合俯視角動作遊戲的快速距離判定）
struct CircleCollider {
    Vec2 center;
    float radius = 16.0f;

    bool overlaps(const CircleCollider& other) const {
        float dx = center.x - other.center.x;
        float dy = center.y - other.center.y;
        float rSum = radius + other.radius;
        return (dx * dx + dy * dy) <= (rSum * rSum);
    }
};

// 遊戲進行階段（對應 6.5 分鐘總時長與 5:00 Boss 戰規則）
enum class GamePhase {
    SURVIVAL,   // 0:00 ~ 5:00 生存怪海階段
    BOSS_FIGHT, // 5:00 ~ 6:30 限時 90 秒 Boss 戰
    VICTORY,    // 擊敗 Boss 獲勝
    GAME_OVER   // 玩家死亡或 90 秒內未擊殺 Boss
};

// 玩家對外暴露的唯讀狀態（供怪物 AI 追蹤與距離判定使用）
struct PlayerSnapshot {
    Vec2 pos;
    float radius = 18.0f;
    bool isAlive = true;
};