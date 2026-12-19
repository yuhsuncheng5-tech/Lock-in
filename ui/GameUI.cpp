// Menu animation, replay sampling and screen rendering.

#include "GameUI.h"
// Initialize the menu particles and show a warning for invalid saves.
GameUI::GameUI() {
    if (save.invalid) setScreen(Screen::INVALID);

    for (int i = 0; i < 35; ++i) {
        float x = 80.0f + (i % 7) * 140.0f;
        float y = 55.0f + (i / 7) * 135.0f;
        particles.push_back({x, y, x, y});
    }
}

// Clear stage counters and replay history.
void GameUI::resetRun() {
    perfectHits = 0;
    survivalTime = 0;
    bossTimeout = false;
    lastRunGold = 0;
    replay.clear();
    sampleTimer = 0;
}

// Advance screen time and animate the active page for dt seconds.
void GameUI::update(float dt) {
    elapsed += dt;
    if (screen == Screen::PAUSED) slime.update(dt);
    if (screen == Screen::MENU || screen == Screen::UPGRADES)
        for (auto &p : particles) {
            float dx = p.x - mouseX, dy = p.y - mouseY;
            float d = std::sqrt(dx * dx + dy * dy);
            float force = d > 0.01f && d < 110.0f ? (110.0f - d) * 4.0f / d : 0.0f;
            p.x += ((p.homeX - p.x) * 2.0f + dx * force) * dt;
            p.y += ((p.homeY - p.y) * 2.0f + dy * force) * dt;
        }
}

// Record nearby positions every tenth of a second and retain five seconds of replay.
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

// Render the current page using the supplied font, stats and sprites.
void GameUI::draw(ALLEGRO_FONT *font, int kills, int level, const SpriteAssets &sprites) const {
    if (screen == Screen::PLAYING) return;
    al_draw_filled_rectangle(0, 0, 1024, 720, al_map_rgba(8, 12, 24, 235));
    auto rows = buttons();
    if (screen == Screen::DIFFICULTY)
        drawDifficulty(font, rows);
    else if (screen == Screen::CAMP)
        title(font, "STAGE CLEAR", "CHECKPOINT  /  YOUR BUILD IS SAVED");
    else if (screen == Screen::REPLACE)
        title(font, "NEW RUN?", "STARTING STAGE 01 REPLACES YOUR RUN. GOLD AND UPGRADES STAY.");
    else if (screen == Screen::ABANDON)
        title(font, "ABANDON RUN?", "LOSE THIS RUN AND ITS CHECKPOINT. KEEP GOLD AND PERMANENT UPGRADES.");
    else if (screen == Screen::RESET)
        title(font, "RESET ALL?", "ERASE GOLD, UPGRADES, RECORDS AND YOUR RUN. THIS CANNOT BE UNDONE.");
    else if (screen == Screen::INVALID)
        title(font, "SAVE UNREADABLE", "CHECK LOCKIN_CAMPAIGN.CFG BEFORE RESETTING");
    else if (screen == Screen::SAVE_ERROR)
        title(font, "SAVE FAILED", "CHECK DISK SPACE AND PERMISSIONS BEFORE RETRYING");
    else if (screen == Screen::MENU) {
        for (const auto &p : particles)
            al_draw_filled_circle(p.x, p.y, 3, al_map_rgb(60, 165, 170));
        title(font, "LOCK IN!", "SURVIVE THE RHYTHM");
        al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 175, ALLEGRO_ALIGN_CENTRE, "GOLD: %d", save.gold);
    } else if (screen == Screen::UPGRADES) {
        for (const auto &p : particles)
            al_draw_filled_circle(p.x, p.y, 3, al_map_rgb(60, 165, 170));
        title(font, "UPGRADES", "PERMANENT STATS   /   SUPPLIES LAST ONE STAGE");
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
        slime.draw(sprites);
    } else {
        drawResult(font, kills, level);
    }

    if (screen == Screen::MENU || screen == Screen::CAMP || screen == Screen::UPGRADES) drawProgress(font);
    float halfW = halfWidth();

    for (int i = screen == Screen::DIFFICULTY ? 4 : 0; i < int(rows.size()); ++i) {
        float y = buttonY(i);
        bool hover =
            mouseX >= 512.0f - halfW && mouseX <= 512.0f + halfW && mouseY >= y && mouseY <= y + 42.0f;
        al_draw_filled_rounded_rectangle(
            512.0f - halfW, y, 512.0f + halfW, y + 42.0f, 5, 5,
            rows[i].enabled && (hover || selected == i) ? al_map_rgb(50, 110, 125) : al_map_rgb(32, 48, 66));
        al_draw_rounded_rectangle(512.0f - halfW, y, 512.0f + halfW, y + 42.0f, 5, 5,
                                  al_map_rgb(120, 210, 210), 1.5f);
        al_draw_text(font, rows[i].enabled ? al_map_rgb(255, 255, 255) : al_map_rgb(129, 145, 166), 512,
                     y + 17, ALLEGRO_ALIGN_CENTRE, rows[i].label.c_str());
    }
    al_draw_text(font, al_map_rgb(160, 180, 195), 512, 690, ALLEGRO_ALIGN_CENTRE, "MOUSE OR UP/DOWN + ENTER");
}

