#pragma once
#include "CombatInterface.h"
#include <allegro5/allegro_primitives.h>

// 敵人類型
enum class EnemyType {
    NORMAL,  // 基礎小怪：穩定朝玩家移動
    FAST,    // 快速怪：血量較低但移動速度快
    TANK,    // 坦克怪：高血量、體型大、移動較慢
    BOSS     // 5:00 登場的關卡 Boss
};

class Enemy {
public:
    Enemy(EnemyType type, Vec2 spawnPos, float hpScale = 1.0f);

    // 每幀更新移動、AI 行為與狀態計時
    float update(float dt, const PlayerSnapshot& player);

    // 繪製怪物本體與血條
    void draw() const;

    // 承受傷害（回傳 true 代表此擊造成怪物死亡）
    bool takeDamage(float amount);

    // 狀態與碰撞查詢
    bool isAlive() const { return hp > 0.0f; }
    bool isBoss() const { return type == EnemyType::BOSS; }
    EnemyType getType() const { return type; }
    Vec2 getPos() const { return pos; }
    float getContactDamage() const { return contactDamage; }
    int getExpReward() const { return expReward; }
    CircleCollider getCollider() const { return { pos, radius }; }

private:
    EnemyType type;
    Vec2 pos;
    float radius;
    float speed;
    float hp;
    float maxHp;
    float contactDamage;
    int expReward;

    float hitFlashTimer = 0.0f; // 受擊閃白計時器
    float aiTimer = 0.0f;       // Boss 技能或特殊行為計時器
    float animationTime = 0.0f;
    int facing = 0;
    enum class AttackState { CHASE, WINDUP, STRIKE, RECOVER };
    AttackState attackState = AttackState::CHASE;
    float attackTimer = 0.0f;
    Vec2 attackDirection{1.0f, 0.0f};
};
