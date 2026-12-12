#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <array>
#include <cmath>
#include <cstdio>

// Temporary artwork from the user's local course template. Each image is loaded once.
struct SpriteAssets {
    static constexpr int types = 4, directions = 4, frames = 4;
    std::array<std::array<std::array<ALLEGRO_BITMAP*, frames>, directions>, types> images{};
    // Slime sheets contain 64x64 frames in four direction rows.
    enum SlimeAction { WALK, HURT, ATTACK, IDLE, SLIME_ACTION_COUNT };
    std::array<ALLEGRO_BITMAP*, SLIME_ACTION_COUNT> slime{};
    ALLEGRO_BITMAP* heroIdle = nullptr;
    ALLEGRO_BITMAP* heroRun = nullptr;

    void load() {
        const char* names[] = {"WolfKnight", "Wolf", "CaveMan", "DemonNinja"};
        const char* dirs[] = {"DOWN", "UP", "LEFT", "RIGHT"};
        for (int t = 0; t < types; ++t) for (int d = 0; d < directions; ++d) for (int f = 0; f < frames; ++f) {
            char path[256];
            std::snprintf(path, sizeof(path), "CSI2P2-Final-Project-Template/assets/image/monster/%s/%s_%d.png", names[t], dirs[d], f);
            images[t][d][f] = al_load_bitmap(path);
        }
        const char* actions[] = {"Walk", "Hurt", "Attack", "Idle"};
        for (int a = 0; a < SLIME_ACTION_COUNT; ++a) {
            char path[256];
            std::snprintf(path, sizeof(path), "assets/third_party/craftpix_slimes/PNG/Slime1/With_shadow/Slime1_%s_with_shadow.png", actions[a]);
            slime[a] = al_load_bitmap(path);
        }
        heroIdle = al_load_bitmap("assets/third_party/craftpix_cyberpunk/1 Biker/Biker_idle.png");
        heroRun = al_load_bitmap("assets/third_party/craftpix_cyberpunk/1 Biker/Biker_run.png");
    }
    void clear() {
        if (heroIdle) al_destroy_bitmap(heroIdle);
        if (heroRun) al_destroy_bitmap(heroRun);
        heroIdle = heroRun = nullptr;
        for (auto& image : slime) { if (image) al_destroy_bitmap(image); image = nullptr; }
        for (auto& type : images) for (auto& direction : type) for (auto& image : direction) {
            if (image) al_destroy_bitmap(image);
            image = nullptr;
        }
    }
    bool drawHero(float time, float x, float y, float size, bool moving, bool faceLeft) const {
        ALLEGRO_BITMAP* sheet = moving ? heroRun : heroIdle;
        if (!sheet || al_get_bitmap_height(sheet) != 48 || al_get_bitmap_width(sheet) % 48 != 0) return false;
        int count = al_get_bitmap_width(sheet) / 48;
        int frame = static_cast<int>(time * (moving ? 8.0f : 5.0f)) % count;
        // The artwork sits left and below the centre of its 48x48 transparent cell.
        // Use a stable body anchor across frames to avoid animation jitter.
        constexpr float bodyAnchorX = 15.0f, bodyAnchorY = 31.0f;
        const float scale = size / 48.0f;
        const float anchorX = faceLeft ? 48.0f - bodyAnchorX : bodyAnchorX;
        al_draw_scaled_bitmap(sheet, frame * 48, 0, 48, 48, x - anchorX * scale, y - bodyAnchorY * scale,
                              size, size, faceLeft ? ALLEGRO_FLIP_HORIZONTAL : 0);
        return true;
    }
    bool drawSlime(SlimeAction action, int direction, int frame, float x, float y, float size) const {
        ALLEGRO_BITMAP* sheet = slime[action];
        if (!sheet || al_get_bitmap_height(sheet) != 256 || al_get_bitmap_width(sheet) % 64 != 0) return false;
        int count = al_get_bitmap_width(sheet) / 64;
        if (direction < 0 || direction >= directions || frame < 0) return false;
        frame %= count;
        al_draw_scaled_bitmap(sheet, frame * 64, direction * 64, 64, 64,
                              x - size * 0.5f, y - size * 0.5f, size, size, 0);
        return true;
    }
    bool draw(int type, int dir, float time, float x, float y, float size, bool moving) const {
        int frame = moving ? static_cast<int>(time * 8.0f) % frames : 0;
        ALLEGRO_BITMAP* image = images[type][dir][frame];
        if (!image) return false;
        float w = static_cast<float>(al_get_bitmap_width(image));
        float h = static_cast<float>(al_get_bitmap_height(image));
        al_draw_scaled_bitmap(image, 0, 0, w, h, x - size * 0.5f, y - size * 0.5f, size, size, 0);
        return true;
    }
};

inline SpriteAssets spriteAssets;

inline int spriteDirection(float dx, float dy, int previous) {
    if (std::abs(dx) < 0.001f && std::abs(dy) < 0.001f) return previous;
    if (std::abs(dx) > std::abs(dy)) return dx < 0 ? 2 : 3;
    return dy < 0 ? 1 : 0;
}
