#pragma once
#include "CombatInterface.h"
#include "Enemy.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>

enum class Screen { MENU, UPGRADES, SETTINGS, CREDITS, PLAYING, PAUSED, VICTORY, DEFEAT };
enum class UiAction { NONE, START, RESUME, RESTART, MENU, EXIT, FULLSCREEN, COLLIDERS };

struct ReplayFrame { Vec2 player; std::vector<Vec2> enemies; };
struct UiParticle { float x, y, homeX, homeY; };

class GameUI {
public:
    Screen screen = Screen::MENU;
    bool showColliders = false;
    bool preferredFullscreen = false;
    int perfectHits = 0;
    float survivalTime = 0.0f;
    bool bossTimeout = false;

    // 局外升級（Meta Progression）狀態與永久存檔
    int gold = 0;
    int lastRunGold = 0;
    int metaHpLv = 0;     // 0~5 級：每級開局 +20 最大生命
    int metaDmgLv = 0;    // 0~5 級：每級開局 +15% 基礎傷害
    int metaSpdLv = 0;    // 0~5 級：每級開局 +8% 移動速度
    static constexpr int kMaxMetaLevel = 5;

    GameUI() {
        std::ifstream file("lockin_settings.cfg");
        int value = 0;
        if (file >> value && (value == 0 || value == 1)) showColliders = value != 0;
        if (file >> value && (value == 0 || value == 1)) preferredFullscreen = value != 0;

        loadMeta();

        for (int i = 0; i < 35; ++i) {
            float x = 80.0f + (i % 7) * 140.0f;
            float y = 55.0f + (i / 7) * 135.0f;
            particles.push_back({x, y, x, y});
        }
    }

    void loadMeta() {
        std::ifstream file("lockin_meta.cfg");
        if (file >> gold >> metaHpLv >> metaDmgLv >> metaSpdLv) {
            gold = std::max(0, gold);
            metaHpLv = std::clamp(metaHpLv, 0, kMaxMetaLevel);
            metaDmgLv = std::clamp(metaDmgLv, 0, kMaxMetaLevel);
            metaSpdLv = std::clamp(metaSpdLv, 0, kMaxMetaLevel);
        }
    }

    void saveMeta() const {
        std::ofstream file("lockin_meta.cfg", std::ios::trunc);
        if (file) {
            file << gold << '\n' << metaHpLv << '\n' << metaDmgLv << '\n' << metaSpdLv << '\n';
        }
    }

    int getUpgradeCost(int currentLv) const {
        return 50 + currentLv * 40; // 50, 90, 130, 170, 210
    }

    float getBonusMaxHp() const { return metaHpLv * 20.0f; }
    float getDamageMultiplier() const { return 1.0f + metaDmgLv * 0.15f; }
    float getSpeedMultiplier() const { return 1.0f + metaSpdLv * 0.08f; }

    void saveSettings() const {
        std::ofstream file("lockin_settings.cfg", std::ios::trunc);
        if (file) file << (showColliders ? 1 : 0) << '\n' << (preferredFullscreen ? 1 : 0) << '\n';
    }

    void resetRun() {
        perfectHits = 0;
        survivalTime = 0;
        bossTimeout = false;
        lastRunGold = 0;
        runRewardGranted = false;
        replay.clear();
        sampleTimer = 0;
    }

    // 結算當局金幣並自動存檔（確保每局只發放一次）
    void grantRunGold(int kills, bool victory) {
        if (runRewardGranted) return;
        runRewardGranted = true;
        lastRunGold = kills * 3 + static_cast<int>(survivalTime * 0.5f) + perfectHits * 2 + (victory ? 100 : 0);
        gold += lastRunGold;
        saveMeta();
    }

    void setScreen(Screen next) { screen = next; selected = 0; elapsed = 0; }

    int optionCount() const {
        switch (screen) {
            case Screen::MENU: return 5;
            case Screen::UPGRADES: return 4;
            case Screen::SETTINGS: return 3;
            case Screen::CREDITS: return 1;
            case Screen::PAUSED: return 3;
            case Screen::VICTORY: case Screen::DEFEAT: return 3;
            default: return 0;
        }
    }

