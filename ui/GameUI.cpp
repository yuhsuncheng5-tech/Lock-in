#include "GameUI.h"
GameUI::GameUI() {

    for (int i = 0; i < 35; ++i) {
        float x = 80.0f + (i % 7) * 140.0f;
        float y = 55.0f + (i / 7) * 135.0f;
        particles.push_back({x, y, x, y});
    }
}

void GameUI::resetRun() {
    perfectHits = 0;
    survivalTime = 0;
    bossTimeout = false;
    lastRunGold = 0;
    runRewardGranted = false;
    replay.clear();
    sampleTimer = 0;
}

void GameUI::grantRunGold(int kills, bool victory) {
    if (runRewardGranted) return;
    runRewardGranted = true;
    lastRunGold = kills * 3 + static_cast<int>(survivalTime * 0.5f) + perfectHits * 2 + (victory ? 100 : 0);
    save.gold += lastRunGold;
    save.saveMeta();
}

int GameUI::optionCount() const {
    switch (screen) {
    case Screen::MENU:
        return 5;
    case Screen::UPGRADES:
        return 4;
    case Screen::SETTINGS:
        return 3;
    case Screen::CREDITS:
        return 1;
    case Screen::PAUSED:
        return 3;
    case Screen::VICTORY:
    case Screen::DEFEAT:
        return 3;
    default:
        return 0;
    }
}

UiAction GameUI::activate(int index) {
    if (index < 0 || index >= optionCount()) return UiAction::NONE;
    if (screen == Screen::MENU) {
        if (index == 0) return UiAction::START;
        if (index == 1) {
            setScreen(Screen::UPGRADES);
            return UiAction::NONE;
        }
        if (index == 2) {
            setScreen(Screen::SETTINGS);
            return UiAction::NONE;
        }
        if (index == 3) {
            setScreen(Screen::CREDITS);
            return UiAction::NONE;
        }
        return UiAction::EXIT;
    }
    if (screen == Screen::UPGRADES) {
        if (index == 3)
            setScreen(Screen::MENU);
        else
            save.purchase(index);
        return UiAction::NONE;
    }
    if (screen == Screen::SETTINGS) {
        if (index == 0) return UiAction::FULLSCREEN;
        if (index == 1) return UiAction::COLLIDERS;
        setScreen(Screen::MENU);
        return UiAction::NONE;
    }
    if (screen == Screen::CREDITS) {
        setScreen(Screen::MENU);
        return UiAction::NONE;
    }
    if (screen == Screen::PAUSED)
        return index == 0 ? UiAction::RESUME : index == 1 ? UiAction::RESTART : UiAction::MENU;
    // VICTORY / DEFEAT
    if (index == 0) return UiAction::RESTART;
    if (index == 1) {
        setScreen(Screen::UPGRADES);
        return UiAction::NONE;
    }
    return UiAction::MENU;
}

UiAction GameUI::key(int keycode) {
    int count = optionCount();
    if (!count) return UiAction::NONE;
    if (keycode == ALLEGRO_KEY_UP || keycode == ALLEGRO_KEY_W) selected = (selected + count - 1) % count;
    if (keycode == ALLEGRO_KEY_DOWN || keycode == ALLEGRO_KEY_S) selected = (selected + 1) % count;
    if (keycode == ALLEGRO_KEY_ENTER || keycode == ALLEGRO_KEY_PAD_ENTER) return activate(selected);
    return UiAction::NONE;
}

