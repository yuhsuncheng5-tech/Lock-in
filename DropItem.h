#pragma once
#include "CombatInterface.h"
#include <allegro5/allegro_primitives.h>

// 掉落物種類（之後要加全畫面磁鐵或炸彈也可以擴充在這裡）
enum class DropType {
    EXP_GEM,    // 經驗值結晶
    HEAL_PACK   // 補血包（低機率掉落，增加殘血翻盤的爽感）
};

class DropItem {
public:
    DropItem(DropType type, Vec2 spawnPos, int value);

    // 每幀更新：判斷玩家是否進入磁吸範圍，若進入則加速飛向玩家
    void update(float dt, const PlayerSnapshot& player, float magnetRadius = 110.0f);

    // 繪製掉落物
    void draw() const;

    // 檢查是否已被玩家撿取
    bool checkPickup(const PlayerSnapshot& player);

    bool isCollected() const { return collected; }
    DropType getType() const { return type; }
    int getValue() const { return value; }

private:
    DropType type;
    Vec2 pos;
    float radius;
    int value;              // 經驗值量或回血量
    bool collected = false;
    bool isMagnetized = false; // 是否已被吸住飛向玩家
    float flySpeed = 220.0f;   // 被吸住後的飛行速度
};