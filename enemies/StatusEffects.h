// Per-enemy control effects and damage timers.

#pragma once
#include <algorithm>
// Store temporary movement, damage and weapon effects on one enemy.
struct StatusEffects {
    float slow = 0, slowTime = 0, stun = 0, frozen = 0, vulnerability = 0;
    float burnNext = 0, burnDamage = 0, orbitDelay = 0;
    int burnTicks = 0, frostHits = 0, shards = 0;
    int fireSpread = 0;
    float marked = 0;

    // Tick control timers, scale dt for slow and return false while immobilized.
    bool advance(float &dt) {
        slowTime = std::max(0.f, slowTime - dt);
        frozen = std::max(0.f, frozen - dt);
        stun = std::max(0.f, stun - dt);
        if (frozen > 0 || stun > 0) return false;
        if (slowTime > 0) dt *= 1 - slow;

        return true;
    }
    // Start six burn ticks with the given damage and spread rank unless already burning.
    void ignite(float power, int spread) {
        if (burnTicks) return;
        burnTicks = 6;
        burnNext = 0.5f;
        burnDamage = power;
        fireSpread = spread;
    }
};
