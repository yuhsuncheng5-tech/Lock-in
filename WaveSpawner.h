#pragma once
#include "CombatInterface.h"
#include "Enemy.h"
#include "DropItem.h"
#include <vector>

// 黃色投射物武器強化參數（供隊友升級系統串接，預設皆為 0 級）
struct ProjectileUpgrade {
    int pierceCount = 0;          // 額外穿透敵人次數
    int splitCount = 0;           // 首次命中時分裂出的額外子彈數量
    float explosionRadius = 0.0f; // 命中時的範圍爆炸半徑（0 代表無爆炸）
    float explosionDamage = 25.0f;
};

class WaveSpawner {
public:
    WaveSpawner(float screenWidth, float screenHeight);

    // 重置整場戰鬥（重新開始遊戲時呼叫）
    void reset();

    // Start the boss fight immediately (also used by the B test key).
    void startBossFight(const PlayerSnapshot& player);

    // 每幀更新時間、生怪邏輯、怪物移動、掉落物磁吸與碰撞
    struct FrameCombatResult {
        float damageToPlayer = 0.0f;
        int expGained = 0;
        int healGained = 0;
        bool slowDebuffApplied = false;
    };
    FrameCombatResult update(float dt, const PlayerSnapshot& player, float magnetRadius = 110.0f);

    // 繪製所有掉落物與怪物（包含縮圈邊界）
    void draw() const;

    // --- 供隊友武器系統呼叫的攻擊介面 ---
    int damageEnemiesInCircle(Vec2 center, float radius, float damage);
    int damageEnemiesInSector(Vec2 origin, float radius, float damage, Vec2* outDirection = nullptr);

    // 支援武器升級組合（穿透／分裂／爆炸），預設參數與舊版完全相容
    bool fireYellowProjectile(Vec2 origin, float targetRange = 500.0f, const ProjectileUpgrade& upgrade = {});

    // 單體最近目標傷害（適合自動射擊子彈）
    bool damageClosestEnemy(Vec2 origin, float maxRange, float damage, Vec2* outHitPos = nullptr);

    // --- 狀態與 UI 查詢介面 ---
    GamePhase getPhase() const { return phase; }
    float getElapsedTime() const { return elapsedTime; }
    float getBossRemainingTime() const { return bossRemainingTime; }
    int getKillCount() const { return killCount; }
    const std::vector<Enemy>& getEnemies() const { return enemies; }
    bool isArenaShrinking() const { return arenaShrinking; }

    // 允許外部通知玩家已死亡
    void notifyPlayerDied() { phase = GamePhase::GAME_OVER; }

private:
    void spawnWaveEnemy(const PlayerSnapshot& player);
    void spawnBoss(const PlayerSnapshot& player);
    void spawnBossMinions(Vec2 bossPos, int bossPhase);
    void onEnemyKilled(const Enemy& enemy);
    void updateProjectiles(float dt);
    Vec2 getRandomOffscreenPos(const PlayerSnapshot& player) const;

    float screenW;
    float screenH;

    GamePhase phase = GamePhase::SURVIVAL;
    float elapsedTime = 0.0f;         // 總經過時間
    float bossRemainingTime = 90.0f;  // Boss 登場後的 90 秒限時倒數
    float spawnTimer = 0.0f;
    int killCount = 0;
    int lastBossPhase = 1;            // 追蹤 Boss 階段變化以觸發召喚小怪

    // Boss 血量剩最後 1/3 時的縮圈狀態
    bool arenaShrinking = false;
    Vec2 arenaCenter{ 1200.0f, 1200.0f };
    float arenaRadius = 1100.0f;
    float minArenaRadius = 340.0f;

    std::vector<Enemy> enemies;
    std::vector<DropItem> drops;
    struct EnemyProjectile {
        Vec2 pos;
        Vec2 velocity;
        float remaining;
        float damage;
    };
    std::vector<EnemyProjectile> enemyProjectiles;
    void updateEnemyProjectiles(float dt, const PlayerSnapshot& player, FrameCombatResult& result);
    struct Projectile {
        Vec2 pos;
        Vec2 direction;
        float remaining;
        float trailTimer;
        float damage = 40.0f;
        int pierceLeft = 0;
        int splitCount = 0;
        float explosionRadius = 0.0f;
        float explosionDamage = 25.0f;
        std::vector<const Enemy*> hitHistory;
    };
    struct Particle { Vec2 pos; Vec2 velocity; float life; };
    struct Ripple { Vec2 pos; float life; float maxRadius = 63.0f; };

    std::vector<Projectile> projectiles;
    std::vector<Particle> particles;
    std::vector<Ripple> ripples;
};