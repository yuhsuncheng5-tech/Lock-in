// Enemy types, state transitions and specialized behaviors.

#pragma once
struct SpriteAssets;
#include "CombatInterface.h"
#include <allegro5/allegro_primitives.h>
#include <cstdint>
#include <memory>
#include <vector>
#include "StatusEffects.h"

// 敵人類型
// Select the enemy archetype used by the factory.
enum class EnemyType {
    NORMAL,  // 基礎小怪：穩定朝玩家移動並近戰揮擊
    TANK,    // 坦克怪：高血量、體型大、移動較慢
    CHARGER, // 衝刺怪：追蹤 -> 紅色預警線蓄力 -> 高速衝刺 -> 硬直恢復
    RANGED,  // 遠程法師怪：射程內蓄力施法 -> 發射減速法球 -> 冷卻拉開
    BOSS     // 關卡 Boss：依血量切換三階段行為模式
};

// 敵人 AI 行為狀態（用於有限狀態機 FSM 與報告狀態圖）
// Track pursuit, attack preparation, execution and recovery.
enum class EnemyAIState {
    CHASE,      // 追蹤玩家
    WINDUP,     // 近戰揮擊前搖
    STRIKE,     // 近戰揮擊判定
    CHARGE,     // 衝刺蓄力（顯示紅色預警線）
    DASH,       // 高速衝刺突進
    CAST,       // 遠程施法蓄力（顯示紫色法球蓄力圈）
    AOE_CHARGE, // Boss 範圍震地蓄力（顯示紅色圓圈預警）
    RECOVER     // 攻擊後硬直恢復
};

// Share movement, health and attack timing across enemy types.
class Enemy {
  public:
    // Release derived enemies through the base interface.
    virtual ~Enemy() = default;
    // Prevent copying an enemy and duplicating its unique ID.
    Enemy(const Enemy &) = delete;
    // Disallow assignment to keep resource ownership unique.
    Enemy &operator=(const Enemy &) = delete;
    // Return mutable status timers for weapon effects.
    StatusEffects &effects() { return status; }
    // Move by delta and clamp the enemy to the world bounds.
    void displace(Vec2 delta, float width, float height);
    // Return the current combat phase, defaulting to one for regular enemies.
    virtual int getBossPhase() const { return 1; }

    // 每幀更新移動、AI 狀態轉移與傷害判定
    // Step the AI using the player snapshot and return damage dealt to the player.
    float update(float dt, const PlayerSnapshot &player);

    // 繪製怪物本體、預警線／預警圈與血條
    // Draw the body, attack warnings and HP bar using shared sprites.
    void draw(const SpriteAssets &spriteAssets) const;

    // 承受傷害（回傳 true 代表此擊造成怪物死亡）
    // Subtract incoming damage and return true on a killing hit.
    bool takeDamage(float amount);

    // 查詢並消耗「本幀是否發射法術彈」的訊號
    // Write the pending shot origin and direction once, returning false if none is ready.
    bool consumeProjectileRequest(Vec2 &outOrigin, Vec2 &outDir);

    // 狀態與碰撞查詢
    // Return whether HP is above zero.
    bool isAlive() const { return hp > 0.0f; }
    // Return remaining enemy HP.
    float getHp() const { return hp; }
    // Return whether this enemy is the stage boss.
    bool isBoss() const { return type == EnemyType::BOSS; }
    // Return the enemy archetype.
    EnemyType getType() const { return type; }
    // Return the stable ID used to avoid repeat hits.
    std::uint64_t getId() const { return id; }
    // Return the current AI state.
    EnemyAIState getAIState() const { return aiState; }
    // Return the enemy center in world coordinates.
    Vec2 getPos() const { return pos; }
    // Return the base damage for physical contact.
    float getContactDamage() const { return contactDamage; }
    // Return the XP reward for defeating this enemy.
    int getExpReward() const { return expReward; }
    // Return the current circular hitbox.
    CircleCollider getCollider() const { return {pos, radius}; }

