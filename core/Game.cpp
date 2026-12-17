#include "Game.h"
#include "SpriteAssets.h"
#include "UpgradeUI.h"
#include <cstdio>
Game::~Game() {
    spriteAssets.clear();
    if (font) al_destroy_font(font);
    if (timer) al_destroy_timer(timer);
    if (queue) al_destroy_event_queue(queue);
    if (display) al_destroy_display(display);
}

bool Game::init() {
    if (!al_init()) return false;
    al_init_primitives_addon();
    al_init_font_addon();
    bool imageReady = al_init_image_addon();
    al_install_keyboard();
    if (!al_install_mouse()) {
        std::fprintf(stderr, "Failed to initialize mouse.\n");
        return false;
    }

    music.init();

    int displayFlags = ALLEGRO_RESIZABLE | (ui.save.preferredFullscreen ? ALLEGRO_FULLSCREEN_WINDOW : 0);
    al_set_new_display_flags(displayFlags);
    display = al_create_display(static_cast<int>(SCREEN_W), static_cast<int>(SCREEN_H));
    queue = al_create_event_queue();
    timer = al_create_timer(1.0 / FPS);
    font = al_create_builtin_font();

    if (!display || !queue || !timer || !font) {
        std::fprintf(stderr, "Failed to create display, event queue, timer or font.\n");
        return false;
    }
    al_show_mouse_cursor(display);
    if (imageReady)
        spriteAssets.load();
    else
        std::fprintf(stderr, "Image addon unavailable; using shape placeholders.\n");

    al_set_window_title(display, "LOCK IN!");
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_mouse_event_source());

    resetGame();
    al_start_timer(timer);
    return true;
}

void Game::run() {
    while (running) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (handleEvent(ev) && redraw && al_is_event_queue_empty(queue)) draw();
    }
}

void Game::resetGame() {
    dust.clear();
    dustTimer = 0;
    hero.reset({WORLD_W * 0.5f, WORLD_H * 0.5f}, ui.save);
    ring = {};
    weapons.reset();
    spawner.reset();
    ui.resetRun();
    music.restartBattle();
}
std::array<float, 3> Game::viewport() const {
    float width = static_cast<float>(al_get_display_width(display));
    float height = static_cast<float>(al_get_display_height(display));
    float scale = std::min(width / SCREEN_W, height / SCREEN_H);
    return std::array<float, 3>{scale, (width - SCREEN_W * scale) * 0.5f, (height - SCREEN_H * scale) * 0.5f};
}

void Game::toggleFullscreen() {
    bool fullscreen = (al_get_display_flags(display) & ALLEGRO_FULLSCREEN_WINDOW) != 0;
    if (al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, !fullscreen)) {
        ui.save.preferredFullscreen = !fullscreen;
        ui.save.saveSettings();
    } else {
        std::fprintf(stderr, "Could not toggle fullscreen.\n");
    }
    redraw = true;
}

void Game::handleUiAction(UiAction action) {
    if (action == UiAction::START || action == UiAction::RESTART || action == UiAction::RESUME ||
        action == UiAction::MENU)
        std::fill(std::begin(keys), std::end(keys), false);
    if (action == UiAction::START || action == UiAction::RESTART) {
        resetGame();
        ui.setScreen(Screen::PLAYING);
    } else if (action == UiAction::RESUME) {
        ui.setScreen(Screen::PLAYING);
    } else if (action == UiAction::MENU) {
        ui.setScreen(Screen::MENU);
    } else if (action == UiAction::EXIT) {
        running = false;
    } else if (action == UiAction::FULLSCREEN) {
        toggleFullscreen();
    } else if (action == UiAction::COLLIDERS) {
        ui.save.showColliders = !ui.save.showColliders;
        ui.save.saveSettings();
    }
}

void Game::strongAttack() {
    using Result = TimingRing::Result;
    const auto &build = hero.loadout();
    auto result = ring.judge(build.tolerance());
    if (result == Result::Miss)
        weapons.miss();
    else if (!weapons.strong(result == Result::Perfect, hero.snapshot().pos, build,
                             ui.save.getDamageMultiplier()))
        result = Result::NoTarget;
    else if (result == Result::Perfect)
        ++ui.perfectHits;
    ring.resolve(result, build.cooldown());
}

