#pragma once
#include "StageConfig.h"
#include "UpgradeSystem.h"

struct RunStats {
    int kills = 0, perfect = 0, earned = 0;
};

struct Checkpoint {
    int stage = 1, level = 1, exp = 0;
    float hp = 100;
    upgrades::Build build;
    RunStats totals;
    bool healed = false, extraRoll = false;
    std::array<std::array<int, 3>, StageConfig::finalStage - 1> history{};
};

struct SaveData {
    bool showColliders = false, preferredFullscreen = false;
    bool writeFailed = false, recovered = false, invalid = false;
    int gold = 0, clears = 0, bestScore = 0;
    int metaHpLv = 0, metaDmgLv = 0, metaSpdLv = 0;
    static constexpr int kMaxMetaLevel = 5;
    Checkpoint run;

    SaveData();
    bool hasRun() const { return run.stage > 1; }
    int maxHealth() const { return 100 + 20 * (metaHpLv + run.build.stat[upgrades::Health]); }
    float getDamageMultiplier() const { return 1 + metaDmgLv * 0.15f; }
    float getSpeedMultiplier() const { return 1 + metaSpdLv * 0.08f; }
    std::array<int, 3> ranks() const { return {metaHpLv, metaDmgLv, metaSpdLv}; }
    int price(int item) const;
    void purchase(int item);
    RunStats settle(RunStats result, bool won, const StageConfig &stage);
    void resetAll();
    void endRun();
    bool save();
    void saveSettings() const;

  private:
    bool read(const char *path);
};