    UiAction activate(int index) {
        if (index < 0 || index >= optionCount()) return UiAction::NONE;
        if (screen == Screen::MENU) {
            if (index == 0) return UiAction::START;
            if (index == 1) { setScreen(Screen::UPGRADES); return UiAction::NONE; }
            if (index == 2) { setScreen(Screen::SETTINGS); return UiAction::NONE; }
            if (index == 3) { setScreen(Screen::CREDITS); return UiAction::NONE; }
            return UiAction::EXIT;
        }
        if (screen == Screen::UPGRADES) {
            if (index == 0 && metaHpLv < kMaxMetaLevel) {
                int cost = getUpgradeCost(metaHpLv);
                if (gold >= cost) { gold -= cost; ++metaHpLv; saveMeta(); }
            } else if (index == 1 && metaDmgLv < kMaxMetaLevel) {
                int cost = getUpgradeCost(metaDmgLv);
                if (gold >= cost) { gold -= cost; ++metaDmgLv; saveMeta(); }
            } else if (index == 2 && metaSpdLv < kMaxMetaLevel) {
                int cost = getUpgradeCost(metaSpdLv);
                if (gold >= cost) { gold -= cost; ++metaSpdLv; saveMeta(); }
            } else if (index == 3) {
                setScreen(Screen::MENU);
            }
            return UiAction::NONE;
        }
        if (screen == Screen::SETTINGS) {
            if (index == 0) return UiAction::FULLSCREEN;
            if (index == 1) return UiAction::COLLIDERS;
            setScreen(Screen::MENU); return UiAction::NONE;
        }
        if (screen == Screen::CREDITS) { setScreen(Screen::MENU); return UiAction::NONE; }
        if (screen == Screen::PAUSED) return index == 0 ? UiAction::RESUME : index == 1 ? UiAction::RESTART : UiAction::MENU;
        // VICTORY / DEFEAT
        if (index == 0) return UiAction::RESTART;
        if (index == 1) { setScreen(Screen::UPGRADES); return UiAction::NONE; }
        return UiAction::MENU;
    }

    UiAction key(int keycode) {
        int count = optionCount();
        if (!count) return UiAction::NONE;
        if (keycode == ALLEGRO_KEY_UP || keycode == ALLEGRO_KEY_W) selected = (selected + count - 1) % count;
        if (keycode == ALLEGRO_KEY_DOWN || keycode == ALLEGRO_KEY_S) selected = (selected + 1) % count;
        if (keycode == ALLEGRO_KEY_ENTER || keycode == ALLEGRO_KEY_PAD_ENTER) return activate(selected);
        return UiAction::NONE;
    }

    void mouse(float x, float y) { mouseX = x; mouseY = y; }

    UiAction click(float x, float y) {
        mouse(x, y);
        if (screen == Screen::PAUSED && std::abs(x - slimeX) < 35 && std::abs(y - slimeY) < 35) {
            slimeVelocity = x < 512 ? 300.0f : -300.0f;
            ripple = 0.6f;
            return UiAction::NONE;
        }
        float halfW = (screen == Screen::UPGRADES) ? 210.0f : 147.0f;
        for (int i = 0; i < optionCount(); ++i) {
            float y0 = buttonY(i);
            if (x >= 512.0f - halfW && x <= 512.0f + halfW && y >= y0 && y <= y0 + 42.0f) {
                selected = i;
                return activate(i);
            }
        }
        return UiAction::NONE;
    }

    void update(float dt) {
        elapsed += dt;
        ripple = std::max(0.0f, ripple - dt);
        if (screen == Screen::PAUSED) {
            slimeX += slimeVelocity * dt;
            if (slimeX < 70) { slimeX = 70; slimeVelocity = 75; }
            if (slimeX > 954) { slimeX = 954; slimeVelocity = -75; }
            slimeVelocity += ((slimeVelocity < 0 ? -75.0f : 75.0f) - slimeVelocity) * std::min(1.0f, dt * 2.0f);
            slimeY = 610.0f + 18.0f * std::sin(elapsed * 2.0f);
        }
        if (screen == Screen::MENU || screen == Screen::UPGRADES) for (auto& p : particles) {
            float dx = p.x - mouseX, dy = p.y - mouseY;
            float d = std::sqrt(dx * dx + dy * dy);
            float force = d > 0.01f && d < 110.0f ? (110.0f - d) * 4.0f / d : 0.0f;
            p.x += ((p.homeX - p.x) * 2.0f + dx * force) * dt;
            p.y += ((p.homeY - p.y) * 2.0f + dy * force) * dt;
        }
    }

    void capture(float dt, Vec2 player, const std::vector<Enemy>& enemies) {
        survivalTime += dt;
        sampleTimer += dt;
        if (sampleTimer < 0.1f) return;
        sampleTimer -= 0.1f;
        ReplayFrame frame; frame.player = player;
        for (const auto& e : enemies) {
            if (!e.isAlive()) continue;
            float dx = e.getPos().x - player.x, dy = e.getPos().y - player.y;
            if (dx * dx + dy * dy < 400.0f * 400.0f) frame.enemies.push_back(e.getPos());
            if (frame.enemies.size() == 32) break;
        }
        replay.push_back(std::move(frame));
        if (replay.size() > 50) replay.erase(replay.begin());
    }

