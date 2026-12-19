// Strong attack timing and feedback interface.

#pragma once
#include "CombatInterface.h"
#include <allegro5/allegro_font.h>
// Track the shrinking ring, cooldown and temporary penalties.
class TimingRing {
  public:
    // Distinguish timing grades from a cast with no target.
    enum class Result { Perfect, Good, Miss, NoTarget };
    // Return whether a strong attack attempt is allowed.
    bool ready() const { return strongCooldown <= 0 && missTimer <= 0; }
    // Return whether the ring is currently slowed.
    bool slowed() const { return slowDebuffTimer > 0; }
    // Apply a temporary slowdown to the timing ring.
    void slow() { slowDebuffTimer = 3.5f; }
    // Advance cooldowns and the shrinking cycle by dt seconds.
    void update(float dt);
    // Compare the radius error with the perfect tolerance and return a timing grade.
    Result judge(float tolerance) const;
    // Show the result and apply cooldown or miss delay. No target preserves the cycle.
    void resolve(Result result, float cooldown);
    // Draw the ring and timing feedback at the supplied player position.
    void draw(Vec2 pos, float tolerance, ALLEGRO_FONT *font) const;

  private:
    // Return the current ring radius in pixels.
    float radius() const { return ringOuter - (ringOuter - ringInner) * ringTime / ringPeriod; }
    static constexpr float ringOuter = 130.0f, ringInner = 25.0f, ringTarget = 60.0f, ringPeriod = 1.0f;
    float ringTime = 0.0f, strongCooldown = 0.0f, missTimer = 0.0f, slowDebuffTimer = 0.0f;

    float effectTimer = 0;
    Result feedback = Result::Miss;
};