bool Game::handleEvent(const ALLEGRO_EVENT &ev) {
    if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
        running = false;
    } else if (ev.type == ALLEGRO_EVENT_DISPLAY_RESIZE) {
        al_acknowledge_resize(display);
        redraw = true;
    } else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES) {
        handleMouse(ev.mouse, false);
    } else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1) {
        handleMouse(ev.mouse, true);
    } else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
        return handleKeyDown(ev.keyboard.keycode, ev.keyboard.modifiers);
    } else if (ev.type == ALLEGRO_EVENT_KEY_UP) {
        keys[ev.keyboard.keycode] = false;
    } else if (ev.type == ALLEGRO_EVENT_TIMER) {
        update(1.0f / FPS);
        redraw = true;
    }
    return true;
}

void Game::handleMouse(const ALLEGRO_MOUSE_EVENT &mouse, bool click) {
    auto [scale, left, top] = viewport();
    if (scale <= 0) return;
    float x = (mouse.x - left) / scale, y = (mouse.y - top) / scale;
    if (!click) {
        mouseX = x;
        mouseY = y;
        ui.mouse(x, y);
    } else if (ui.screen != Screen::PLAYING)
        handleUiAction(ui.click(x, y));
    else if (hero.pending()) {
        if (upgrades::rerollAt(x, y))
            hero.reroll();
        else
            hero.chooseUpgrade(upgrades::cardAt(x, y));
    }
}

bool Game::handleKeyDown(int key, unsigned int modifiers) {
    bool wasDown = keys[key];
    keys[key] = true;

    if (!wasDown &&
        (key == ALLEGRO_KEY_F11 || (key == ALLEGRO_KEY_ENTER && (modifiers & ALLEGRO_KEYMOD_ALT)))) {
        toggleFullscreen();
        return false;
    }

    if (ui.screen != Screen::PLAYING) {
        if (!wasDown) {
            if (key == ALLEGRO_KEY_ESCAPE) {
                if (ui.screen == Screen::PAUSED)
                    handleUiAction(UiAction::RESUME);
                else if (ui.screen == Screen::UPGRADES || ui.screen == Screen::SETTINGS ||
                         ui.screen == Screen::CREDITS)
                    ui.setScreen(Screen::MENU);
            } else {
                handleUiAction(ui.key(key));
            }
        }
        return false;
    }

    if (!wasDown && key == ALLEGRO_KEY_ESCAPE) {
        ui.setScreen(Screen::PAUSED);
        std::fill(std::begin(keys), std::end(keys), false);
        return false;
    }
    if (!hero.pending() && key == ALLEGRO_KEY_R) {
        resetGame();
        std::fill(std::begin(keys), std::end(keys), false);
        keys[ALLEGRO_KEY_R] = true;
    }
    if (!wasDown && hero.pending() > 0) {
        if (key == ALLEGRO_KEY_TAB)
            hero.reroll();
        else if (key >= ALLEGRO_KEY_1 && key <= ALLEGRO_KEY_3)
            hero.chooseUpgrade(key - ALLEGRO_KEY_1);
    } else if (!wasDown && key == ALLEGRO_KEY_SPACE && ring.ready() &&
               (spawner.getPhase() == GamePhase::SURVIVAL || spawner.getPhase() == GamePhase::BOSS_FIGHT)) {
        strongAttack();
    }
    if (key == ALLEGRO_KEY_B && hero.pending() == 0 && spawner.getPhase() == GamePhase::SURVIVAL) {
        spawner.startBossFight(hero.snapshot());
    }

    return true;
}

void Game::update(float dt) {
    ui.update(dt);
    MusicMode musicMode = MusicMode::MENU;
    if (ui.screen == Screen::PLAYING)
        musicMode = hero.pending() > 0 ? MusicMode::PAUSED : MusicMode::BATTLE;
    else if (ui.screen == Screen::PAUSED)
        musicMode = MusicMode::PAUSED;
    music.sync(musicMode);
    if (ui.screen == Screen::PLAYING) {
        GamePhase phase = spawner.getPhase();

        if (hero.pending() == 0 && (phase == GamePhase::SURVIVAL || phase == GamePhase::BOSS_FIGHT)) {
            updateBattle(dt);
        }
    }
}

