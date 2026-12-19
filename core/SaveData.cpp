// Campaign file validation, recovery and reward accounting.

#include "SaveData.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>

// Keep file-specific constants and helpers private.
namespace {
constexpr auto file = "lockin_campaign.cfg";
constexpr auto backup = "lockin_campaign.cfg.bak";
constexpr auto temp = "lockin_campaign.cfg.tmp";
constexpr auto version = "LOCKIN_1";

// Write a range as one space-separated line to the output stream.
template <class Range> void writeRow(std::ostream &out, const Range &row) {
    for (auto n : row)
        out << n << ' ';
    out << '\n';
}
} // namespace

// Load settings and campaign data, trying recovery if needed.
SaveData::SaveData() {
    std::ifstream settings("lockin_settings.cfg");
    settings >> showColliders >> preferredFullscreen;
    if (read(file)) return;
    if (read(backup)) {
        recovered = true;
        return;
    }
    // Do not overwrite an unreadable or newer campaign with the old wallet.
    if (std::filesystem::exists(file) || std::filesystem::exists(backup)) {
        invalid = true;
        return;
    }
    std::ifstream legacy("lockin_meta.cfg");
    int money, hp, damage, speed;
    if (legacy >> money >> hp >> damage >> speed) {
        gold = std::clamp(money, 0, 1000000000);
        metaHpLv = std::clamp(hp, 0, kMaxMetaLevel);
        metaDmgLv = std::clamp(damage, 0, kMaxMetaLevel);
        metaSpdLv = std::clamp(speed, 0, kMaxMetaLevel);
    }
}

// Validate the file at path and replace campaign data only on success.
bool SaveData::read(const char *path) {
    std::ifstream in(path);
    std::string tag;
    if (!(in >> tag) || tag != version) return false;
    SaveData data = *this;
    auto &r = data.run;
    auto &b = r.build;
    // Read a bounded integer and flag the stream if it is invalid.
    auto number = [&](int limit) {
        int n = 0;
        if (!(in >> n) || n < 0 || n > limit) {
            in.setstate(std::ios::failbit);
            return 0;
        }
        return n;
    };
    data.gold = number(1000000000);
    data.clears = number(1000000);
    data.bestScore = number(1000000);
    data.metaHpLv = number(kMaxMetaLevel);
    data.metaDmgLv = number(kMaxMetaLevel);
    data.metaSpdLv = number(kMaxMetaLevel);
    r.stage = number(StageConfig::finalStage);
    if (r.stage < 1) return false;
    if (r.stage > 1) {
        r.level = number(10000);
        if (!r.level) return false;
        r.exp = number(29 + 8 * (r.level - 1));
        in >> r.hp >> r.healed >> r.extraRoll;
        r.totals.kills = number(1000000);
        r.totals.perfect = number(1000000);
        r.totals.earned = number(1000000);
        for (auto &stage : r.history)
            for (auto &n : stage)
                n = number(2);
        b.combo = number(3);
        b.resonance = number(2);
        b.rerolls = number(3);
        b.lastSwap = upgrades::Style(number(upgrades::Styles - 1));
        for (int i = 0; i < upgrades::Slots; ++i) {
            auto style = upgrades::Style(number(upgrades::Styles - 1));
            if (upgrades::forms[style].slot != i) return false;
            b.equipped[i] = style;
        }
        for (int i = 0; i < upgrades::Stats; ++i)
            b.stat[i] = number(upgrades::stats[i].cap);
        for (int i = 0; i < upgrades::Styles; ++i)
            for (size_t j = 0; j < b.rank[i].size(); ++j)
                b.rank[i][j] = number(upgrades::forms[i].traits[j].cap);
        if (!std::isfinite(r.hp) || r.hp <= 0 || r.hp > data.maxHealth()) return false;
    }
    if (!(in >> tag) || tag != "END") return false;
    *this = data;
    return true;
}

// Write through a temporary file and return whether the campaign was saved.
bool SaveData::save() {
    writeFailed = true;
    std::ofstream out(temp);
    if (!out) return false;
    out << version << '\n' << gold << ' ' << clears << ' ' << bestScore << '\n';
    writeRow(out, ranks());
    out << run.stage << '\n';
    if (hasRun()) {
        const auto &b = run.build;
        out << run.level << ' ' << run.exp << ' ' << std::setprecision(9) << run.hp << ' ' << run.healed
            << ' ' << run.extraRoll << '\n'
            << run.totals.kills << ' ' << run.totals.perfect << ' ' << run.totals.earned << '\n';
        for (const auto &stage : run.history)
            writeRow(out, stage);
        out << b.combo << ' ' << b.resonance << ' ' << b.rerolls << ' ' << b.lastSwap << '\n';
        writeRow(out, b.equipped);
        writeRow(out, b.stat);
        for (const auto &row : b.rank)
            writeRow(out, row);
    }
    out << "END\n";
    out.close();
    if (!out) return false;
    std::error_code error;
    namespace fs = std::filesystem;
    if (!recovered && fs::exists(file, error)) {
        fs::copy_file(file, backup, fs::copy_options::overwrite_existing, error);
        if (error) return false;
    }
    fs::rename(temp, file, error);
    if (error) return false;
    writeFailed = recovered = false;
    return true;
}

// Write collider and fullscreen preferences to the settings file.
void SaveData::saveSettings() const {
    std::ofstream out("lockin_settings.cfg");
    out << showColliders << '\n' << preferredFullscreen << '\n';
}

// Return the gold cost for an item, or zero if unavailable.
int SaveData::price(int item) const {
    if (item >= 0 && item < 3) {
        int rank = ranks()[item];
        return rank < kMaxMetaLevel ? 50 + 40 * rank : 0;
    }
    if (!hasRun()) return 0;
    if (item == 3 && !run.healed && run.hp < maxHealth()) return 60;
    if (item == 4 && !run.extraRoll) return 80;
    return 0;
}

// Spend gold and save the upgrade only if the item is available and affordable.
void SaveData::purchase(int item) {
    int cost = price(item);
    if (!cost || gold < cost) return;
    gold -= cost;
    switch (item) {
    case 0:
        ++metaHpLv;
        run.hp += 20;
        break;
    case 1:
        ++metaDmgLv;
        break;
    case 2:
        ++metaSpdLv;
        break;
    case 3:
        run.hp = std::min(float(maxHealth()), run.hp + maxHealth() * 0.25f);
        run.healed = true;
        break;
    case 4:
        run.extraRoll = true;
        break;
    }
    save();
}

// Credit stage rewards, save or end the run and return cumulative stats.
RunStats SaveData::settle(RunStats result, bool won, const StageConfig &stage) {
    gold += result.earned;
    run.totals.kills += result.kills;
    run.totals.perfect += result.perfect;
    run.totals.earned += result.earned;
    const auto summary = run.totals;
    if (won && stage.stage < StageConfig::finalStage) {
        run.history[stage.stage - 1] = stage.risk;
        ++run.stage;
        save();
        return summary;
    }
    if (won) {
        ++clears;
        bestScore = std::max(bestScore, run.totals.earned);
    }
    endRun();
    return summary;
}

// Clear the checkpoint and save the remaining permanent progress.
void SaveData::endRun() {
    run = {};
    save();
}

// Clear wallet, permanent upgrades, records and checkpoint while keeping settings.
void SaveData::resetAll() {
    gold = clears = bestScore = metaHpLv = metaDmgLv = metaSpdLv = 0;
    invalid = false;
    endRun();
}
