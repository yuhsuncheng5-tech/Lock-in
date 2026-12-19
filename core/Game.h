// Game ownership and event loop interface.

#pragma once
#include "GameUI.h"
#include "SpriteAssets.h"
#include "Music.h"
#include "Player.h"
#include "TimingRing.h"
#include "WeaponSystem.h"
#include <vector>
// Coordinate the window, menus, player and combat systems.
class Game {
  public:
    // Construct the game state before opening Allegro resources.
    Game() = default;
    // Prevent two games from owning the same Allegro handles.
    Game(const Game &) = delete;
    // Disallow assignment to keep resource ownership unique.
    Game &operator=(const Game &) = delete;
    // Release Allegro resources when the game leaves scope.
    ~Game();
    // Set up Allegro and game assets. Return false if required setup fails.
    bool init();
    // Process queued events and draw frames until the game closes.
    void run();

  private:
    friend struct GameFlowTest;
    static constexpr float SCREEN_W = 1024.0f;
    static constexpr float SCREEN_H = 720.0f;
    static constexpr float WORLD_W = 2400.0f;
    static constexpr float WORLD_H = 2400.0f;
    static constexpr float FPS = 60.0f;

    ALLEGRO_DISPLAY *display = nullptr;
    ALLEGRO_EVENT_QUEUE *queue = nullptr;
    ALLEGRO_TIMER *timer = nullptr;
    ALLEGRO_FONT *font = nullptr;
    SpriteAssets spriteAssets;
    GameUI ui;
    Music music;
    Player hero;
    TimingRing ring;
    WaveSpawner spawner{WORLD_W, WORLD_H};
    WeaponSystem weapons{spawner};
    // Track a trail particle in world space until its lifetime expires.
    struct Dust {
        Vec2 pos;
        float life;
    };
    static constexpr float dustLifetime = 0.35f;
    std::vector<Dust> dust;
    float dustTimer = 0;
    float mouseX = -1, mouseY = -1;
    bool keys[ALLEGRO_KEY_MAX] = {false};
    bool practice = false;
    bool invincible = false;
    bool running = true;
    bool redraw = true;

    // Restore the player and reset combat for the selected stage.
    void startStage();
    // Apply a menu command to the game, display or running state.
    void handleUiAction(UiAction action);
    // Dispatch one Allegro event. Return false to skip the rest of this loop iteration.
    bool handleEvent(const ALLEGRO_EVENT &ev);
    // Record the key and route shortcuts. Return false for a consumed menu, pause or display key.
    bool handleKeyDown(int key, unsigned int modifiers);
    // Convert window coordinates to game coordinates and route hover or clicks.
    void handleMouse(const ALLEGRO_MOUSE_EVENT &mouse, bool click);
    // Judge the timing ring, attempt a cast and check for an immediate win.
    void strongAttack();
    // Switch display mode and remember the preference.
    void toggleFullscreen();
    // Return the scale and left and top offsets shared by drawing and mouse input.
    std::array<float, 3> viewport() const;
    // Advance UI and music, then step combat if play is active and no choice is pending.
    void update(float dt);
    // Simulate dt seconds and apply damage, pickups and the battle outcome.
    void updateBattle(float dt);
    // Handle a finished battle, update rewards when eligible and select the result screen.
    void resolveBattleOutcome();
    // Compose the current frame at the window scale and present it.
    void draw();
    // Draw the arena and combat layers relative to the camera.
    void drawWorld();
    // Age trail particles by dt seconds and emit new ones at the moving player.
    void updateDust(float dt, Vec2 pos, bool moving);
    // Draw the arena floor using the camera offset.
    void drawFloor(float camX, float camY) const;
    // Project world positions onto the small arena map.
    void drawMinimap() const;
    // Draw player stats, stage timers and combat indicators.
    void drawHud();
};
