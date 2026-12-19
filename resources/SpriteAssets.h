// Shared bitmap cache and directional animation helpers.

#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <array>
#include <cmath>
#include <cstdio>

// CC0 sprites are loaded once and shared by all instances.
// Own the character frames and slime sheet used by all actors.
struct SpriteAssets {
    // Initialize an empty bitmap cache.
    SpriteAssets() = default;
    // Prevent copying owned bitmap handles.
    SpriteAssets(const SpriteAssets &) = delete;
    // Disallow assignment to keep resource ownership unique.
    SpriteAssets &operator=(const SpriteAssets &) = delete;
    // Release all cached bitmaps.
    ~SpriteAssets() { clear(); }
    // Index the character frame sets.
    enum Asset { Hero, Skeleton, Monster, types };
    static constexpr int directions = 4, frames = 4;
    // Select the slime pose sequence.
    enum SlimeAction { WALK, HURT, ATTACK, IDLE, SLIME_ACTION_COUNT };
    std::array<std::array<std::array<ALLEGRO_BITMAP *, frames>, directions>, types> images{};
    ALLEGRO_BITMAP *slime = nullptr;

    // Replace cached bitmaps with frames from the game assets.
    void load() {
        clear();
        const char *names[] = {"Hero", "Skeleton", "Monster"};
        // Left uses a horizontally flipped right-facing frame.
        const char *dirs[] = {"down", "up", "right", "right"};
        for (int t = 0; t < types; ++t)
            for (int d = 0; d < directions; ++d)
                for (int f = 0; f < frames; ++f) {
                    char path[256];
                    // Skeleton's full profile hides both eyes. Use the three-quarter view on either side.
                    const char *pose = (t == Skeleton && d >= 2) ? "down_right" : dirs[d];
                    std::snprintf(path, sizeof(path), "assets/cc0/%s/idle_%s (%d).png", names[t], pose,
                                  f + 1);
                    images[t][d][f] = al_load_bitmap(path);
                }
        slime = al_load_bitmap("assets/cc0/slime.png");
    }
    // Destroy loaded bitmaps and reset their handles.
    void clear() {
        if (slime) al_destroy_bitmap(slime);
        slime = nullptr;
        for (auto &type : images)
            for (auto &direction : type)
                for (auto &image : direction) {
                    if (image) al_destroy_bitmap(image);
                    image = nullptr;
                }
    }
    // Draw the hero for the supplied facing and time, returning false if unavailable.
    bool drawHero(float time, float x, float y, float size, bool moving, int facing) const {
        return drawAsset(Hero, facing, time, x, y, size, moving);
    }
    // Map action, facing and frame to a sheet pose and report whether it was drawn.
    bool drawSlime(SlimeAction action, int direction, int frame, float x, float y, float size) const {
        if (!slime || al_get_bitmap_width(slime) != 64 || al_get_bitmap_height(slime) != 128 ||
            direction < 0 || direction >= 4)
            return false;
        // The CC0 pack has two movement frames per direction, but no separate attack/hurt sheets.
        // Game directions: down, up, left, right. Sheet rows: down, right, up, left.
        const int rowMap[] = {0, 2, 3, 1};
        int selected = (frame / 2) % 2;
        ALLEGRO_COLOR tint = action == HURT ? al_map_rgb(255, 140, 140) : al_map_rgb(255, 255, 255);
        al_draw_tinted_scaled_bitmap(slime, tint, selected * 32, rowMap[direction] * 32, 32, 32,
                                     x - size * 0.5f, y - size * 0.5f, size, size, 0);
        return true;
    }
    // Draw a scaled character frame or return false if its direction or image is unavailable.
    bool drawAsset(Asset assetType, int dir, float time, float x, float y, float size, bool moving) const {
        if (dir < 0 || dir >= directions) return false;
        int frame = static_cast<int>(time * (moving ? 8.0f : 5.0f)) % frames;
        ALLEGRO_BITMAP *image = images[assetType][dir][frame];
        if (!image) return false;
        float w = static_cast<float>(al_get_bitmap_width(image)),
              h = static_cast<float>(al_get_bitmap_height(image));
        al_draw_scaled_bitmap(image, 0, 0, w, h, x - size * 0.5f, y - size * 0.5f, size, size,
                              dir == 2 ? ALLEGRO_FLIP_HORIZONTAL : 0);
        return true;
    }
};

// Map the dominant movement axis to a facing, keeping the previous one at rest.
inline int spriteDirection(float dx, float dy, int previous) {
    if (std::abs(dx) < 0.001f && std::abs(dy) < 0.001f) return previous;
    if (std::abs(dx) > std::abs(dy)) return dx < 0 ? 2 : 3;
    return dy < 0 ? 1 : 0;
}