void Game::updateBattle(float dt) {
    ring.update(dt);
    float moveX = 0.0f, moveY = 0.0f;
    if (keys[ALLEGRO_KEY_W] || keys[ALLEGRO_KEY_UP]) moveY -= 1.0f;
    if (keys[ALLEGRO_KEY_S] || keys[ALLEGRO_KEY_DOWN]) moveY += 1.0f;
    if (keys[ALLEGRO_KEY_A] || keys[ALLEGRO_KEY_LEFT]) moveX -= 1.0f;
    if (keys[ALLEGRO_KEY_D] || keys[ALLEGRO_KEY_RIGHT]) moveX += 1.0f;

    hero.move(dt, moveX, moveY, WORLD_W, WORLD_H);
    const auto &player = hero.snapshot();
    updateDust(dt, player.pos, moveX != 0 || moveY != 0);
    weapons.update(dt, player.pos, hero.loadout(), ui.save.getDamageMultiplier());

    hero.regenerate(dt);
    auto combat = spawner.update(dt, player, hero.pickupRadius());
    ui.capture(dt, player.pos, spawner.getEnemies());

    if (combat.slowDebuffApplied) {
        ring.slow();
    }

    hero.takeDamage(combat.damageToPlayer);
    if (!player.isAlive) spawner.notifyPlayerDied();
    hero.heal(combat.healGained);
    hero.gainExp(combat.expGained);
    // 檢查是否進入勝利或戰敗結算，並發放局外升級金幣
    auto phase = spawner.getPhase();
    if (phase == GamePhase::VICTORY) {
        ui.grantRunGold(spawner.getKillCount(), true);
        ui.setScreen(Screen::VICTORY);
    } else if (phase == GamePhase::GAME_OVER) {
        ui.bossTimeout = spawner.getBossRemainingTime() <= 0.0f && player.isAlive;
        ui.grantRunGold(spawner.getKillCount(), false);
        ui.setScreen(Screen::DEFEAT);
    }
}

void Game::draw() {
    redraw = false;
    ALLEGRO_TRANSFORM transform;
    al_identity_transform(&transform);
    al_use_transform(&transform);
    al_clear_to_color(al_map_rgb(10, 12, 16));

    auto view = viewport();

    bool inGame = ui.screen == Screen::PLAYING || ui.screen == Screen::PAUSED;
    if (inGame) drawWorld();
    // === 階段 2：重置攝影機，繪製固定在螢幕上的 HUD、升級選單與 GameUI 畫面 ===
    al_identity_transform(&transform);
    al_scale_transform(&transform, view[0], view[0]);
    al_translate_transform(&transform, view[1], view[2]);
    al_use_transform(&transform);

    if (inGame) drawHud();
    bool fullscreen = (al_get_display_flags(display) & ALLEGRO_FULLSCREEN_WINDOW) != 0;
    ui.draw(font, spawner.getKillCount(), hero.currentLevel(), fullscreen);

    al_flip_display();
}

void Game::drawWorld() {
    const auto &player = hero.snapshot();
    auto view = viewport();
    ALLEGRO_TRANSFORM transform;
    float camX = player.pos.x - SCREEN_W * 0.5f;
    float camY = player.pos.y - SCREEN_H * 0.5f;

    // === 階段 1：套用「鏡頭跟隨」轉換，繪製世界地圖與物件 ===
    al_identity_transform(&transform);
    al_translate_transform(&transform, -camX, -camY);
    al_scale_transform(&transform, view[0], view[0]);
    al_translate_transform(&transform, view[1], view[2]);
    al_use_transform(&transform);

    drawFloor(camX, camY);
    for (const auto &particle : dust) {
        float t = particle.life / dustLifetime;
        al_draw_filled_circle(particle.pos.x, particle.pos.y, 5.5f * t,
                              al_map_rgba(190, 210, 235, static_cast<unsigned char>(140 * t)));
    }

    al_draw_rectangle(0, 0, WORLD_W, WORLD_H, al_map_rgb(200, 60, 60), 6.0f);
    float attackRange = weapons.autoRange(hero.loadout());
    al_draw_circle(player.pos.x, player.pos.y, attackRange, al_map_rgba(60, 80, 110, 80), 1.0f);

    weapons.drawGround();
    spawner.draw(spriteAssets);
    weapons.draw();

    if (ui.save.showColliders) {
        al_draw_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(0, 255, 255), 1.5f);
        spawner.drawColliders();
    }

    hero.draw(spriteAssets, ring.slowed());
    ring.draw(player.pos, hero.loadout().tolerance(), font);
}

