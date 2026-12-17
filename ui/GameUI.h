#pragma once
#include "SaveData.h"
#include "PauseSlime.h"
#include "CombatInterface.h"
#include "Enemy.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

#include <vector>
#include <string>
#include <utility>

enum class Screen {
    MENU,
    UPGRADES,
    SETTINGS,
    CREDITS,
    PLAYING,
    PAUSED,
    VICTORY,
    DEFEAT,
    CAMP,
    DIFFICULTY,
    REPLACE,
    ABANDON,
    RESET,
    COMPLETE,
    PRACTICE_WIN,
    PRACTICE_LOSS,
    SAVE_ERROR,
    INVALID
};
enum class UiAction { NONE, START, RESUME, EXIT, FULLSCREEN, COLLIDERS, BUY, ADJUST, ERASE, FORFEIT, RETRY };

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

    StageConfig difficulty;
    RunStats summary;
    void checkSave();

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

    void draw(ALLEGRO_FONT *font, int kills, int level, const SpriteAssets &sprites) const;

  private:
    int selected = 0;
    struct Button {
        std::string label;
        UiAction action = UiAction::NONE;
        Screen destination = Screen::MENU;
        bool enabled;
        Button(std::string text, UiAction task, bool active = true)
            : label(std::move(text)), action(task), enabled(active) {}
        Button(std::string text, Screen page, bool active = true)
            : label(std::move(text)), destination(page), enabled(active) {}
    };
    std::vector<Button> buttons() const;
    Screen previous = Screen::MENU, afterRetry = Screen::MENU;
    void adjust(int row, int step);
    float halfWidth() const;
    void drawDifficulty(ALLEGRO_FONT *font, const std::vector<Button> &rows) const;
    void drawProgress(ALLEGRO_FONT *font) const;
    void drawResult(ALLEGRO_FONT *font, int kills, int level) const;
    float elapsed = 0, mouseX = -500, mouseY = -500, sampleTimer = 0;
    PauseSlime slime;
    std::vector<UiParticle> particles;
    std::vector<ReplayFrame> replay;

    float buttonY(int i) const;

    void title(ALLEGRO_FONT *font, const char *a, const char *b) const;

    void drawStars() const;

    void drawReplay() const;
};
