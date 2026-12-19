// Interactive pause screen mascot.

#pragma once
#include "CombatInterface.h"
#include <random>

struct SpriteAssets;

// Animate a clickable slime independently of combat.
class PauseSlime {
  public:
    // Advance jump, rest and ripple timers by dt seconds.
    void update(float dt);
    // Draw the slime at its animated position using the shared sprites.
    void draw(const SpriteAssets &sprites) const;
    // Return true and trigger an escape response if the point hits the slime.
    bool click(Vec2 point);
    // Return the screen position including the current jump height.
    Vec2 position() const;

  private:
    Vec2 ground{150, 610}, start{}, target{}, rippleOrigin{};
    Vec2 direction{1, 0}, escape{};
    float wait = 0.18f, flight = 0, duration = 0, height = 0, ripple = 0;
    bool startled = false;
    std::minstd_rand rng{7531}; // UI motion never consumes combat randomness.
    // Sample a value between the given bounds using the mascot's own generator.
    float random(float low, float high);
    // Choose a jump arc that avoids the pause controls and title.
    void jump();
};