    void draw(ALLEGRO_FONT* font, int kills, int level, bool fullscreen) const {
        if (screen == Screen::PLAYING) return;
        al_draw_filled_rectangle(0, 0, 1024, 720, al_map_rgba(8, 12, 24, 235));
        if (screen == Screen::MENU) {
            for (const auto& p : particles) al_draw_filled_circle(p.x, p.y, 3, al_map_rgb(60, 165, 170));
            title(font, "LOCK IN!", "SURVIVE THE RHYTHM");
            al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 175, ALLEGRO_ALIGN_CENTRE, "GOLD: %d", gold);
        } else if (screen == Screen::UPGRADES) {
            for (const auto& p : particles) al_draw_filled_circle(p.x, p.y, 3, al_map_rgb(60, 165, 170));
            title(font, "UPGRADES", "PERMANENT STAT ENHANCEMENTS");
            al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 180, ALLEGRO_ALIGN_CENTRE, "AVAILABLE GOLD: %d", gold);
        } else if (screen == Screen::SETTINGS) {
            title(font, "SETTINGS", "PREFERENCES ARE SAVED LOCALLY");
        } else if (screen == Screen::CREDITS) {
            title(font, "CREDITS", "PROGRAMMING II FINAL PROJECT");
            al_draw_text(font, al_map_rgb(210, 225, 240), 512, 195, ALLEGRO_ALIGN_CENTRE, "TEAM: 114062172 / 114062371");
            al_draw_text(font, al_map_rgb(210, 225, 240), 512, 215, ALLEGRO_ALIGN_CENTRE, "ART: RGSDEV AND STEALTHIX (CC0)");
            al_draw_text(font, al_map_rgb(210, 225, 240), 512, 235, ALLEGRO_ALIGN_CENTRE, "MUSIC: SINGULARITY BY VITALEZZZ (CC0)");
            al_draw_text(font, al_map_rgb(170, 190, 210), 512, 255, ALLEGRO_ALIGN_CENTRE, "OPENGAMEART.ORG/CONTENT/SINGULARITY-0");
            al_draw_text(font, al_map_rgb(170, 190, 210), 512, 275, ALLEGRO_ALIGN_CENTRE, "SEE ASSET_REFERENCES.MD FOR SOURCES");
        } else if (screen == Screen::PAUSED) {
            title(font, "PAUSED", "ESC TO RESUME");
            al_draw_filled_ellipse(slimeX, slimeY, 22, 14, al_map_rgb(65, 210, 140));
            al_draw_filled_circle(slimeX - 7, slimeY - 2, 2, al_map_rgb(255,255,255));
            al_draw_filled_circle(slimeX + 7, slimeY - 2, 2, al_map_rgb(255,255,255));
            if (ripple > 0) al_draw_circle(slimeX, slimeY, 20 + (0.6f-ripple)*80, al_map_rgb(80, 200, 190), 2);
        } else {
            title(font, screen == Screen::VICTORY ? "VICTORY!" : "DEFEAT", screen == Screen::VICTORY ? "BOSS DEFEATED" : bossTimeout ? "BOSS TIMER EXPIRED" : "PLAYER HP DEPLETED");
            al_draw_textf(font, al_map_rgb(225, 235, 245), 512, 195, ALLEGRO_ALIGN_CENTRE,
                          "TIME: %.1fs    KILLS: %d    LEVEL: %d    PERFECT: %d", survivalTime, kills, level, perfectHits);
            al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 220, ALLEGRO_ALIGN_CENTRE,
                          "EARNED: +%d GOLD   (TOTAL: %d GOLD)", lastRunGold, gold);
            if (screen == Screen::VICTORY) drawStars();
            else drawReplay();
        }

        char buf0[64], buf1[64], buf2[64];
        const char* labels[5] = {};
        if (screen == Screen::MENU) {
            labels[0] = "START";
            labels[1] = "UPGRADES";
            labels[2] = "SETTINGS";
            labels[3] = "CREDITS";
            labels[4] = "QUIT GAME";
        } else if (screen == Screen::UPGRADES) {
            if (metaHpLv >= kMaxMetaLevel) std::snprintf(buf0, sizeof(buf0), "MAX HP +20 [LV 5/5 MAX]");
            else std::snprintf(buf0, sizeof(buf0), "MAX HP +20 [LV %d/5] - %d G", metaHpLv, getUpgradeCost(metaHpLv));

            if (metaDmgLv >= kMaxMetaLevel) std::snprintf(buf1, sizeof(buf1), "BASE DMG +15%% [LV 5/5 MAX]");
            else std::snprintf(buf1, sizeof(buf1), "BASE DMG +15%% [LV %d/5] - %d G", metaDmgLv, getUpgradeCost(metaDmgLv));

            if (metaSpdLv >= kMaxMetaLevel) std::snprintf(buf2, sizeof(buf2), "MOVE SPD +8%% [LV 5/5 MAX]");
            else std::snprintf(buf2, sizeof(buf2), "MOVE SPD +8%% [LV %d/5] - %d G", metaSpdLv, getUpgradeCost(metaSpdLv));

            labels[0] = buf0;
            labels[1] = buf1;
            labels[2] = buf2;
            labels[3] = "BACK";
        } else if (screen == Screen::SETTINGS) {
            labels[0] = fullscreen ? "FULLSCREEN: ON" : "FULLSCREEN: OFF";
            labels[1] = showColliders ? "COLLIDERS: ON" : "COLLIDERS: OFF";
            labels[2] = "BACK";
        } else if (screen == Screen::CREDITS) {
            labels[0] = "BACK";
        } else if (screen == Screen::PAUSED) {
            labels[0] = "RESUME";
            labels[1] = "RESTART";
            labels[2] = "QUIT TO MENU";
        } else {
            labels[0] = "RESTART";
            labels[1] = "UPGRADES";
            labels[2] = "EXIT TO MENU";
        }

        float halfW = (screen == Screen::UPGRADES) ? 210.0f : 147.0f;
        for (int i = 0; i < optionCount(); ++i) {
            float y = buttonY(i);
            bool hover = mouseX >= 512.0f - halfW && mouseX <= 512.0f + halfW && mouseY >= y && mouseY <= y + 42.0f;
            al_draw_filled_rounded_rectangle(512.0f - halfW, y, 512.0f + halfW, y + 42.0f, 5, 5, hover || selected == i ? al_map_rgb(50, 110, 125) : al_map_rgb(32, 48, 66));
            al_draw_rounded_rectangle(512.0f - halfW, y, 512.0f + halfW, y + 42.0f, 5, 5, al_map_rgb(120, 210, 210), 1.5f);
            al_draw_text(font, al_map_rgb(255, 255, 255), 512, y + 17, ALLEGRO_ALIGN_CENTRE, labels[i]);
        }
        al_draw_text(font, al_map_rgb(160, 180, 195), 512, 690, ALLEGRO_ALIGN_CENTRE, "MOUSE OR UP/DOWN + ENTER");
    }

