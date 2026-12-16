#pragma once
struct SaveData {
    bool showColliders = false;
    bool preferredFullscreen = false;
    // 局外升級（Meta Progression）狀態與永久存檔
    int gold = 0;
    int metaHpLv = 0;  // 0~5 級：每級開局 +20 最大生命
    int metaDmgLv = 0; // 0~5 級：每級開局 +15% 基礎傷害
    int metaSpdLv = 0; // 0~5 級：每級開局 +8% 移動速度
    static constexpr int kMaxMetaLevel = 5;

    SaveData();
    void loadMeta();

    void saveMeta() const;

    int getUpgradeCost(int currentLv) const;

    float getBonusMaxHp() const { return metaHpLv * 20.0f; }
    float getDamageMultiplier() const { return 1.0f + metaDmgLv * 0.15f; }
    float getSpeedMultiplier() const { return 1.0f + metaSpdLv * 0.08f; }

    void saveSettings() const;

    void purchase(int index);
};
