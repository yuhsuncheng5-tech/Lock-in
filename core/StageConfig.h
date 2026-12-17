#pragma once
#include <array>

struct StageConfig {
    static constexpr int finalStage = 3;
    static constexpr int survivalSeconds = 90;
    static constexpr int bossSeconds = 90;
    int stage = 1;
    // Optional risk levels above the stage baseline, each from 0 to 2.
    std::array<int, 3> risk{};
    float frequency() const { return 1 + 0.15f * (stage - 1) + 0.10f * risk[0]; }
    float health() const { return 1 + 0.25f * (stage - 1) + 0.15f * risk[1]; }
    float bossHealth() const { return (1 + health()) / 2; }
    float damage() const { return 1 + 0.10f * (stage - 1 + risk[2]); }
    int bonus() const { return 100 + 10 * (risk[0] + risk[1] + risk[2]); }
};