UiAction GameUI::click(float x, float y) {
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

void GameUI::update(float dt) {
    elapsed += dt;
    ripple = std::max(0.0f, ripple - dt);
    if (screen == Screen::PAUSED) {
        slimeX += slimeVelocity * dt;
        if (slimeX < 70) {
            slimeX = 70;
            slimeVelocity = 75;
        }
        if (slimeX > 954) {
            slimeX = 954;
            slimeVelocity = -75;
        }
        slimeVelocity += ((slimeVelocity < 0 ? -75.0f : 75.0f) - slimeVelocity) * std::min(1.0f, dt * 2.0f);
        slimeY = 610.0f + 18.0f * std::sin(elapsed * 2.0f);
    }
    if (screen == Screen::MENU || screen == Screen::UPGRADES)
        for (auto &p : particles) {
            float dx = p.x - mouseX, dy = p.y - mouseY;
            float d = std::sqrt(dx * dx + dy * dy);
            float force = d > 0.01f && d < 110.0f ? (110.0f - d) * 4.0f / d : 0.0f;
            p.x += ((p.homeX - p.x) * 2.0f + dx * force) * dt;
            p.y += ((p.homeY - p.y) * 2.0f + dy * force) * dt;
        }
}

void GameUI::capture(float dt, Vec2 player, const EnemyList &enemies) {
    survivalTime += dt;
    sampleTimer += dt;
    if (sampleTimer < 0.1f) return;
    sampleTimer -= 0.1f;
    ReplayFrame frame;
    frame.player = player;
    for (const auto &e : enemies) {
        if (!e->isAlive()) continue;
        float dx = e->getPos().x - player.x, dy = e->getPos().y - player.y;
        if (dx * dx + dy * dy < 400.0f * 400.0f) frame.enemies.push_back(e->getPos());
        if (frame.enemies.size() == 32) break;
    }
    replay.push_back(std::move(frame));
    if (replay.size() > 50) replay.erase(replay.begin());
}

void GameUI::draw(ALLEGRO_FONT *font, int kills, int level, bool fullscreen) const {
    if (screen == Screen::PLAYING) return;
    al_draw_filled_rectangle(0, 0, 1024, 720, al_map_rgba(8, 12, 24, 235));
    if (screen == Screen::MENU) {
        for (const auto &p : particles)
            al_draw_filled_circle(p.x, p.y, 3, al_map_rgb(60, 165, 170));
        title(font, "LOCK IN!", "SURVIVE THE RHYTHM");
        al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 175, ALLEGRO_ALIGN_CENTRE, "GOLD: %d", save.gold);
    } else if (screen == Screen::UPGRADES) {
        for (const auto &p : particles)
            al_draw_filled_circle(p.x, p.y, 3, al_map_rgb(60, 165, 170));
        title(font, "UPGRADES", "PERMANENT STAT ENHANCEMENTS");
        al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 180, ALLEGRO_ALIGN_CENTRE, "AVAILABLE GOLD: %d",
                      save.gold);
    } else if (screen == Screen::SETTINGS) {
        title(font, "SETTINGS", "PREFERENCES ARE SAVED LOCALLY");
    } else if (screen == Screen::CREDITS) {
        title(font, "CREDITS", "PROGRAMMING II FINAL PROJECT");
        al_draw_text(font, al_map_rgb(210, 225, 240), 512, 195, ALLEGRO_ALIGN_CENTRE,
                     "TEAM: 114062172 / 114062371");
        al_draw_text(font, al_map_rgb(210, 225, 240), 512, 215, ALLEGRO_ALIGN_CENTRE,
                     "ART: RGSDEV AND STEALTHIX (CC0)");
        al_draw_text(font, al_map_rgb(210, 225, 240), 512, 235, ALLEGRO_ALIGN_CENTRE,
                     "MUSIC: SINGULARITY BY VITALEZZZ (CC0)");
        al_draw_text(font, al_map_rgb(170, 190, 210), 512, 255, ALLEGRO_ALIGN_CENTRE,
                     "OPENGAMEART.ORG/CONTENT/SINGULARITY-0");
        al_draw_text(font, al_map_rgb(170, 190, 210), 512, 275, ALLEGRO_ALIGN_CENTRE,
                     "SEE ASSET_REFERENCES.MD FOR SOURCES");
    } else if (screen == Screen::PAUSED) {
        title(font, "PAUSED", "ESC TO RESUME");
        al_draw_filled_ellipse(slimeX, slimeY, 22, 14, al_map_rgb(65, 210, 140));
        al_draw_filled_circle(slimeX - 7, slimeY - 2, 2, al_map_rgb(255, 255, 255));
        al_draw_filled_circle(slimeX + 7, slimeY - 2, 2, al_map_rgb(255, 255, 255));
        if (ripple > 0)
            al_draw_circle(slimeX, slimeY, 20 + (0.6f - ripple) * 80, al_map_rgb(80, 200, 190), 2);
    } else {
        title(font, screen == Screen::VICTORY ? "VICTORY!" : "DEFEAT",
              screen == Screen::VICTORY ? "BOSS DEFEATED"
              : bossTimeout             ? "BOSS TIMER EXPIRED"
                                        : "PLAYER HP DEPLETED");
        al_draw_textf(font, al_map_rgb(225, 235, 245), 512, 195, ALLEGRO_ALIGN_CENTRE,
                      "TIME: %.1fs    KILLS: %d    LEVEL: %d    PERFECT: %d", survivalTime, kills, level,
                      perfectHits);
        al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 220, ALLEGRO_ALIGN_CENTRE,
                      "EARNED: +%d GOLD   (TOTAL: %d GOLD)", lastRunGold, save.gold);
        if (screen == Screen::VICTORY)
            drawStars();
        else
            drawReplay();
    }

    char buf0[64], buf1[64], buf2[64];
    const char *labels[5] = {};
    if (screen == Screen::MENU) {
        labels[0] = "START";
        labels[1] = "UPGRADES";
        labels[2] = "SETTINGS";
        labels[3] = "CREDITS";
        labels[4] = "QUIT GAME";
    } else if (screen == Screen::UPGRADES) {
        if (save.metaHpLv >= save.kMaxMetaLevel)
            std::snprintf(buf0, sizeof(buf0), "MAX HP +20 [LV 5/5 MAX]");
        else
            std::snprintf(buf0, sizeof(buf0), "MAX HP +20 [LV %d/5] - %d G", save.metaHpLv,
                          save.getUpgradeCost(save.metaHpLv));

        if (save.metaDmgLv >= save.kMaxMetaLevel)
            std::snprintf(buf1, sizeof(buf1), "BASE DMG +15%% [LV 5/5 MAX]");
        else
            std::snprintf(buf1, sizeof(buf1), "BASE DMG +15%% [LV %d/5] - %d G", save.metaDmgLv,
                          save.getUpgradeCost(save.metaDmgLv));

        if (save.metaSpdLv >= save.kMaxMetaLevel)
            std::snprintf(buf2, sizeof(buf2), "MOVE SPD +8%% [LV 5/5 MAX]");
        else
            std::snprintf(buf2, sizeof(buf2), "MOVE SPD +8%% [LV %d/5] - %d G", save.metaSpdLv,
                          save.getUpgradeCost(save.metaSpdLv));

        labels[0] = buf0;
        labels[1] = buf1;
        labels[2] = buf2;
        labels[3] = "BACK";
    } else if (screen == Screen::SETTINGS) {
        labels[0] = fullscreen ? "FULLSCREEN: ON" : "FULLSCREEN: OFF";
        labels[1] = save.showColliders ? "COLLIDERS: ON" : "COLLIDERS: OFF";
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
        bool hover =
            mouseX >= 512.0f - halfW && mouseX <= 512.0f + halfW && mouseY >= y && mouseY <= y + 42.0f;
        al_draw_filled_rounded_rectangle(512.0f - halfW, y, 512.0f + halfW, y + 42.0f, 5, 5,
                                         hover || selected == i ? al_map_rgb(50, 110, 125)
                                                                : al_map_rgb(32, 48, 66));
        al_draw_rounded_rectangle(512.0f - halfW, y, 512.0f + halfW, y + 42.0f, 5, 5,
                                  al_map_rgb(120, 210, 210), 1.5f);
        al_draw_text(font, al_map_rgb(255, 255, 255), 512, y + 17, ALLEGRO_ALIGN_CENTRE, labels[i]);
    }
    al_draw_text(font, al_map_rgb(160, 180, 195), 512, 690, ALLEGRO_ALIGN_CENTRE, "MOUSE OR UP/DOWN + ENTER");
}

