// Screen state, menu commands and visual effects.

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

// Identify the active gameplay, menu or result screen.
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
// Describe a command triggered by a menu selection.
enum class UiAction { NONE, START, RESUME, EXIT, FULLSCREEN, COLLIDERS, BUY, ADJUST, ERASE, FORFEIT, RETRY };

// Store the player and nearby enemy positions for one replay sample.
struct ReplayFrame {
    Vec2 player;
    std::vector<Vec2> enemies;
};
// Track a menu particle and its resting position.
struct UiParticle {
    float x, y, homeX, homeY;
};

// Manage screen navigation, campaign data and menu animations.
class GameUI {
  public:
    Screen screen = Screen::MENU;
    SaveData save;
    int perfectHits = 0;
    float survivalTime = 0.0f;
    bool bossTimeout = false;

    int lastRunGold = 0;
    // Initialize the menu particles and show a warning for invalid saves.
    GameUI();

    // Clear stage counters and replay history.
    void resetRun();

    StageConfig difficulty;
    RunStats summary;
    // Remember the current page and show the retry screen after a failed write.
    void checkSave();

    // Switch pages and reset selection and animation time.
    void setScreen(Screen next) {
        screen = next;
        selected = 0;
        elapsed = 0;
    }

    // Return the number of rows on the current screen.
    int optionCount() const;

    // Process a row index and return any command left for the game.
    UiAction activate(int index);

    // Handle a key code and return the resulting menu command.
    UiAction key(int keycode);

    // Remember the cursor in logical screen coordinates for menu effects.
    void mouse(float x, float y) {
        mouseX = x;
        mouseY = y;
    }

    // Hit-test a logical screen point and return the resulting command.
    UiAction click(float x, float y);

    // Advance screen time and animate the active page for dt seconds.
    void update(float dt);

    // Record nearby positions every tenth of a second and retain five seconds of replay.
    void capture(float dt, Vec2 player, const EnemyList &enemies);

    // Render the current page using the supplied font, stats and sprites.
    void draw(ALLEGRO_FONT *font, int kills, int level, const SpriteAssets &sprites) const;

  private:
    int selected = 0;
    // Describe a selectable row with a command or destination.
    struct Button {
        std::string label;
        UiAction action = UiAction::NONE;
        Screen destination = Screen::MENU;
        bool enabled;
        // Create a row that triggers a command when enabled.
        Button(std::string text, UiAction task, bool active = true)
            : label(std::move(text)), action(task), enabled(active) {}
        // Create a row that opens a page when enabled.
        Button(std::string text, Screen page, bool active = true)
            : label(std::move(text)), destination(page), enabled(active) {}
    };
    // Build the current rows shared by rendering and input.
    std::vector<Button> buttons() const;
    Screen previous = Screen::MENU, afterRetry = Screen::MENU;
    // Cycle a preset or change one risk value by the signed step.
    void adjust(int row, int step);
    // Return the horizontal half-size of the current menu buttons.
    float halfWidth() const;
    // Draw the selected risk levels and resulting stage modifiers.
    void drawDifficulty(ALLEGRO_FONT *font, const std::vector<Button> &rows) const;
    // Draw saved campaign progress with the supplied font.
    void drawProgress(ALLEGRO_FONT *font) const;
    // Draw the outcome and player statistics for the finished stage.
    void drawResult(ALLEGRO_FONT *font, int kills, int level) const;
    float elapsed = 0, mouseX = -500, mouseY = -500, sampleTimer = 0;
    PauseSlime slime;
    std::vector<UiParticle> particles;
    std::vector<ReplayFrame> replay;

    // Return the vertical position of a menu row by index.
    float buttonY(int i) const;

    // Render the two supplied title strings using the screen animation.
    void title(ALLEGRO_FONT *font, const char *a, const char *b) const;

    // Draw the animated star effect for the result screen.
    void drawStars() const;

    // Plot the recorded player and enemies on the defeat screen.
    void drawReplay() const;
};
