#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <array>
#include "CombatInterface.h"
#include "WaveSpawner.h"
#include "SpriteAssets.h"
#include "GameUI.h"
#include "Music.h"
#include "WeaponSystem.h"
#include "UpgradeUI.h"

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const float SCREEN_W = 1024.0f;
    const float SCREEN_H = 720.0f;
    const float WORLD_W  = 2400.0f;
    const float WORLD_H  = 2400.0f;
    const float FPS = 60.0f;

    if (!al_init()) return -1;
    al_init_primitives_addon();
    al_init_font_addon();
    bool imageReady = al_init_image_addon();
    al_install_keyboard();
    if (!al_install_mouse()) {
        std::fprintf(stderr, "Failed to initialize mouse.\n");
        return -1;
    }

    GameUI ui;
    Music music;
    music.init();

    int displayFlags = ALLEGRO_RESIZABLE | (ui.preferredFullscreen ? ALLEGRO_FULLSCREEN_WINDOW : 0);
    al_set_new_display_flags(displayFlags);
    ALLEGRO_DISPLAY* display = al_create_display(static_cast<int>(SCREEN_W), static_cast<int>(SCREEN_H));
    ALLEGRO_EVENT_QUEUE* queue = al_create_event_queue();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / FPS);
    ALLEGRO_FONT* font = al_create_builtin_font();

    if (!display || !queue || !timer || !font) {
        std::fprintf(stderr, "Failed to create display, event queue, timer or font.\n");
        if (font) al_destroy_font(font);
        if (timer) al_destroy_timer(timer);
        if (queue) al_destroy_event_queue(queue);
        if (display) al_destroy_display(display);
        return -1;
    }
    al_show_mouse_cursor(display);
    if (imageReady) spriteAssets.load();
    else std::fprintf(stderr, "Image addon unavailable; using shape placeholders.\n");

    al_set_window_title(display, "LOCK IN!");
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_mouse_event_source());

    // --- 玩家數值（套用局外升級加成） ---
    PlayerSnapshot player;
    float playerAnimationTime = 0.0f;
    int playerFacing = 0;
    bool playerMoving = false;
    float playerHp = 100.0f;
    float playerMaxHp = 100.0f;
    float playerSpeed = 230.0f;
    int level = 1;
    int exp = 0;
    int expToNext = 30;

    upgrades::Build build;
    std::mt19937 cardRng(std::random_device{}());
    float regenTimer = 0, mouseX = -1, mouseY = -1;

    // The timing ring shrinks from 130 to 25 pixels in one second.
    constexpr float ringOuter = 130.0f, ringInner = 25.0f, ringTarget = 60.0f, ringPeriod = 1.0f;
    float ringTime = 0.0f, strongCooldown = 0.0f, missTimer = 0.0f, slowDebuffTimer = 0.0f;
    float effectTimer = 0.0f, magnetRadius = 110.0f;
    int effectType = 0, pendingUpgrades = 0;

    WaveSpawner spawner(WORLD_W, WORLD_H);

    WeaponSystem weapons(spawner);
    auto resetGame = [&]() {
        player.pos = { WORLD_W * 0.5f, WORLD_H * 0.5f };
        playerAnimationTime = 0.0f; playerMoving = false; playerFacing = 0;
        player.radius = 18.0f;
        player.isAlive = true;

        // 套用局外升級永久屬性
        playerMaxHp = 100.0f + ui.getBonusMaxHp();
        playerHp = playerMaxHp;
        playerSpeed = 230.0f * ui.getSpeedMultiplier();
        build = {};
        weapons.reset();
        regenTimer = 0;

        level = 1;
        exp = 0;
        expToNext = 30;
        magnetRadius = 110.0f;
        ringTime = 0.0f; strongCooldown = missTimer = slowDebuffTimer = effectTimer = 0.0f;
        pendingUpgrades = effectType = 0;
        spawner.reset();
        ui.resetRun();
        music.restartBattle();
    };
    resetGame();

    bool keys[ALLEGRO_KEY_MAX] = { false };
    bool running = true;
    bool redraw = true;

    auto viewport = [&]() {
        float width = static_cast<float>(al_get_display_width(display));
        float height = static_cast<float>(al_get_display_height(display));
        float scale = std::min(width / SCREEN_W, height / SCREEN_H);
        return std::array<float, 3>{scale, (width - SCREEN_W * scale) * 0.5f,
                                   (height - SCREEN_H * scale) * 0.5f};
    };

    auto toggleFullscreen = [&]() {
        bool fullscreen = (al_get_display_flags(display) & ALLEGRO_FULLSCREEN_WINDOW) != 0;
        if (al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, !fullscreen)) {
            ui.preferredFullscreen = !fullscreen;
            ui.saveSettings();
        } else {
            std::fprintf(stderr, "Could not toggle fullscreen.\n");
        }
        redraw = true;
    };

    auto handleUiAction = [&](UiAction action) {
        if (action == UiAction::START || action == UiAction::RESTART || action == UiAction::RESUME || action == UiAction::MENU)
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
            ui.showColliders = !ui.showColliders;
            ui.saveSettings();
        }
    };

    auto offerLevel = [&]() { return level - pendingUpgrades + 1; };
    auto reroll = [&]() {
        if (pendingUpgrades && build.rerolls) build.deal(offerLevel(), cardRng, true);
    };
    auto chooseUpgrade = [&](int choice) {
        if (pendingUpgrades <= 0 || choice < 0 || choice >= 3) return;
        auto card = build.cards[choice];
        build.apply(card);
        if (card.kind == upgrades::StatUp && card.id == upgrades::Health) {
            playerMaxHp += 20;
            playerHp = std::min(playerMaxHp, playerHp + 20);
        }
        playerSpeed = 230 * ui.getSpeedMultiplier() * (1 + 0.1f * build.stat[upgrades::Speed]);
        magnetRadius = 110 * (1 + 0.35f * build.stat[upgrades::Magnet]);
        if (--pendingUpgrades > 0) build.deal(offerLevel(), cardRng);
    };

    al_start_timer(timer);

    while (running) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            running = false;
        } else if (ev.type == ALLEGRO_EVENT_DISPLAY_RESIZE) {
            al_acknowledge_resize(display);
            redraw = true;
        } else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES) {
            auto view = viewport();
            if (view[0] > 0) {
                mouseX = (ev.mouse.x - view[1]) / view[0];
                mouseY = (ev.mouse.y - view[2]) / view[0];
                ui.mouse(mouseX, mouseY);
            }
        } else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            bool wasDown = keys[ev.keyboard.keycode];
            keys[ev.keyboard.keycode] = true;

            if (!wasDown && (ev.keyboard.keycode == ALLEGRO_KEY_F11 ||
                (ev.keyboard.keycode == ALLEGRO_KEY_ENTER &&
                 (ev.keyboard.modifiers & ALLEGRO_KEYMOD_ALT)))) {
                toggleFullscreen();
                continue;
            }

            if (ui.screen != Screen::PLAYING) {
                if (!wasDown) {
                    if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        if (ui.screen == Screen::PAUSED) handleUiAction(UiAction::RESUME);
                        else if (ui.screen == Screen::UPGRADES || ui.screen == Screen::SETTINGS || ui.screen == Screen::CREDITS) ui.setScreen(Screen::MENU);
                    } else {
                        handleUiAction(ui.key(ev.keyboard.keycode));
                    }
                }
                continue;
            }

            if (!wasDown && ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                ui.setScreen(Screen::PAUSED);
                std::fill(std::begin(keys), std::end(keys), false);
                continue;
            }
            if (!pendingUpgrades && ev.keyboard.keycode == ALLEGRO_KEY_R) {
                resetGame();
                std::fill(std::begin(keys), std::end(keys), false);
                keys[ALLEGRO_KEY_R] = true;
            }
            if (!wasDown && pendingUpgrades > 0) {
                if (ev.keyboard.keycode == ALLEGRO_KEY_TAB) reroll();
                else if (ev.keyboard.keycode >= ALLEGRO_KEY_1 && ev.keyboard.keycode <= ALLEGRO_KEY_3)
                    chooseUpgrade(ev.keyboard.keycode - ALLEGRO_KEY_1);
            } else if (!wasDown && ev.keyboard.keycode == ALLEGRO_KEY_SPACE && strongCooldown <= 0.0f && missTimer <= 0.0f &&
                       (spawner.getPhase() == GamePhase::SURVIVAL || spawner.getPhase() == GamePhase::BOSS_FIGHT)) {
                float ringRadius = ringOuter - (ringOuter - ringInner) * ringTime / ringPeriod;
                float greenTolerance = build.tolerance();
                float ringError = std::abs(ringRadius - ringTarget);
                if (ringError <= 22.0f) {
                    bool perfect = ringError <= greenTolerance;
                    if (weapons.strong(perfect, player.pos, build, ui.getDamageMultiplier())) {
                        if (perfect) ++ui.perfectHits;
                        effectType = perfect ? 1 : 2;
                        effectTimer = 0.35f;
                        strongCooldown = build.cooldown();
                        ringTime = 0;
                    } else {
                        effectType = 4; effectTimer = 0.5f;
                    }
                } else {
                    weapons.miss();
                    missTimer = 0.5f; effectType = 3; effectTimer = 0.5f;
                    ringTime = 0.0f;
                }
            }
            if (ev.keyboard.keycode == ALLEGRO_KEY_B && pendingUpgrades == 0 && spawner.getPhase() == GamePhase::SURVIVAL) {
                spawner.startBossFight(player);
            }
        } else if (ev.type == ALLEGRO_EVENT_KEY_UP) {
            keys[ev.keyboard.keycode] = false;
        } else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1) {
            auto view = viewport();
            if (view[0] > 0) {
                float x = (ev.mouse.x - view[1]) / view[0];
                float y = (ev.mouse.y - view[2]) / view[0];
                if (ui.screen != Screen::PLAYING) {
                    handleUiAction(ui.click(x, y));
                } else if (pendingUpgrades > 0) {
                    if (upgrades::rerollAt(x,y)) reroll();
                    else chooseUpgrade(upgrades::cardAt(x,y));
                }
            }
        } else if (ev.type == ALLEGRO_EVENT_TIMER) {
            float dt = 1.0f / FPS;
            ui.update(dt);
            MusicMode musicMode = MusicMode::MENU;
            if (ui.screen == Screen::PLAYING) musicMode = pendingUpgrades > 0 ? MusicMode::PAUSED : MusicMode::BATTLE;
            else if (ui.screen == Screen::PAUSED) musicMode = MusicMode::PAUSED;
            music.sync(musicMode);
            if (ui.screen == Screen::PLAYING) {
                GamePhase phase = spawner.getPhase();

                if (pendingUpgrades == 0 && (phase == GamePhase::SURVIVAL || phase == GamePhase::BOSS_FIGHT)) {
                    bool coolingDown = strongCooldown > 0.0f;
                    strongCooldown = std::max(0.0f, strongCooldown - dt);
                    effectTimer = std::max(0.0f, effectTimer - dt);
                    if (slowDebuffTimer > 0.0f) slowDebuffTimer = std::max(0.0f, slowDebuffTimer - dt);

                    if (missTimer > 0.0f) missTimer = std::max(0.0f, missTimer - dt);
                    else if (!coolingDown) {
                        float ringSpeedMultiplier = (slowDebuffTimer > 0.0f) ? 0.6f : 1.0f;
                        ringTime = std::fmod(ringTime + dt * ringSpeedMultiplier, ringPeriod);
                    }

                    // 1. 玩家移動
                    float moveX = 0.0f, moveY = 0.0f;
                    if (keys[ALLEGRO_KEY_W] || keys[ALLEGRO_KEY_UP])    moveY -= 1.0f;
                    if (keys[ALLEGRO_KEY_S] || keys[ALLEGRO_KEY_DOWN])  moveY += 1.0f;
                    if (keys[ALLEGRO_KEY_A] || keys[ALLEGRO_KEY_LEFT])  moveX -= 1.0f;
                    if (keys[ALLEGRO_KEY_D] || keys[ALLEGRO_KEY_RIGHT]) moveX += 1.0f;

                    playerMoving = moveX != 0.0f || moveY != 0.0f;
                    playerAnimationTime += dt;
                    playerFacing = spriteDirection(moveX, moveY, playerFacing);
                    if (moveX != 0.0f || moveY != 0.0f) {
                        float len = std::sqrt(moveX * moveX + moveY * moveY);
                        player.pos.x += (moveX / len) * playerSpeed * dt;
                        player.pos.y += (moveY / len) * playerSpeed * dt;
                        player.pos.x = std::clamp(player.pos.x, player.radius, WORLD_W - player.radius);
                        player.pos.y = std::clamp(player.pos.y, player.radius, WORLD_H - player.radius);
                    }

                    weapons.update(dt, player.pos, build, ui.getDamageMultiplier());
                    regenTimer += dt;
                    if (regenTimer >= 5) {
                        regenTimer -= 5;
                        playerHp = std::min(playerMaxHp, playerHp + 2 * build.stat[upgrades::Regen]);
                    }

                    // 3. 更新波次、怪物與掉落物
                    auto combat = spawner.update(dt, player, magnetRadius);
                    ui.capture(dt, player.pos, spawner.getEnemies());

                    if (combat.slowDebuffApplied) {
                        slowDebuffTimer = 3.5f;
                    }

                    if (combat.damageToPlayer > 0.0f) {
                        playerHp -= combat.damageToPlayer * (1 - 0.05f * build.stat[upgrades::Armor]);
                        if (playerHp <= 0.0f) {
                            playerHp = 0.0f;
                            player.isAlive = false;
                            spawner.notifyPlayerDied();
                        }
                    }

                    if (player.isAlive && combat.healGained > 0) {
                        playerHp = std::min(playerMaxHp, playerHp + static_cast<float>(combat.healGained));
                    }

                    if (combat.expGained > 0) {
                        exp += combat.expGained;
                        while (exp >= expToNext) {
                            exp -= expToNext;
                            level++;
                            expToNext = 30 + 8 * (level - 1);
                            ++pendingUpgrades;
                        }
                        if (pendingUpgrades) build.deal(offerLevel(), cardRng);
                    }

                    // 4. 檢查是否進入勝利或戰敗結算，並發放局外升級金幣
                    phase = spawner.getPhase();
                    if (phase == GamePhase::VICTORY) {
                        ui.grantRunGold(spawner.getKillCount(), true);
                        ui.setScreen(Screen::VICTORY);
                    } else if (phase == GamePhase::GAME_OVER) {
                        ui.bossTimeout = spawner.getBossRemainingTime() <= 0.0f && player.isAlive;
                        ui.grantRunGold(spawner.getKillCount(), false);
                        ui.setScreen(Screen::DEFEAT);
                    }
                }
            }

            redraw = true;
        }

        if (redraw && al_is_event_queue_empty(queue)) {
            redraw = false;
            ALLEGRO_TRANSFORM transform;
            al_identity_transform(&transform);
            al_use_transform(&transform);
            al_clear_to_color(al_map_rgb(10, 12, 16));

            auto view = viewport();

            if (ui.screen == Screen::PLAYING || ui.screen == Screen::PAUSED) {
                float camX = player.pos.x - SCREEN_W * 0.5f;
                float camY = player.pos.y - SCREEN_H * 0.5f;

                // === 階段 1：套用「鏡頭跟隨」轉換，繪製世界地圖與物件 ===
                al_identity_transform(&transform);
                al_translate_transform(&transform, -camX, -camY);
                al_scale_transform(&transform, view[0], view[0]);
                al_translate_transform(&transform, view[1], view[2]);
                al_use_transform(&transform);

                al_draw_filled_rectangle(0, 0, WORLD_W, WORLD_H, al_map_rgb(22, 26, 36));

                const float gridStep = 80.0f;
                float startX = std::max(0.0f, std::floor(camX / gridStep) * gridStep);
                float endX   = std::min(WORLD_W, camX + SCREEN_W + gridStep);
                float startY = std::max(0.0f, std::floor(camY / gridStep) * gridStep);
                float endY   = std::min(WORLD_H, camY + SCREEN_H + gridStep);

                ALLEGRO_COLOR gridColor = al_map_rgb(32, 38, 52);
                for (float gx = startX; gx <= endX; gx += gridStep) {
                    al_draw_line(gx, startY, gx, endY, gridColor, 1.0f);
                }
                for (float gy = startY; gy <= endY; gy += gridStep) {
                    al_draw_line(startX, gy, endX, gy, gridColor, 1.0f);
                }

                al_draw_rectangle(0, 0, WORLD_W, WORLD_H, al_map_rgb(200, 60, 60), 6.0f);
                float attackRange = weapons.autoRange(build);
                al_draw_circle(player.pos.x, player.pos.y, attackRange, al_map_rgba(60, 80, 110, 80), 1.0f);

                weapons.drawGround();
                spawner.draw();
                weapons.draw();

                if (ui.showColliders) {
                    al_draw_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(0, 255, 255), 1.5f);
                    for (const auto& e : spawner.getEnemies()) {
                        if (e.isAlive()) {
                            auto c = e.getCollider();
                            al_draw_circle(c.center.x, c.center.y, c.radius, al_map_rgb(255, 80, 220), 1.5f);
                        }
                    }
                }

                if (player.isAlive) {
                    al_draw_circle(player.pos.x, player.pos.y, player.radius + 5.0f, al_map_rgb(70, 220, 160), 2.0f);
                    if (slowDebuffTimer > 0.0f) {
                        al_draw_circle(player.pos.x, player.pos.y, player.radius + 9.0f, al_map_rgb(185, 95, 255), 2.5f);
                    }
                    if (!spriteAssets.drawHero(playerAnimationTime, player.pos.x, player.pos.y, 64.0f, playerMoving, playerFacing)) {
                        al_draw_filled_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(70, 220, 160));
                        al_draw_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(255, 255, 255), 2.0f);
                    }
                }

                float tolerance = build.tolerance();
                float ringRadius = ringOuter - (ringOuter - ringInner) * ringTime / ringPeriod;
                al_draw_circle(player.pos.x, player.pos.y, ringTarget, al_map_rgb(40, 100, 75), tolerance * 2.0f);
                al_draw_circle(player.pos.x, player.pos.y, ringTarget, al_map_rgb(60, 195, 240), 2.0f);
                if (strongCooldown <= 0.0f) {
                    ALLEGRO_COLOR ringColor = missTimer > 0.0f ? al_map_rgb(240, 70, 70) :
                                              slowDebuffTimer > 0.0f ? al_map_rgb(190, 110, 255) : al_map_rgb(255, 215, 50);
                    al_draw_circle(player.pos.x, player.pos.y, ringRadius, ringColor, 3.0f);
                }
                if (slowDebuffTimer > 0.0f) {
                    al_draw_textf(font, al_map_rgb(205, 135, 255), player.pos.x, player.pos.y + 58, ALLEGRO_ALIGN_CENTRE, "SLOWED! %.1fs", slowDebuffTimer);
                }
                if (effectTimer > 0.0f) al_draw_text(font, al_map_rgb(255, 255, 255), player.pos.x, player.pos.y - 85, ALLEGRO_ALIGN_CENTRE, effectType == 1 ? "GREEN!" : effectType == 2 ? "GOOD!" : effectType == 4 ? "NO TARGET" : "MISS!");
                if (strongCooldown > 0.0f) al_draw_textf(font, al_map_rgb(255, 255, 255), player.pos.x, player.pos.y + 75, ALLEGRO_ALIGN_CENTRE, "CD %.1f", strongCooldown);
            }

            // === 階段 2：重置攝影機，繪製固定在螢幕上的 HUD、升級選單與 GameUI 畫面 ===
            al_identity_transform(&transform);
            al_scale_transform(&transform, view[0], view[0]);
            al_translate_transform(&transform, view[1], view[2]);
            al_use_transform(&transform);

            if (ui.screen == Screen::PLAYING || ui.screen == Screen::PAUSED) {
                char hud[160];
                GamePhase phase = spawner.getPhase();
                if (phase == GamePhase::SURVIVAL) {
                    int sec = static_cast<int>(spawner.getElapsedTime());
                    std::snprintf(hud, sizeof(hud), "TIME: %02d:%02d / 02:30   HP: %.0f/%.0f   LV: %d (%d/%d)   KILLS: %d   GOLD: %d   [ESC: Pause]",
                                  sec / 60, sec % 60, playerHp, playerMaxHp, level, exp, expToNext, spawner.getKillCount(), ui.gold);
                } else {
                    std::snprintf(hud, sizeof(hud), "%s TIME LEFT: %.1fs   HP: %.0f/%.0f   LV: %d   KILLS: %d",
                                  spawner.isArenaShrinking() ? "BOSS ENRAGED!" : "BOSS FIGHT!",
                                  spawner.getBossRemainingTime(), playerHp, playerMaxHp, level, spawner.getKillCount());
                }

                al_draw_filled_rectangle(0, 0, SCREEN_W, 32, al_map_rgba(10, 12, 18, 210));
                al_draw_text(font, al_map_rgb(255, 255, 255), 14, 11, 0, hud);

                upgrades::drawBuild(font,build,weapons.readyCombo(),weapons.perfectCount());
                if (ui.screen == Screen::PLAYING && pendingUpgrades > 0)
                    upgrades::drawCards(font,build,offerLevel(),pendingUpgrades,mouseX,mouseY);
            }

            bool fullscreen = (al_get_display_flags(display) & ALLEGRO_FULLSCREEN_WINDOW) != 0;
            ui.draw(font, spawner.getKillCount(), level, fullscreen);

            al_flip_display();
        }
    }
    music.shutdown();
    spriteAssets.clear();
    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);
    return 0;
}