private:
    int selected = 0;
    bool runRewardGranted = false;
    float elapsed = 0, mouseX = -500, mouseY = -500, slimeX = 150, slimeY = 610, slimeVelocity = 75, ripple = 0, sampleTimer = 0;
    std::vector<UiParticle> particles;
    std::vector<ReplayFrame> replay;

    float buttonY(int i) const {
        float startY = 260.0f;
        if (screen == Screen::CREDITS) startY = 330.0f;
        else if (screen == Screen::VICTORY || screen == Screen::DEFEAT) startY = 495.0f;
        else if (screen == Screen::UPGRADES) startY = 250.0f;
        return startY + i * 54.0f;
    }

    void title(ALLEGRO_FONT* font, const char* a, const char* b) const {
        ALLEGRO_TRANSFORM original = *al_get_current_transform(), heading;
        al_identity_transform(&heading);
        al_scale_transform(&heading, 3.0f, 3.0f);
        al_translate_transform(&heading, 512.0f, 85.0f);
        al_compose_transform(&heading, &original);
        al_use_transform(&heading);
        al_draw_text(font, al_map_rgb(100, 240, 210), 0, 0, ALLEGRO_ALIGN_CENTRE, a);
        al_use_transform(&original);
        al_draw_text(font, al_map_rgb(195, 210, 220), 512, 140, ALLEGRO_ALIGN_CENTRE, b);
    }

    void drawStars() const {
        int count = 5 + std::min(perfectHits, 35);
        for (int i = 0; i < count; ++i) {
            float x = 300.0f + static_cast<float>((i * 137 + 29) % 430);
            float y = 270.0f + static_cast<float>((i * 89 + 17) % 200);
            float dx = x - mouseX, dy = y - mouseY;
            if (dx*dx + dy*dy < 10000) al_draw_line(x, y, mouseX, mouseY, al_map_rgb(80,155,185), 1);
            al_draw_filled_circle(x, y, 2 + (i % 3), al_map_rgb(150, 240, 230));
        }
    }

    void drawReplay() const {
        al_draw_rectangle(290, 250, 734, 465, al_map_rgb(90, 140, 155), 1);
        if (replay.empty()) return;
        size_t index = static_cast<size_t>(elapsed * 10.0f) % replay.size();
        const auto& f = replay[index];
        al_draw_filled_circle(512, 360, 6, al_map_rgb(90, 240, 190));
        for (const auto& enemy : f.enemies) {
            float x = 512 + (enemy.x - f.player.x) * 0.25f;
            float y = 360 + (enemy.y - f.player.y) * 0.25f;
            if (x > 294 && x < 730 && y > 254 && y < 461) al_draw_filled_circle(x, y, 4, al_map_rgb(240, 95, 90));
        }
    }
};