void Game::drawHud() {
    const auto &build = hero.loadout();
    char hud[160];
    GamePhase phase = spawner.getPhase();
    if (phase == GamePhase::SURVIVAL) {
        int sec = static_cast<int>(spawner.getElapsedTime());
        std::snprintf(hud, sizeof(hud),
                      "TIME: %02d:%02d / 02:30   HP: %.0f/%.0f   LV: %d (%d/%d)   KILLS: %d   GOLD: %d   "
                      "[ESC: Pause]",
                      sec / 60, sec % 60, hero.health(), hero.maxHealth(), hero.currentLevel(),
                      hero.experience(), hero.threshold(), spawner.getKillCount(), ui.save.gold);
    } else {
        std::snprintf(hud, sizeof(hud), "%s TIME LEFT: %.1fs   HP: %.0f/%.0f   LV: %d   KILLS: %d",
                      spawner.isArenaShrinking() ? "BOSS ENRAGED!" : "BOSS FIGHT!",
                      spawner.getBossRemainingTime(), hero.health(), hero.maxHealth(), hero.currentLevel(),
                      spawner.getKillCount());
    }

    al_draw_filled_rectangle(0, 0, SCREEN_W, 32, al_map_rgba(10, 12, 18, 210));
    al_draw_text(font, al_map_rgb(255, 255, 255), 14, 11, 0, hud);

    drawMinimap();
    upgrades::drawBuild(font, build, weapons.readyCombo(), weapons.perfectCount());
    if (ui.screen == Screen::PLAYING && hero.pending() > 0)
        upgrades::drawCards(font, build, hero.offerLevel(), hero.pending(), mouseX, mouseY);
}


void Game::updateDust(float dt, Vec2 pos, bool moving) {
    if (moving) {
        dustTimer -= dt;
        if (dustTimer <= 0) {
            dustTimer = 0.06f;
            pos.x += std::uniform_int_distribution<int>(-6, 6)(dustRng);
            pos.y += std::uniform_int_distribution<int>(11, 17)(dustRng);
            dust.push_back({pos, dustLifetime});
        }
    }
    for (auto &particle : dust) particle.life -= dt;
    dust.erase(std::remove_if(dust.begin(), dust.end(), [](const Dust &p) { return p.life <= 0; }),
               dust.end());
}

void Game::drawFloor(float camX, float camY) const {
    const float tileSize = 80.0f;
    int startCol = std::max(0, static_cast<int>(std::floor(camX / tileSize)));
    int endCol   = std::min(static_cast<int>(WORLD_W / tileSize) - 1, static_cast<int>(std::ceil((camX + SCREEN_W) / tileSize)));
    int startRow = std::max(0, static_cast<int>(std::floor(camY / tileSize)));
    int endRow   = std::min(static_cast<int>(WORLD_H / tileSize) - 1, static_cast<int>(std::ceil((camY + SCREEN_H) / tileSize)));

    ALLEGRO_COLOR tileDark  = al_map_rgb(24, 29, 41);
    ALLEGRO_COLOR tileLight = al_map_rgb(33, 40, 56);
    for (int r = startRow; r <= endRow; ++r) {
        for (int c = startCol; c <= endCol; ++c) {
            float x = c * tileSize;
            float y = r * tileSize;
            al_draw_filled_rectangle(x, y, x + tileSize, y + tileSize, ((r + c) % 2 == 0) ? tileDark : tileLight);
        }
    }
}

void Game::drawMinimap() const {
    const auto &player = hero.snapshot();
    const float mapSize = 120.0f;
    const float mapX = SCREEN_W - mapSize - 14.0f;
    const float mapY = 44.0f;
    const float mapScaleX = mapSize / WORLD_W;
    const float mapScaleY = mapSize / WORLD_H;

    al_draw_filled_rectangle(mapX, mapY, mapX + mapSize, mapY + mapSize, al_map_rgba(12, 16, 24, 180));
    al_draw_rectangle(mapX, mapY, mapX + mapSize, mapY + mapSize, al_map_rgb(100, 130, 170), 1.5f);

    for (const auto& e : spawner.getEnemies()) {
        if (e->isAlive()) {
            auto c = e->getCollider();
            float ex = mapX + c.center.x * mapScaleX;
            float ey = mapY + c.center.y * mapScaleY;
            al_draw_filled_circle(ex, ey, 2.0f, al_map_rgb(240, 80, 80));
        }
    }
    if (player.isAlive) {
        float px = mapX + player.pos.x * mapScaleX;
        float py = mapY + player.pos.y * mapScaleY;
        al_draw_filled_circle(px, py, 3.0f, al_map_rgb(70, 255, 160));
    }
}
