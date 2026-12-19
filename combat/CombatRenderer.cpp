// Weapon effects in world coordinates.

#include "WeaponSystem.h"

// Draw persistent weapon effects beneath the actors.
void WeaponSystem::drawGround() const {
    using namespace upgrades;
    for (const auto &f : fields) {
        float x = f.p.x, y = f.p.y, r = f.radius;
        if (f.style == Fire) {
            float fade = std::min(1.f, f.life * 2);
            al_draw_filled_circle(x, y, r, al_map_rgba_f(0.32f * fade, 0.06f * fade, 0, 0.55f * fade));
            al_draw_circle(x, y, r, al_map_rgba_f(fade, 0.4f * fade, 0, fade), 2);
            for (int i = 0; i < 22; ++i) {
                float age = std::fmod(f.life * 1.7f + i * 0.39f, 1.f);
                Vec2 p = offset(f.p, unit(i * 2.4f), r * std::sqrt(i / 24.f));
                al_draw_filled_triangle(p.x - 4, p.y, p.x + 4, p.y, p.x + std::sin(age * 6) * 3,
                                        p.y - 18 * age,
                                        al_map_rgba_f(fade, (0.2f + 0.6f * age) * fade, 0, fade));
            }
        } else if (f.style == Wave) {
            al_draw_circle(x, y, r, al_map_rgb(50, 165, 105), 2);
            al_draw_circle(x, y, r * std::max(0.f, 1 - f.tick * 2), al_map_rgb(70, 220, 145), 2);
        } else {
            al_draw_filled_circle(x, y, r, al_map_rgba(22, 10, 48, 125));
            al_draw_filled_circle(x, y, r * 0.22f, al_map_rgb(6, 3, 18));
            for (int i = 0; i < 4; ++i) {
                float t = std::fmod(f.life + i * 0.25f, 1.f);
                al_draw_arc(x, y, r * (0.25f + 0.75f * t), f.life * 5 + i * 2, 3.8f,
                            al_map_rgb(165, 110, 255), 3);
            }
        }
    }
    for (auto &ev : events)
        if (ev.skill.style == Thunder && ev.repeats)
            al_draw_circle(ev.p.x, ev.p.y, 68, al_map_rgb(245, 217, 80), 2);
}

// Draw shots, orbiting weapons and hit flashes above the ground.
void WeaponSystem::draw() const {
    using namespace upgrades;
    auto cyan = al_map_rgb(105, 235, 255), gold = al_map_rgb(255, 193, 35);
    for (auto p : orbs) {
        al_draw_filled_circle(p.x, p.y, 17, al_map_rgb(104, 60, 205));
        al_draw_circle(p.x, p.y, 17, al_map_rgb(215, 160, 255), 2);
        al_draw_filled_circle(p.x, p.y, 7, cyan);
    }
    for (auto &projectile : projectiles) {
        auto s = projectile.skill.style;
        auto color = s == Fire ? al_map_rgb(255, 87, 20) : s == Ice || s == Frost ? cyan : gold;
        for (int i = 4; i >= 1; --i) {
            Vec2 tail = offset(projectile.p, projectile.dir, -6 * i);
            float spread = std::sin(projectile.remaining * 0.1f + i) * i * 1.4f;
            for (float side : {-spread, spread})
                al_draw_filled_circle(tail.x - projectile.dir.y * side, tail.y + projectile.dir.x * side,
                                      5 - i, color);
        }
        al_draw_filled_circle(projectile.p.x, projectile.p.y, projectile.radius(), color);
        al_draw_filled_circle(projectile.p.x, projectile.p.y, projectile.radius() * 0.56f,
                              al_map_rgb(255, 248, 202));
    }
    for (auto &f : flashes) {
        float x = f.p.x, y = f.p.y;
        if (f.style == Shot)
            al_draw_line(x, y, f.end.x, f.end.y, cyan, 3);
        else if (f.style == Chain || f.style == Thunder) {
            Vec2 prev = f.p, end = f.style == Thunder ? Vec2{x, y - 240} : f.end;
            for (int i = 1; i <= 8; ++i) {
                float shift = i == 8 ? 0 : std::sin(i * 14.f + f.life * 65) * 8;
                Vec2 next{x + (end.x - x) * i / 8 + shift, y + (end.y - y) * i / 8 - shift};
                al_draw_line(prev.x, prev.y, next.x, next.y, cyan, 3);
                prev = next;
            }
            if (f.style == Thunder) al_draw_circle(x, y, f.radius, gold, 4);
        } else if (f.style == Slash) {
            float start = std::atan2(f.end.y, f.end.x) - f.angle;
            al_draw_filled_pieslice(x, y, f.radius, start, 2 * f.angle, al_map_rgba(32, 72, 91, 100));
            al_draw_arc(x, y, f.radius, start, 2 * f.angle, cyan, 4);
        } else {
            auto color = f.style == Wave                      ? al_map_rgb(70, 255, 130)
                         : f.style == Hole                    ? al_map_rgb(191, 105, 255)
                         : f.style == Ice || f.style == Frost ? cyan
                                                              : gold;
            al_draw_circle(x, y, f.radius * (1 - f.life / 0.24f), color, 2 + 9 * f.life);
        }
    }
}
