#pragma once
#include "GameUI.h"
#include "SpriteAssets.h"
#include "Music.h"
#include "Player.h"
#include "TimingRing.h"
#include "WeaponSystem.h"
#include <vector>
class Game {
  public:
    Game() = default;
    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;
    ~Game();
    bool init();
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

    void startStage();
    void handleUiAction(UiAction action);
    bool handleEvent(const ALLEGRO_EVENT &ev);
    bool handleKeyDown(int key, unsigned int modifiers);
    void handleMouse(const ALLEGRO_MOUSE_EVENT &mouse, bool click);
    void strongAttack();
    void toggleFullscreen();
    std::array<float, 3> viewport() const;
    void update(float dt);
    void updateBattle(float dt);
    void resolveBattleOutcome();
    void draw();
    void drawWorld();
    void updateDust(float dt, Vec2 pos, bool moving);
    void drawFloor(float camX, float camY) const;
    void drawMinimap() const;
    void drawHud();
};
