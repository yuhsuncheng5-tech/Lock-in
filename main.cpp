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

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const float SCREEN_W = 1024.0f;
    const float SCREEN_H = 720.0f;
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

    al_set_new_display_flags(ALLEGRO_RESIZABLE);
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

    al_set_window_title(display, "LOCK IN! - Prototype Test");
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_mouse_event_source());

    // --- 模擬玩家數值（之後可替換為隊友寫的 Player 類別） ---
    PlayerSnapshot player;
    float playerAnimationTime = 0.0f;
    bool playerFaceLeft = false;
    bool playerMoving = false;
    float playerHp = 100.0f;
    float playerMaxHp = 100.0f;
    float playerSpeed = 230.0f;
    int level = 1;
    int exp = 0;
    int expToNext = 50;

    // 武器數值（自動射擊）
    float attackCooldown = 0.55f;
    float attackTimer = 0.0f;
    float attackRange = 280.0f;
    float attackDamage = 18.0f;

    // 射擊視覺殘影
    bool showLaser = false;
    Vec2 laserStart, laserEnd;
    float laserVisualTimer = 0.0f;

    // The timing ring shrinks from 130 to 25 pixels in one second.
    constexpr float ringOuter = 130.0f, ringInner = 25.0f, ringTarget = 60.0f, ringPeriod = 1.0f;
    constexpr float strongCooldownDuration = 1.0f;
    float ringTime = 0.0f, strongCooldown = 0.0f, missTimer = 0.0f;
    float effectTimer = 0.0f, magnetRadius = 110.0f;
    int effectType = 0, greenLevel = 0, pendingUpgrades = 0;

    WaveSpawner spawner(SCREEN_W, SCREEN_H);

    auto resetGame = [&]() {
        player.pos = { SCREEN_W * 0.5f, SCREEN_H * 0.5f };
        playerAnimationTime = 0.0f; playerMoving = false; playerFaceLeft = false;
        player.radius = 18.0f;
        player.isAlive = true;
        playerHp = playerMaxHp = 100.0f;
        level = 1;
        exp = 0;
        expToNext = 30;
        attackCooldown = 0.55f;
        attackDamage = 18.0f;
        attackTimer = 0.0f;
        showLaser = false;
        laserVisualTimer = 0.0f;
        playerSpeed = 230.0f;
        magnetRadius = 110.0f;
        ringTime = 0.0f; strongCooldown = missTimer = effectTimer = 0.0f;
        greenLevel = pendingUpgrades = effectType = 0;
        spawner.reset();
    };
    resetGame();

    bool keys[ALLEGRO_KEY_MAX] = { false };
    bool running = true;
    bool redraw = true;

    // Map the fixed game world to the current window without stretching it.
    auto viewport = [&]() {
        float width = static_cast<float>(al_get_display_width(display));
        float height = static_cast<float>(al_get_display_height(display));
        float scale = std::min(width / SCREEN_W, height / SCREEN_H);
        return std::array<float, 3>{scale, (width - SCREEN_W * scale) * 0.5f,
                                   (height - SCREEN_H * scale) * 0.5f};
    };

    auto chooseUpgrade = [&](int choice) {
        if (pendingUpgrades <= 0) return;
        if (choice == 0) {
            if (greenLevel >= 3) return;
            ++greenLevel;
        } else if (choice == 1) playerSpeed *= 1.15f;
        else if (choice == 2) magnetRadius *= 1.40f;
        else return;
        --pendingUpgrades;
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
        } else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            bool wasDown = keys[ev.keyboard.keycode];
            keys[ev.keyboard.keycode] = true;
            if (!wasDown && (ev.keyboard.keycode == ALLEGRO_KEY_F11 ||
                (ev.keyboard.keycode == ALLEGRO_KEY_ENTER &&
                 (ev.keyboard.modifiers & ALLEGRO_KEYMOD_ALT)))) {
                bool fullscreen = (al_get_display_flags(display) & ALLEGRO_FULLSCREEN_WINDOW) != 0;
                if (!al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, !fullscreen))
                    std::fprintf(stderr, "Could not toggle fullscreen.\n");
                redraw = true;
            }
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) running = false;
            if (ev.keyboard.keycode == ALLEGRO_KEY_R) {
                resetGame();
                std::fill(std::begin(keys), std::end(keys), false);
                keys[ALLEGRO_KEY_R] = true;
            }
            if (!wasDown && pendingUpgrades > 0) {
                if (ev.keyboard.keycode >= ALLEGRO_KEY_1 && ev.keyboard.keycode <= ALLEGRO_KEY_3)
                    chooseUpgrade(ev.keyboard.keycode - ALLEGRO_KEY_1);
            } else if (!wasDown && ev.keyboard.keycode == ALLEGRO_KEY_SPACE && strongCooldown <= 0.0f && missTimer <= 0.0f &&
                       (spawner.getPhase() == GamePhase::SURVIVAL || spawner.getPhase() == GamePhase::BOSS_FIGHT)) {
                float ringRadius = ringOuter - (ringOuter - ringInner) * ringTime / ringPeriod;
                float greenTolerance = 6.0f * (1.0f + greenLevel * 0.1f);
                float ringError = std::abs(ringRadius - ringTarget);
                if (ringError <= greenTolerance) {
                    spawner.damageEnemiesInCircle(player.pos, 150.0f, 80.0f);
                    effectType = 1; effectTimer = 0.35f; strongCooldown = strongCooldownDuration;
                    ringTime = 0.0f;
                } else if (ringError <= 22.0f) {
                    if (spawner.fireYellowProjectile(player.pos)) {
                        effectType = 2; effectTimer = 0.35f; strongCooldown = strongCooldownDuration;
                        ringTime = 0.0f;
                    } else {
                        effectType = 4; effectTimer = 0.5f;
                    }
                } else {
                    missTimer = 0.5f; effectType = 3; effectTimer = 0.5f;
                }
            }
            // 測試快捷鍵：按 B 立即開始 Boss 戰，保留現有敵人。
            if (ev.keyboard.keycode == ALLEGRO_KEY_B && pendingUpgrades == 0 && spawner.getPhase() == GamePhase::SURVIVAL) {
                spawner.startBossFight(player);
            }
        } else if (ev.type == ALLEGRO_EVENT_KEY_UP) {
            keys[ev.keyboard.keycode] = false;
        } else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1 && pendingUpgrades > 0) {
            auto view = viewport();
            if (view[0] > 0) {
                float x = (ev.mouse.x - view[1]) / view[0];
                float y = (ev.mouse.y - view[2]) / view[0];
                if (y >= 280 && y <= 420 && x >= 125 && x < 905) {
                    int choice = static_cast<int>((x - 125) / 260);
                    if (x - (125 + choice * 260) < 240) chooseUpgrade(choice);
                }
            }
        } else if (ev.type == ALLEGRO_EVENT_TIMER) {
            float dt = 1.0f / FPS;
            GamePhase phase = spawner.getPhase();

            if (pendingUpgrades == 0 && (phase == GamePhase::SURVIVAL || phase == GamePhase::BOSS_FIGHT)) {
                bool coolingDown = strongCooldown > 0.0f;
                strongCooldown = std::max(0.0f, strongCooldown - dt);
                effectTimer = std::max(0.0f, effectTimer - dt);
                if (missTimer > 0.0f) missTimer = std::max(0.0f, missTimer - dt);
                else if (!coolingDown) {
                    ringTime = std::fmod(ringTime + dt, ringPeriod);
                }
                // 1. 玩家移動（WASD / 方向鍵）
                float moveX = 0.0f, moveY = 0.0f;
                if (keys[ALLEGRO_KEY_W] || keys[ALLEGRO_KEY_UP])    moveY -= 1.0f;
                if (keys[ALLEGRO_KEY_S] || keys[ALLEGRO_KEY_DOWN])  moveY += 1.0f;
                if (keys[ALLEGRO_KEY_A] || keys[ALLEGRO_KEY_LEFT])  moveX -= 1.0f;
                if (keys[ALLEGRO_KEY_D] || keys[ALLEGRO_KEY_RIGHT]) moveX += 1.0f;

                playerMoving = moveX != 0.0f || moveY != 0.0f;
                playerAnimationTime += dt;
                if (moveX != 0.0f) playerFaceLeft = moveX < 0.0f;
                if (moveX != 0.0f || moveY != 0.0f) {
                    float len = std::sqrt(moveX * moveX + moveY * moveY);
                    player.pos.x += (moveX / len) * playerSpeed * dt;
                    player.pos.y += (moveY / len) * playerSpeed * dt;
                    player.pos.x = std::clamp(player.pos.x, player.radius, SCREEN_W - player.radius);
                    player.pos.y = std::clamp(player.pos.y, player.radius, SCREEN_H - player.radius);
                }

                // 2. 自動攻擊最近敵人
                attackTimer -= dt;
                if (attackTimer <= 0.0f) {
                    Vec2 hitPos;
                    if (spawner.damageClosestEnemy(player.pos, attackRange, attackDamage, &hitPos)) {
                        attackTimer = attackCooldown;
                        showLaser = true;
                        laserStart = player.pos;
                        laserEnd = hitPos;
                        laserVisualTimer = 0.08f;
                    }
                }
                if (laserVisualTimer > 0.0f) {
                    laserVisualTimer -= dt;
                    if (laserVisualTimer <= 0.0f) showLaser = false;
                }

                // 3. 更新波次、怪物與掉落物
                auto combat = spawner.update(dt, player, magnetRadius);

                if (combat.damageToPlayer > 0.0f) {
                    playerHp -= combat.damageToPlayer;
                    if (playerHp <= 0.0f) {
                        playerHp = 0.0f;
                        player.isAlive = false;
                        spawner.notifyPlayerDied();
                    }
                }

                if (combat.healGained > 0) {
                    playerHp = std::min(playerMaxHp, playerHp + static_cast<float>(combat.healGained));
                }

                if (combat.expGained > 0) {
                    exp += combat.expGained;
                    while (exp >= expToNext) {
                        exp -= expToNext;
                        level++;
                        expToNext = static_cast<int>(expToNext * 1.35f);
                        ++pendingUpgrades;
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
            al_clear_to_color(al_map_rgb(0, 0, 0));
            auto view = viewport();
            al_scale_transform(&transform, view[0], view[0]);
            al_translate_transform(&transform, view[1], view[2]);
            al_use_transform(&transform);
            al_draw_filled_rectangle(0, 0, SCREEN_W, SCREEN_H, al_map_rgb(22, 26, 36));

            // 畫出攻擊射程參考圈
            al_draw_circle(player.pos.x, player.pos.y, attackRange, al_map_rgba(60, 80, 110, 80), 1.0f);

            // 畫出掉落物與怪物
            spawner.draw();

            // 畫出玩家（青綠色圓球）
            if (player.isAlive) {
                al_draw_circle(player.pos.x, player.pos.y, player.radius + 5.0f, al_map_rgb(70, 220, 160), 2.0f);
                if (!spriteAssets.drawHero(playerAnimationTime, player.pos.x, player.pos.y, 64.0f, playerMoving, playerFaceLeft)) {
                    al_draw_filled_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(70, 220, 160));
                    al_draw_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(255, 255, 255), 2.0f);
                }
            }

            // 畫出自動射擊光束
            if (showLaser) {
                al_draw_line(laserStart.x, laserStart.y, laserEnd.x, laserEnd.y, al_map_rgb(130, 240, 255), 3.0f);
            }

            if (effectTimer > 0.0f && effectType == 1)
                al_draw_circle(player.pos.x, player.pos.y, 150.0f * (1.0f - effectTimer / 0.35f), al_map_rgb(70, 255, 130), 5.0f);

            // The band shows the perfect timing tolerance, including upgrades.
            float tolerance = 6.0f * (1.0f + greenLevel * 0.1f);
            float ringRadius = ringOuter - (ringOuter - ringInner) * ringTime / ringPeriod;
            al_draw_circle(player.pos.x, player.pos.y, ringTarget, al_map_rgb(40, 100, 75), tolerance * 2.0f);
            al_draw_circle(player.pos.x, player.pos.y, ringTarget, al_map_rgb(60, 195, 240), 2.0f);
            if (strongCooldown <= 0.0f) {
                ALLEGRO_COLOR ringColor = missTimer > 0.0f ? al_map_rgb(240, 70, 70) : al_map_rgb(255, 215, 50);
                al_draw_circle(player.pos.x, player.pos.y, ringRadius, ringColor, 3.0f);
            }
            if (effectTimer > 0.0f) al_draw_text(font, al_map_rgb(255, 255, 255), player.pos.x, player.pos.y - 85, ALLEGRO_ALIGN_CENTRE, effectType == 1 ? "GREEN!" : effectType == 2 ? "GOOD!" : effectType == 4 ? "NO TARGET" : "MISS!");
            if (strongCooldown > 0.0f) al_draw_textf(font, al_map_rgb(255, 255, 255), player.pos.x, player.pos.y + 75, ALLEGRO_ALIGN_CENTRE, "CD %.1f", strongCooldown);

            // --- 頂部 HUD 資訊列 ---
            char hud[160];
            GamePhase phase = spawner.getPhase();
            if (phase == GamePhase::SURVIVAL) {
                int sec = static_cast<int>(spawner.getElapsedTime());
                std::snprintf(hud, sizeof(hud), "TIME: %02d:%02d / 02:30   HP: %.0f/%.0f   LV: %d (%d/%d)   KILLS: %d   [B: Boss Test]",
                              sec / 60, sec % 60, playerHp, playerMaxHp, level, exp, expToNext, spawner.getKillCount());
            } else if (phase == GamePhase::BOSS_FIGHT) {
                std::snprintf(hud, sizeof(hud), "BOSS FIGHT! TIME LEFT: %.1fs   HP: %.0f/%.0f   LV: %d   KILLS: %d",
                              spawner.getBossRemainingTime(), playerHp, playerMaxHp, level, spawner.getKillCount());
            } else if (phase == GamePhase::VICTORY) {
                std::snprintf(hud, sizeof(hud), "VICTORY! Boss Defeated! Total Kills: %d   (Press R to Restart)", spawner.getKillCount());
            } else {
                std::snprintf(hud, sizeof(hud), "GAME OVER! Total Kills: %d   (Press R to Restart)", spawner.getKillCount());
            }

            al_draw_filled_rectangle(0, 0, SCREEN_W, 32, al_map_rgba(10, 12, 18, 210));
            al_draw_text(font, al_map_rgb(255, 255, 255), 14, 11, 0, hud);

            if (pendingUpgrades > 0) {
                al_draw_filled_rectangle(0, 0, SCREEN_W, SCREEN_H, al_map_rgba(0, 0, 0, 190));
                al_draw_textf(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 230, ALLEGRO_ALIGN_CENTRE, "LEVEL UP! Choose 1-3 or click (%d remaining)", pendingUpgrades);
                const char* names[] = {greenLevel >= 3 ? "GREEN ZONE: MAX" : "WIDER GREEN +10%", "MOVE SPEED +15%", "MAGNET RANGE +40%"};
                for (int i = 0; i < 3; ++i) {
                    float x = 125.0f + i * 260.0f;
                    al_draw_filled_rectangle(x, 280, x + 240, 420, al_map_rgb(45, 65, 90));
                    al_draw_rectangle(x, 280, x + 240, 420, al_map_rgb(180, 220, 255), 2);
                    al_draw_textf(font, al_map_rgb(255, 255, 255), x + 120, 310, ALLEGRO_ALIGN_CENTRE, "%d", i + 1);
                    al_draw_text(font, al_map_rgb(255, 255, 255), x + 120, 350, ALLEGRO_ALIGN_CENTRE, names[i]);
                }
            }

            al_flip_display();
        }
    }

    spriteAssets.clear();
    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);
    return 0;
}