  protected:
    // Initialize the enemy type and spawn position.
    Enemy(EnemyType kind, Vec2 spawn) : type(kind), pos(spawn) {}
    // Return whether special behavior handled this step using player distance and direction.
    virtual bool trySkill(float dt, float dist, Vec2 direction) = 0;
    // Draw the selected sprite and return whether a fallback can be skipped.
    virtual bool drawBody(const SpriteAssets &spriteAssets, float x, float y, float charge) const;
    StatusEffects status;
    inline static std::uint64_t nextId = 1;
    std::uint64_t id = nextId++;
    EnemyType type;
    Vec2 pos;
    float radius = 0.0f;
    float speed = 0.0f;
    float hp = 0.0f;
    float maxHp = 0.0f;
    float contactDamage = 0.0f;
    int expReward = 0;

    float hitFlashTimer = 0.0f; // 受擊閃白計時器
    float skillCooldown = 0.0f; // 特殊技能（衝刺／施法／震地）冷卻計時器
    float animationTime = 0.0f;
    int facing = 0;

    EnemyAIState aiState = EnemyAIState::CHASE;
    float stateTimer = 0.0f;
    float stateMaxDuration = 0.0f;
    Vec2 actionDirection{1.0f, 0.0f};
    bool hasHitThisAction = false;  // 確保單次衝刺或震地只會扣一次血
    bool pendingProjectile = false; // 施法完成瞬間觸發發射法術彈

    // Switch AI state and initialize its duration and hit tracking.
    void enterState(EnemyAIState nextState, float duration);
};

using EnemyList = std::vector<std::unique_ptr<Enemy>>;
// Create and return the requested enemy at spawn with scaled HP.
std::unique_ptr<Enemy> makeEnemy(EnemyType type, Vec2 spawn, float hpScale = 1);
// Basic melee enemy with directional animation.
class Slime final : public Enemy {
  public:
    // Set the Slime spawn position, scaled HP and combat stats.
    explicit Slime(Vec2 spawn, float hpScale = 1);

  private:
    // Return false to use the shared melee behavior.
    bool trySkill(float, float, Vec2) override { return false; }
    // Draw the slime action frame and report whether a sprite was available.
    bool drawBody(const SpriteAssets &spriteAssets, float, float, float) const override;
};
// Slow melee enemy with increased durability.
class Tank final : public Enemy {
  public:
    // Set the Tank spawn position, scaled HP and combat stats.
    explicit Tank(Vec2 spawn, float hpScale = 1);

  private:
    // Return false to use the shared melee behavior.
    bool trySkill(float, float, Vec2) override { return false; }
};
// Enemy that signals a dash before rushing the player.
class Charger final : public Enemy {
  public:
    // Set the Charger spawn position, scaled HP and combat stats.
    explicit Charger(Vec2 spawn, float hpScale = 1);

  private:
    // Begin a dash windup if ready and in range, returning true when started.
    bool trySkill(float, float, Vec2) override;
};
// Ranged enemy that casts projectiles and retreats at close range.
class CrystalTurret final : public Enemy {
  public:
    // Set the CrystalTurret spawn position, scaled HP and combat stats.
    explicit CrystalTurret(Vec2 spawn, float hpScale = 1);

  private:
    // Handle ranged combat and return false outside casting range.
    bool trySkill(float, float, Vec2) override;
    // Draw the crystal eye using cast progress and report success.
    bool drawBody(const SpriteAssets &spriteAssets, float, float, float) const override;
};
// Stage enemy whose available skills change with HP.
class Boss final : public Enemy {
  public:
    // Set the Boss spawn position, scaled HP and combat stats.
    explicit Boss(Vec2 spawn, float hpScale = 1);
    // Return the boss phase based on remaining HP.
    int getBossPhase() const override;

  private:
    // Start a phase-specific dash or slam and return whether it began.
    bool trySkill(float, float, Vec2) override;
};
