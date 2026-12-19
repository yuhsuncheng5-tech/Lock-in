// Persistent progress, shop and checkpoint interface.

#pragma once
#include "StageConfig.h"
#include "UpgradeSystem.h"

// Accumulate kills, perfect attacks and gold earned during a run.
struct RunStats {
    int kills = 0, perfect = 0, earned = 0;
};

// Keep player stats, loadout and stage history for the next stage.
struct Checkpoint {
    int stage = 1, level = 1, exp = 0;
    float hp = 100;
    upgrades::Build build;
    RunStats totals;
    bool healed = false, extraRoll = false;
    std::array<std::array<int, 3>, StageConfig::finalStage - 1> history{};
};

// Manage persistent upgrades, settings and the active checkpoint.
struct SaveData {
    bool showColliders = false, preferredFullscreen = false;
    bool writeFailed = false, recovered = false, invalid = false;
    int gold = 0, clears = 0, bestScore = 0;
    int metaHpLv = 0, metaDmgLv = 0, metaSpdLv = 0;
    static constexpr int kMaxMetaLevel = 5;
    Checkpoint run;

    // Load settings and campaign data, trying recovery if needed.
    SaveData();
    // Return whether a cleared stage left a resumable checkpoint.
    bool hasRun() const { return run.stage > 1; }
    // Return the HP cap from permanent and current build upgrades.
    int maxHealth() const { return 100 + 20 * (metaHpLv + run.build.stat[upgrades::Health]); }
    // Return the permanent attack damage factor.
    float getDamageMultiplier() const { return 1 + metaDmgLv * 0.15f; }
    // Return the permanent movement speed factor.
    float getSpeedMultiplier() const { return 1 + metaSpdLv * 0.08f; }
    // Return permanent HP, damage and speed ranks in shop order.
    std::array<int, 3> ranks() const { return {metaHpLv, metaDmgLv, metaSpdLv}; }
    // Return the gold cost for an item, or zero if unavailable.
    int price(int item) const;
    // Spend gold and save the upgrade only if the item is available and affordable.
    void purchase(int item);
    // Credit stage rewards, save or end the run and return cumulative stats.
    RunStats settle(RunStats result, bool won, const StageConfig &stage);
    // Clear wallet, permanent upgrades, records and checkpoint while keeping settings.
    void resetAll();
    // Clear the checkpoint and save the remaining permanent progress.
    void endRun();
    // Write through a temporary file and return whether the campaign was saved.
    bool save();
    // Write collider and fullscreen preferences to the settings file.
    void saveSettings() const;

  private:
    // Validate the file at path and replace campaign data only on success.
    bool read(const char *path);
};