// Render the two supplied title strings using the screen animation.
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

// Draw the animated star effect for the result screen.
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

// Plot the recorded player and enemies on the defeat screen.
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

// Draw the outcome and player statistics for the finished stage.
void GameUI::drawResult(ALLEGRO_FONT *font, int kills, int level) const {
    auto info = al_map_rgb(186, 220, 238);
    const bool practice = screen == Screen::PRACTICE_WIN || screen == Screen::PRACTICE_LOSS;
    const bool won = screen != Screen::DEFEAT && screen != Screen::PRACTICE_LOSS;
    title(font,
          screen == Screen::COMPLETE ? "RUN COMPLETE"
          : won                      ? "VICTORY!"
                                     : "DEFEAT",
          practice                     ? "BOSS PRACTICE   /   NO GOLD OR PROGRESS"
          : screen == Screen::COMPLETE ? "ALL THREE STAGES CLEARED"
          : won                        ? "BOSS DEFEATED   /   CHECKPOINT SAVED"
          : bossTimeout                ? "BOSS TIMER EXPIRED"
                                       : "PLAYER HP DEPLETED");
    al_draw_textf(font, al_map_rgb(225, 235, 245), 512, 195, ALLEGRO_ALIGN_CENTRE,
                  "TIME: %.1fs    KILLS: %d    LEVEL: %d    PERFECT: %d", survivalTime, kills, level,
                  perfectHits);
    al_draw_textf(font, al_map_rgb(255, 215, 75), 512, 220, ALLEGRO_ALIGN_CENTRE,
                  "EARNED: +%d GOLD   (TOTAL: %d GOLD)", lastRunGold, save.gold);
    if (screen == Screen::COMPLETE)
        al_draw_textf(font, info, 512, 246, ALLEGRO_ALIGN_CENTRE,
                      "RUN TOTAL   %d KILLS    %d PERFECT    %d GOLD", summary.kills, summary.perfect,
                      summary.earned);
    if (won)
        drawStars();
    else
        drawReplay();
}

// Draw saved campaign progress with the supplied font.
void GameUI::drawProgress(ALLEGRO_FONT *font) const {
    auto info = al_map_rgb(186, 220, 238);
    if (save.hasRun()) {
        const auto &r = save.run;
        const auto &slots = r.build.equipped;
        al_draw_textf(font, info, 512, 205, ALLEGRO_ALIGN_CENTRE, "NEXT  0%d / 03    LV %d    HP %.0f / %d",
                      r.stage, r.level, r.hp, save.maxHealth());
        al_draw_textf(font, info, 512, 226, ALLEGRO_ALIGN_CENTRE, "%s   /   %s   /   %s",
                      upgrades::forms[slots[0]].name, upgrades::forms[slots[1]].name,
                      upgrades::forms[slots[2]].name);
    } else if (screen == Screen::MENU)
        al_draw_textf(font, info, 512, 210, ALLEGRO_ALIGN_CENTRE, "CLEARS %d    BEST RUN %d G", save.clears,
                      save.bestScore);
    if (screen == Screen::CAMP)
        al_draw_textf(font, info, 512, 255, ALLEGRO_ALIGN_CENTRE, "WALLET %d G    /    NEXT STAGE HEAL +25%%",
                      save.gold);
    if (save.recovered) al_draw_text(font, info, 512, 620, ALLEGRO_ALIGN_CENTRE, "RECOVERED FROM BACKUP");
}
