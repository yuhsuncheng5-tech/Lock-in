// Slime jump paths, pointer interaction and animation.

#include "PauseSlime.h"
#include "SpriteAssets.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// Sample a value between the given bounds using the mascot's own generator.
float PauseSlime::random(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(rng);
}

// Return the screen position including the current jump height.
Vec2 PauseSlime::position() const {
    float t = duration > 0 ? flight / duration : 0;
    return {ground.x, ground.y - 4 * height * t * (1 - t)};
}

// Return true and trigger an escape response if the point hits the slime.
bool PauseSlime::click(Vec2 point) {
    Vec2 body = position();
    float dx = body.x - point.x, dy = body.y - point.y;
    if (std::hypot(dx, dy) > 32) return false;
    escape = std::hypot(dx, dy) < 2 ? Vec2{512 - body.x, 450 - body.y} : Vec2{dx, dy};
    rippleOrigin = body;
    ripple = 0.4f;
    startled = true;
    wait = 0;
    return true;
}

// Choose a jump arc that avoids the pause controls and title.
void PauseSlime::jump() {
    Vec2 heading = startled ? escape : direction;
    float angle = std::atan2(heading.y, heading.x);
    if (!startled) angle += random(-1.5f, 1.5f);
    float distance = startled ? 195 : random(65, 145);
    // Try nearby angles first. Keep the entire arc clear of the title and buttons.
    for (int i = 0; i < 16; ++i) {
        float turn = ((i + 1) / 2) * (i % 2 ? 1 : -1) * 0.39269908f;
        Vec2 dir{std::cos(angle + turn), std::sin(angle + turn)};
        Vec2 end{ground.x + dir.x * distance, ground.y + dir.y * distance};
        if (end.x < 50 || end.x > 974 || end.y < 165 || end.y > 645) continue;
        if (std::max(ground.x, end.x) > 320 && std::min(ground.x, end.x) < 704 &&
            std::min(ground.y, end.y) < 525) continue;
        direction = dir;
        start = ground;
        target = end;
        height = startled ? 76 : random(30, 55);
        duration = startled ? 0.46f : 0.30f + distance / 850;
        flight = 0;
        startled = false;
        return;
    }
    // A long escape may not fit in the bottom strip. Retry as a short hop.
    startled = false;
    wait = 0.05f;
}

// Advance jump, rest and ripple timers by dt seconds.
void PauseSlime::update(float dt) {
    ripple = std::max(0.f, ripple - dt);
    if (duration == 0) {
        wait -= dt;
        if (wait <= 0) jump();
        return;
    }
    flight = std::min(duration, flight + dt);
    float t = flight / duration;
    ground = {start.x + (target.x - start.x) * t, start.y + (target.y - start.y) * t};
    if (flight >= duration) {
        duration = 0;
        wait = startled ? 0.06f : random(0.16f, 0.52f);
    }
}

// Draw the slime at its animated position using the shared sprites.
void PauseSlime::draw(const SpriteAssets &sprites) const {
    Vec2 body = position();
    float lift = ground.y - body.y;
    al_draw_filled_ellipse(ground.x, ground.y + 15, 22 - lift * 0.14f, 5, al_map_rgb(8, 17, 24));
    if (ripple > 0)
        al_draw_circle(rippleOrigin.x, rippleOrigin.y, 20 + (0.4f - ripple) * 95,
                       al_map_rgb(60, 180 * ripple / 0.4f, 165 * ripple / 0.4f), 2);
    // The side rows put the compressed pose second, unlike the front and back.
    int facing = spriteDirection(direction.x, direction.y, 3);
    auto action = duration > 0 ? SpriteAssets::WALK : SpriteAssets::IDLE;
    bool compressed = duration > 0 ? lift <= 4 : wait < 0.12f;
    int frame = (facing >= 2) == compressed ? 2 : 0;
    if (sprites.drawSlime(action, facing, frame, body.x, body.y + 8, 128)) return;

    // Missing asset fallback.
    al_draw_filled_ellipse(body.x, body.y, 22, 15, al_map_rgb(82, 229, 159));
    for (float side : {-1.f, 1.f}) {
        float x = body.x + direction.x * 5 + side * 6;
        float y = body.y + direction.y * 3;
        al_draw_filled_ellipse(x, y, 2.6f, startled ? 5 : 3.6f, al_map_rgb(14, 48, 56));
        al_draw_filled_circle(x, y - 1, 1, al_map_rgb(255, 255, 255));
    }
}
