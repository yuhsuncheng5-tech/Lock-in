// Difficulty scaling and stage rewards.

#pragma once
#include <array>

// Combine the stage number with three optional risk levels.
struct StageConfig {
    static constexpr int finalStage = 3;
    static constexpr int survivalSeconds = 90;
    static constexpr int bossSeconds = 90;
    int stage = 1;
    // Optional risk levels above the stage baseline, each from 0 to 2.
    std::array<int, 3> risk{};
    // Return the enemy spawn rate multiplier.
    float frequency() const { return 1 + 0.15f * (stage - 1) + 0.10f * risk[0]; }
    // Return the regular enemy HP multiplier.
    float health() const { return 1 + 0.25f * (stage - 1) + 0.15f * risk[1]; }
    // Return the boss HP multiplier with half the regular HP increase.
    float bossHealth() const { return (1 + health()) / 2; }
    // Return the enemy damage multiplier.
    float damage() const { return 1 + 0.10f * (stage - 1 + risk[2]); }
    // Return the stage clear reward in gold including selected risks.
    int bonus() const { return 100 + 10 * (risk[0] + risk[1] + risk[2]); }
};
