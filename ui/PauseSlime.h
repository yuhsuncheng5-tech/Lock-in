#pragma once
#include "CombatInterface.h"
#include <random>

struct SpriteAssets;

class PauseSlime {
  public:
    void update(float dt);
    void draw(const SpriteAssets &sprites) const;
    bool click(Vec2 point);
    Vec2 position() const;

  private:
    Vec2 ground{150, 610}, start{}, target{}, rippleOrigin{};
    Vec2 direction{1, 0}, escape{};
    float wait = 0.18f, flight = 0, duration = 0, height = 0, ripple = 0;
    bool startled = false;
    std::minstd_rand rng{7531}; // UI motion never consumes combat randomness.
    float random(float low, float high);
    void jump();
};
