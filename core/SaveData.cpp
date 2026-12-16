#include "SaveData.h"
#include <fstream>
#include <algorithm>
SaveData::SaveData() {
    std::ifstream file("lockin_settings.cfg");
    int value = 0;
    if (file >> value && (value == 0 || value == 1)) showColliders = value != 0;
    if (file >> value && (value == 0 || value == 1)) preferredFullscreen = value != 0;

    loadMeta();
}

void SaveData::loadMeta() {
    std::ifstream file("lockin_meta.cfg");
    if (file >> gold >> metaHpLv >> metaDmgLv >> metaSpdLv) {
        gold = std::max(0, gold);
        metaHpLv = std::clamp(metaHpLv, 0, kMaxMetaLevel);
        metaDmgLv = std::clamp(metaDmgLv, 0, kMaxMetaLevel);
        metaSpdLv = std::clamp(metaSpdLv, 0, kMaxMetaLevel);
    }
}

void SaveData::saveMeta() const {
    std::ofstream file("lockin_meta.cfg", std::ios::trunc);
    if (file) {
        file << gold << '\n' << metaHpLv << '\n' << metaDmgLv << '\n' << metaSpdLv << '\n';
    }
}

int SaveData::getUpgradeCost(int currentLv) const {
    return 50 + currentLv * 40; // 50, 90, 130, 170, 210
}

void SaveData::saveSettings() const {
    std::ofstream file("lockin_settings.cfg", std::ios::trunc);
    if (file) file << (showColliders ? 1 : 0) << '\n' << (preferredFullscreen ? 1 : 0) << '\n';
}

void SaveData::purchase(int index) {
    if (index < 0 || index > 2) return;
    int &rank = index == 0 ? metaHpLv : index == 1 ? metaDmgLv : metaSpdLv;
    int cost = getUpgradeCost(rank);
    if (rank >= kMaxMetaLevel || gold < cost) return;
    gold -= cost;
    ++rank;
    saveMeta();
}
