// Ring timing, judgment and visual feedback.

#include "TimingRing.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>
#include <algorithm>
// Advance cooldowns and the shrinking cycle by dt seconds.
void TimingRing::update(float dt) {
    bool coolingDown = strongCooldown > 0.0f;
    strongCooldown = std::max(0.0f, strongCooldown - dt);
    effectTimer = std::max(0.0f, effectTimer - dt);
    if (slowDebuffTimer > 0.0f) slowDebuffTimer = std::max(0.0f, slowDebuffTimer - dt);

    if (missTimer > 0.0f)
        missTimer = std::max(0.0f, missTimer - dt);
    else if (!coolingDown) {
        float ringSpeedMultiplier = (slowDebuffTimer > 0.0f) ? 0.6f : 1.0f;
        ringTime = std::fmod(ringTime + dt * ringSpeedMultiplier, ringPeriod);
    }
}
// Compare the radius error with the perfect tolerance and return a timing grade.
TimingRing::Result TimingRing::judge(float tolerance) const {
    float error = std::abs(radius() - ringTarget);
    if (error > 22) return Result::Miss;
    return error <= tolerance ? Result::Perfect : Result::Good;
}
// Show the result and apply cooldown or miss delay. No target preserves the cycle.
void TimingRing::resolve(Result result, float cooldown) {
    feedback = result;
    effectTimer = 0.5f;
    if (result == Result::NoTarget) return;
    ringTime = 0;
    if (result == Result::Miss) {
        missTimer = 0.5f;
        return;
    }
    strongCooldown = cooldown;
    effectTimer = 0.35f;
}
// Draw the ring and timing feedback at the supplied player position.
void TimingRing::draw(Vec2 pos, float tolerance, ALLEGRO_FONT *font) const {
    float ringRadius = radius();
    al_draw_circle(pos.x, pos.y, ringTarget, al_map_rgb(40, 100, 75), tolerance * 2.0f);
    al_draw_circle(pos.x, pos.y, ringTarget, al_map_rgb(60, 195, 240), 2.0f);
    if (strongCooldown <= 0.0f) {
        ALLEGRO_COLOR ringColor = missTimer > 0.0f         ? al_map_rgb(240, 70, 70)
                                  : slowDebuffTimer > 0.0f ? al_map_rgb(190, 110, 255)
                                                           : al_map_rgb(255, 215, 50);
        al_draw_circle(pos.x, pos.y, ringRadius, ringColor, 3.0f);
    }
    if (slowDebuffTimer > 0.0f) {
        al_draw_textf(font, al_map_rgb(205, 135, 255), pos.x, pos.y + 58, ALLEGRO_ALIGN_CENTRE,
                      "SLOWED! %.1fs", slowDebuffTimer);
    }
    if (effectTimer > 0.0f)
        al_draw_text(font, al_map_rgb(255, 255, 255), pos.x, pos.y - 85, ALLEGRO_ALIGN_CENTRE,
                     feedback == Result::Perfect    ? "GREEN!"
                     : feedback == Result::Good     ? "GOOD!"
                     : feedback == Result::NoTarget ? "NO TARGET"
                                                    : "MISS!");
    if (strongCooldown > 0.0f)
        al_draw_textf(font, al_map_rgb(255, 255, 255), pos.x, pos.y + 75, ALLEGRO_ALIGN_CENTRE, "CD %.1f",
                      strongCooldown);
}
