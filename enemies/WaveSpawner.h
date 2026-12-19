// Arena simulation and combat results.

#pragma once
#include "StageConfig.h"
struct SpriteAssets;
#include "CombatInterface.h"
#include "Enemy.h"
#include "DropItem.h"
#include <vector>

// Own enemies, hostile shots and drops throughout a stage.
class WaveSpawner {
  public:
    // Set the world bounds used for spawning and movement.
    WaveSpawner(float screenWidth, float screenHeight);

    // 重置整場戰鬥（重新開始遊戲時呼叫）
    // Clear arena state and start survival with the supplied difficulty.
    void reset(StageConfig config = {});

    // Start the boss fight immediately (also used by the B test key).
    // Stop wave spawning and add the boss without removing surviving enemies.
    void startBossFight(const PlayerSnapshot &player);

    // 每幀更新時間、生怪邏輯、怪物移動、掉落物磁吸與碰撞
    // Collect player damage, XP, healing and slow effects for one step.
    struct FrameCombatResult {
        float damageToPlayer = 0.0f;
        int expGained = 0;
        int healGained = 0;
        bool slowDebuffApplied = false;
    };
    // Advance the arena by dt seconds and return hits and pickups for the player.
    FrameCombatResult update(float dt, const PlayerSnapshot &player, float magnetRadius = 110.0f);

    // 繪製所有掉落物與怪物（包含縮圈邊界）
    // Draw the arena boundary, enemies, hostile effects and drops.
    void draw(const SpriteAssets &spriteAssets) const;
    // Overlay enemy hitboxes for debugging.
    void drawColliders() const;

    // --- 供隊友武器系統呼叫的攻擊介面 ---
    // Damage overlapping live enemies and return the number hit.
    int damageEnemiesInCircle(Vec2 center, float radius, float damage);
    // Apply damage, handle rewards and return whether this hit killed the enemy.
    bool dealDamage(Enemy &enemy, float damage);
    // Move the enemy by delta within the arena limits.
    void displace(Enemy &enemy, Vec2 delta) { enemy.displace(delta, screenW, screenH); }

    // --- 狀態與 UI 查詢介面 ---
    // Return the current stage phase.
    GamePhase getPhase() const { return phase; }
    // Return the elapsed survival time in seconds.
    float getElapsedTime() const { return elapsedTime; }
    // Return seconds left before the boss fight times out.
    float getBossRemainingTime() const { return bossRemainingTime; }
    // Return enemies defeated this stage.
    int getKillCount() const { return killCount; }
    // Return a read-only reference to the owned enemy list.
    const EnemyList &getEnemies() const { return enemies; }
    // Return whether the final arena contraction is active.
    bool isArenaShrinking() const { return arenaShrinking; }

    // 允許外部通知玩家已死亡
    // Mark the battle as lost when the player dies.
    void notifyPlayerDied() { phase = GamePhase::GAME_OVER; }

  private:
    StageConfig difficulty;
    // Choose a wave enemy and spawn it relative to the player.
    void spawnWaveEnemy(const PlayerSnapshot &player);
    // Create the stage boss with difficulty-adjusted HP near the player.
    void spawnBoss(const PlayerSnapshot &player);
    // Count the kill and handle drops or boss victory.
    void onEnemyKilled(const Enemy &enemy);
    // Return a random spawn point relative to the player within world bounds.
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
    // Track a hostile shot's position, velocity, remaining travel and damage.
    struct EnemyProjectile {
        Vec2 pos;
        Vec2 velocity;
        float remaining;
        float damage;
    };
    std::vector<EnemyProjectile> enemyProjectiles;
    // Store a hit location and remaining animation time.
    struct Impact {
        Vec2 pos;
        float life;
    };
    std::vector<Impact> impacts;
    // Move hostile shots and accumulate player hit effects in the supplied result.
    void updateEnemyProjectiles(float dt, const PlayerSnapshot &player, FrameCombatResult &result);
};
