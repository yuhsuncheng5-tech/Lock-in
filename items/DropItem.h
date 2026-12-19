// Collectible rewards and pickup interface.

#pragma once
#include "CombatInterface.h"
#include <allegro5/allegro_primitives.h>

// 掉落物種類（之後要加全畫面磁鐵或炸彈也可以擴充在這裡）
// Identify the reward granted by a pickup.
enum class DropType {
    EXP_GEM,  // 經驗值結晶
    HEAL_PACK // 補血包（低機率掉落，增加殘血翻盤的爽感）
};

// Represent one collectible reward with a position and value.
class DropItem {
  public:
    // Create an uncollected drop with the given reward and position.
    DropItem(DropType type, Vec2 spawnPos, int value);

    // 每幀更新：判斷玩家是否進入磁吸範圍，若進入則加速飛向玩家
    // Move toward the player for dt seconds when inside magnet range.
    void update(float dt, const PlayerSnapshot &player, float magnetRadius = 110.0f);

    // 繪製掉落物
    // Draw the pickup according to its reward type.
    void draw() const;

    // 檢查是否已被玩家撿取
    // Mark the first live player overlap as collected and return true only then.
    bool checkPickup(const PlayerSnapshot &player);

    // Return whether the reward has already been claimed.
    bool isCollected() const { return collected; }
    // Return the reward category.
    DropType getType() const { return type; }
    // Return the amount granted on pickup.
    int getValue() const { return value; }

  private:
    DropType type;
    Vec2 pos;
    float radius;
    int value; // 經驗值量或回血量
    bool collected = false;
    bool isMagnetized = false; // 是否已被吸住飛向玩家
    float flySpeed = 220.0f;   // 被吸住後的飛行速度
};
