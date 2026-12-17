#pragma once
#include "StageConfig.h"
struct SpriteAssets;
#include "CombatInterface.h"
#include "Enemy.h"
#include "DropItem.h"
#include <vector>

class WaveSpawner {
  public:
    WaveSpawner(float screenWidth, float screenHeight);

    // 重置整場戰鬥（重新開始遊戲時呼叫）
    void reset(StageConfig config = {});

    // Start the boss fight immediately (also used by the B test key).
    void startBossFight(const PlayerSnapshot &player);

    // 每幀更新時間、生怪邏輯、怪物移動、掉落物磁吸與碰撞
    struct FrameCombatResult {
        float damageToPlayer = 0.0f;
        int expGained = 0;
        int healGained = 0;
        bool slowDebuffApplied = false;
    };
    FrameCombatResult update(float dt, const PlayerSnapshot &player, float magnetRadius = 110.0f);

    // 繪製所有掉落物與怪物（包含縮圈邊界）
    void draw(const SpriteAssets &spriteAssets) const;
    void drawColliders() const;

    // --- 供隊友武器系統呼叫的攻擊介面 ---
    int damageEnemiesInCircle(Vec2 center, float radius, float damage);
    bool dealDamage(Enemy &enemy, float damage);
    void displace(Enemy &enemy, Vec2 delta) { enemy.displace(delta, screenW, screenH); }

    // --- 狀態與 UI 查詢介面 ---
    GamePhase getPhase() const { return phase; }
    float getElapsedTime() const { return elapsedTime; }
    float getBossRemainingTime() const { return bossRemainingTime; }
    int getKillCount() const { return killCount; }
    const EnemyList &getEnemies() const { return enemies; }
    bool isArenaShrinking() const { return arenaShrinking; }

    // 允許外部通知玩家已死亡
    void notifyPlayerDied() { phase = GamePhase::GAME_OVER; }

  private:
    StageConfig difficulty;
    void spawnWaveEnemy(const PlayerSnapshot &player);
    void spawnBoss(const PlayerSnapshot &player);
    void onEnemyKilled(const Enemy &enemy);
    Vec2 getRandomOffscreenPos(const PlayerSnapshot &player) const;

    float screenW;
    float screenH;

    GamePhase phase = GamePhase::SURVIVAL;
    double elapsedTime = 0; // Avoid drifting past the transition frame at 60 Hz.
    double bossRemainingTime = StageConfig::bossSeconds;
    float spawnTimer = 0.0f;
    int killCount = 0;
    int lastBossPhase = 1; // 追蹤 Boss 階段變化

    // Boss 血量剩最後 1/3 時的縮圈狀態
    bool arenaShrinking = false;
    Vec2 arenaCenter{1200.0f, 1200.0f};
    float arenaRadius = 1100.0f;
    float minArenaRadius = 340.0f;

    EnemyList enemies;
    std::vector<DropItem> drops;
    struct EnemyProjectile {
        Vec2 pos;
        Vec2 velocity;
        float remaining;
        float damage;
    };
    std::vector<EnemyProjectile> enemyProjectiles;
    struct Impact {
        Vec2 pos;
        float life;
    };
    std::vector<Impact> impacts;
    void updateEnemyProjectiles(float dt, const PlayerSnapshot &player, FrameCombatResult &result);
};