float GameUI::buttonY(int i) const {
    float startY = 260.0f;
    if (screen == Screen::CREDITS)
        startY = 330.0f;
    else if (screen == Screen::VICTORY || screen == Screen::DEFEAT)
        startY = 495.0f;
    else if (screen == Screen::UPGRADES)
        startY = 250.0f;
    return startY + i * 54.0f;
}

void GameUI::title(ALLEGRO_FONT *font, const char *a, const char *b) const {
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

void GameUI::drawStars() const {
    int count = 5 + std::min(perfectHits, 35);
    for (int i = 0; i < count; ++i) {
        float x = 300.0f + static_cast<float>((i * 137 + 29) % 430);
        float y = 270.0f + static_cast<float>((i * 89 + 17) % 200);
        float dx = x - mouseX, dy = y - mouseY;
        if (dx * dx + dy * dy < 10000) al_draw_line(x, y, mouseX, mouseY, al_map_rgb(80, 155, 185), 1);
        al_draw_filled_circle(x, y, 2 + (i % 3), al_map_rgb(150, 240, 230));
    }
}

void GameUI::drawReplay() const {
    al_draw_rectangle(290, 250, 734, 465, al_map_rgb(90, 140, 155), 1);
    if (replay.empty()) return;
    size_t index = static_cast<size_t>(elapsed * 10.0f) % replay.size();
    const auto &f = replay[index];
    al_draw_filled_circle(512, 360, 6, al_map_rgb(90, 240, 190));
    for (const auto &enemy : f.enemies) {
        float x = 512 + (enemy.x - f.player.x) * 0.25f;
        float y = 360 + (enemy.y - f.player.y) * 0.25f;
        if (x > 294 && x < 730 && y > 254 && y < 461) al_draw_filled_circle(x, y, 4, al_map_rgb(240, 95, 90));
    }
}
