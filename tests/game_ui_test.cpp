#include "../GameUI.h"
#include <allegro5/allegro_primitives.h>
#include <cassert>

int main() {
    assert(al_init());
    assert(al_init_primitives_addon());
    al_init_font_addon();
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    ALLEGRO_BITMAP* canvas = al_create_bitmap(1024, 720);
    ALLEGRO_FONT* font = al_create_builtin_font();
    assert(canvas && font);
    al_set_target_bitmap(canvas);

    GameUI ui;
    assert(ui.screen == Screen::MENU && ui.optionCount() == 5);
    assert(ui.click(500, 280) == UiAction::START);
    ui.gold = 100;
    ui.setScreen(Screen::UPGRADES);
    ui.click(500, 270);
    assert(ui.metaHpLv == 1 && ui.gold == 50 && ui.getBonusMaxHp() == 20.0f);
    ui.setScreen(Screen::PAUSED);
    assert(ui.key(ALLEGRO_KEY_ENTER) == UiAction::RESUME);
    assert(ui.click(500, 330) == UiAction::RESTART);
    assert(ui.click(500, 385) == UiAction::MENU);
    ui.setScreen(Screen::SETTINGS);
    assert(ui.click(500, 330) == UiAction::COLLIDERS);
    assert(ui.click(500, 280) == UiAction::FULLSCREEN);
    ui.setScreen(Screen::PLAYING);
    std::vector<Enemy> enemies;
    enemies.emplace_back(EnemyType::NORMAL, Vec2{20, 20});
    for (int i=0; i<60; ++i) ui.capture(0.1f, {0, 0}, enemies);
    ui.perfectHits = 4;
    for (auto screen : {Screen::MENU, Screen::SETTINGS, Screen::CREDITS, Screen::PAUSED, Screen::VICTORY, Screen::DEFEAT}) {
        ui.setScreen(screen);
        ui.update(0.1f);
        ui.draw(font, 10, 3, false);
    }
    ui.resetRun();
    assert(ui.perfectHits == 0 && ui.survivalTime == 0.0f);
    al_destroy_font(font);
    al_destroy_bitmap(canvas);
}
