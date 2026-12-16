#pragma once
#include "SaveData.h"
#include "CombatInterface.h"
#include "Enemy.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

#include <vector>

enum class Screen { MENU, UPGRADES, SETTINGS, CREDITS, PLAYING, PAUSED, VICTORY, DEFEAT };
enum class UiAction { NONE, START, RESUME, RESTART, MENU, EXIT, FULLSCREEN, COLLIDERS };

struct ReplayFrame {
    Vec2 player;
    std::vector<Vec2> enemies;
};
struct UiParticle {
    float x, y, homeX, homeY;
};

class GameUI {
  public:
    Screen screen = Screen::MENU;
    SaveData save;
    int perfectHits = 0;
    float survivalTime = 0.0f;
    bool bossTimeout = false;

    int lastRunGold = 0;
    GameUI();

    void resetRun();

    // 結算當局金幣並自動存檔（確保每局只發放一次）
    void grantRunGold(int kills, bool victory);

    void setScreen(Screen next) {
        screen = next;
        selected = 0;
        elapsed = 0;
    }

    int optionCount() const;

    UiAction activate(int index);

    UiAction key(int keycode);

    void mouse(float x, float y) {
        mouseX = x;
        mouseY = y;
    }

    UiAction click(float x, float y);

    void update(float dt);

    void capture(float dt, Vec2 player, const EnemyList &enemies);

    void draw(ALLEGRO_FONT *font, int kills, int level, bool fullscreen) const;

  private:
    int selected = 0;
    bool runRewardGranted = false;
    float elapsed = 0, mouseX = -500, mouseY = -500, slimeX = 150, slimeY = 610, slimeVelocity = 75,
          ripple = 0, sampleTimer = 0;
    std::vector<UiParticle> particles;
    std::vector<ReplayFrame> replay;

    float buttonY(int i) const;

    void title(ALLEGRO_FONT *font, const char *a, const char *b) const;

    void drawStars() const;

    void drawReplay() const;
};
