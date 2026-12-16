#pragma once
struct SpriteAssets;
#include "CombatInterface.h"
#include <allegro5/allegro_primitives.h>
#include <cstdint>
#include <memory>
#include <vector>
#include "StatusEffects.h"

// 敵人類型
enum class EnemyType {
    NORMAL,  // 基礎小怪：穩定朝玩家移動並近戰揮擊
    TANK,    // 坦克怪：高血量、體型大、移動較慢
    CHARGER, // 衝刺怪：追蹤 -> 紅色預警線蓄力 -> 高速衝刺 -> 硬直恢復
    RANGED,  // 遠程法師怪：射程內蓄力施法 -> 發射減速法球 -> 冷卻拉開
    BOSS     // 關卡 Boss：依血量切換三階段行為模式
};

// 敵人 AI 行為狀態（用於有限狀態機 FSM 與報告狀態圖）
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

class Enemy {
  public:
    virtual ~Enemy() = default;
    Enemy(const Enemy &) = delete;
    Enemy &operator=(const Enemy &) = delete;
    StatusEffects &effects() { return status; }
    void displace(Vec2 delta, float width, float height);
    virtual int getBossPhase() const { return 1; }

    // 每幀更新移動、AI 狀態轉移與傷害判定
    float update(float dt, const PlayerSnapshot &player);

    // 繪製怪物本體、預警線／預警圈與血條
    void draw(const SpriteAssets &spriteAssets) const;

    // 承受傷害（回傳 true 代表此擊造成怪物死亡）
    bool takeDamage(float amount);

    // 查詢並消耗「本幀是否發射法術彈」的訊號
    bool consumeProjectileRequest(Vec2 &outOrigin, Vec2 &outDir);

    // 狀態與碰撞查詢
    bool isAlive() const { return hp > 0.0f; }
    float getHp() const { return hp; }
    bool isBoss() const { return type == EnemyType::BOSS; }
    EnemyType getType() const { return type; }
    std::uint64_t getId() const { return id; }
    EnemyAIState getAIState() const { return aiState; }
    Vec2 getPos() const { return pos; }
    float getContactDamage() const { return contactDamage; }
    int getExpReward() const { return expReward; }
    CircleCollider getCollider() const { return {pos, radius}; }

  protected:
    Enemy(EnemyType kind, Vec2 spawn) : type(kind), pos(spawn) {}
    virtual bool trySkill(float dt, float dist, Vec2 direction) = 0;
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

    void enterState(EnemyAIState nextState, float duration);
};

using EnemyList = std::vector<std::unique_ptr<Enemy>>;
std::unique_ptr<Enemy> makeEnemy(EnemyType type, Vec2 spawn, float hpScale = 1);
class Slime final : public Enemy {
  public:
    explicit Slime(Vec2 spawn, float hpScale = 1);

  private:
    bool trySkill(float, float, Vec2) override { return false; }
    bool drawBody(const SpriteAssets &spriteAssets, float, float, float) const override;
};
class Tank final : public Enemy {
  public:
    explicit Tank(Vec2 spawn, float hpScale = 1);

  private:
    bool trySkill(float, float, Vec2) override { return false; }
};
class Charger final : public Enemy {
  public:
    explicit Charger(Vec2 spawn, float hpScale = 1);

  private:
    bool trySkill(float, float, Vec2) override;
};
class CrystalTurret final : public Enemy {
  public:
    explicit CrystalTurret(Vec2 spawn, float hpScale = 1);

  private:
    bool trySkill(float, float, Vec2) override;
    bool drawBody(const SpriteAssets &spriteAssets, float, float, float) const override;
};
class Boss final : public Enemy {
  public:
    explicit Boss(Vec2 spawn, float hpScale = 1);
    int getBossPhase() const override;

  private:
    bool trySkill(float, float, Vec2) override;
};
