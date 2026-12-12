#pragma once
#include "CombatInterface.h"
#include "Enemy.h"
#include "DropItem.h"
#include <vector>

class WaveSpawner {
public:
    WaveSpawner(float screenWidth, float screenHeight);

    // 重置整場戰鬥（重新開始遊戲時呼叫）
    void reset();

    // Start the boss fight immediately (also used by the B test key).
    void startBossFight(const PlayerSnapshot& player);

    // 每幀更新時間、生怪邏輯、怪物移動、掉落物磁吸與碰撞
    // 回傳本幀玩家因碰觸怪物而受到的總傷害，以及撿到的總經驗值 / 補血量
    struct FrameCombatResult {
        float damageToPlayer = 0.0f;
        int expGained = 0;
        int healGained = 0;
    };
    FrameCombatResult update(float dt, const PlayerSnapshot& player, float magnetRadius = 110.0f);

    // 繪製所有掉落物與怪物
    void draw() const;

    // --- 供隊友武器系統呼叫的攻擊介面 ---
    // 1. 範圍傷害（適合近戰揮砍、爆炸、環繞武器）
    int damageEnemiesInCircle(Vec2 center, float radius, float damage);
    int damageEnemiesInSector(Vec2 origin, float radius, float damage, Vec2* outDirection = nullptr);
    // Fire at the nearest enemy's current position; the projectile then travels straight.
    bool fireYellowProjectile(Vec2 origin, float targetRange = 500.0f);

    // 2. 單體最近目標傷害（適合自動射擊子彈，回傳是否有打中目標）
    bool damageClosestEnemy(Vec2 origin, float maxRange, float damage, Vec2* outHitPos = nullptr);

    // --- 狀態與 UI 查詢介面 ---
    GamePhase getPhase() const { return phase; }
    float getElapsedTime() const { return elapsedTime; }
    float getBossRemainingTime() const { return bossRemainingTime; }
    int getKillCount() const { return killCount; }
    const std::vector<Enemy>& getEnemies() const { return enemies; }

    // 允許外部通知玩家已死亡
    void notifyPlayerDied() { phase = GamePhase::GAME_OVER; }

private:
    void spawnWaveEnemy(const PlayerSnapshot& player);
    void spawnBoss(const PlayerSnapshot& player);
    void onEnemyKilled(const Enemy& enemy);
    void updateProjectiles(float dt);
    Vec2 getRandomOffscreenPos(const PlayerSnapshot& player) const;

    float screenW;
    float screenH;

    GamePhase phase = GamePhase::SURVIVAL;
    float elapsedTime = 0.0f;         // 總經過時間（0 ~ 300 秒為生存期）
    float bossRemainingTime = 90.0f;  // Boss 登場後的 90 秒限時倒數
    float spawnTimer = 0.0f;
    int killCount = 0;

    std::vector<Enemy> enemies;
    std::vector<DropItem> drops;
    struct Projectile { Vec2 pos; Vec2 direction; float remaining; float trailTimer; };
    struct Particle { Vec2 pos; Vec2 velocity; float life; };
    struct Ripple { Vec2 pos; float life; };
    std::vector<Projectile> projectiles;
    std::vector<Particle> particles;
    std::vector<Ripple> ripples;
};
