#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include "CombatInterface.h"
#include "WaveSpawner.h"

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const float SCREEN_W = 1024.0f;
    const float SCREEN_H = 720.0f;
    const float FPS = 60.0f;

    if (!al_init()) return -1;
    al_init_primitives_addon();
    al_init_font_addon();
    al_install_keyboard();

    ALLEGRO_DISPLAY* display = al_create_display(static_cast<int>(SCREEN_W), static_cast<int>(SCREEN_H));
    ALLEGRO_EVENT_QUEUE* queue = al_create_event_queue();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / FPS);
    ALLEGRO_FONT* font = al_create_builtin_font();

    al_set_window_title(display, "LOCK IN! - Prototype Test");
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());

    // --- 模擬玩家數值（之後可替換為隊友寫的 Player 類別） ---
    PlayerSnapshot player;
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

    WaveSpawner spawner(SCREEN_W, SCREEN_H);

    auto resetGame = [&]() {
        player.pos = { SCREEN_W * 0.5f, SCREEN_H * 0.5f };
        player.radius = 18.0f;
        player.isAlive = true;
        playerHp = playerMaxHp = 100.0f;
        level = 1;
        exp = 0;
        expToNext = 50;
        attackCooldown = 0.55f;
        attackDamage = 18.0f;
        attackTimer = 0.0f;
        showLaser = false;
        spawner.reset();
    };
    resetGame();

    bool keys[ALLEGRO_KEY_MAX] = { false };
    bool running = true;
    bool redraw = true;

    al_start_timer(timer);

    while (running) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            running = false;
        } else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            keys[ev.keyboard.keycode] = true;
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) running = false;
            if (ev.keyboard.keycode == ALLEGRO_KEY_R) resetGame();
            // 測試快捷鍵：按 B 直接跳到 4:58 測試 Boss 戰
            if (ev.keyboard.keycode == ALLEGRO_KEY_B && spawner.getPhase() == GamePhase::SURVIVAL) {
                float skip = 298.0f - spawner.getElapsedTime();
                if (skip > 0.0f) spawner.update(skip, player);
            }
        } else if (ev.type == ALLEGRO_EVENT_KEY_UP) {
            keys[ev.keyboard.keycode] = false;
        } else if (ev.type == ALLEGRO_EVENT_TIMER) {
            float dt = 1.0f / FPS;
            GamePhase phase = spawner.getPhase();

            if (phase == GamePhase::SURVIVAL || phase == GamePhase::BOSS_FIGHT) {
                // 1. 玩家移動（WASD / 方向鍵）
                float moveX = 0.0f, moveY = 0.0f;
                if (keys[ALLEGRO_KEY_W] || keys[ALLEGRO_KEY_UP])    moveY -= 1.0f;
                if (keys[ALLEGRO_KEY_S] || keys[ALLEGRO_KEY_DOWN])  moveY += 1.0f;
                if (keys[ALLEGRO_KEY_A] || keys[ALLEGRO_KEY_LEFT])  moveX -= 1.0f;
                if (keys[ALLEGRO_KEY_D] || keys[ALLEGRO_KEY_RIGHT]) moveX += 1.0f;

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
                auto combat = spawner.update(dt, player);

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
                        // 升級自動強化（之後可接隊友的升級三選一 UI）
                        attackDamage += 5.0f;
                        attackCooldown = std::max(0.15f, attackCooldown * 0.90f);
                        playerHp = std::min(playerMaxHp, playerHp + 15.0f);
                    }
                }
            }

            redraw = true;
        }

        if (redraw && al_is_event_queue_empty(queue)) {
            redraw = false;
            al_clear_to_color(al_map_rgb(22, 26, 36));

            // 畫出攻擊射程參考圈
            al_draw_circle(player.pos.x, player.pos.y, attackRange, al_map_rgba(60, 80, 110, 80), 1.0f);

            // 畫出掉落物與怪物
            spawner.draw();

            // 畫出玩家（青綠色圓球）
            if (player.isAlive) {
                al_draw_filled_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(70, 220, 160));
                al_draw_circle(player.pos.x, player.pos.y, player.radius, al_map_rgb(255, 255, 255), 2.0f);
            }

            // 畫出自動射擊光束
            if (showLaser) {
                al_draw_line(laserStart.x, laserStart.y, laserEnd.x, laserEnd.y, al_map_rgb(130, 240, 255), 3.0f);
            }

            // --- 頂部 HUD 資訊列 ---
            char hud[160];
            GamePhase phase = spawner.getPhase();
            if (phase == GamePhase::SURVIVAL) {
                int sec = static_cast<int>(spawner.getElapsedTime());
                std::snprintf(hud, sizeof(hud), "TIME: %02d:%02d / 05:00   HP: %.0f/%.0f   LV: %d (%d/%d)   KILLS: %d   [B: Boss Test]",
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

            al_flip_display();
        }
    }

    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);
    return 0;
}