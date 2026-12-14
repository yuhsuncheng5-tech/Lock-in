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
    assert(ui.screen == Screen::MENU && ui.optionCount() == 4);
    assert(ui.click(500, 310) == UiAction::START);
    ui.setScreen(Screen::PAUSED);
    assert(ui.key(ALLEGRO_KEY_ENTER) == UiAction::RESUME);
    assert(ui.click(500, 365) == UiAction::RESTART);
    assert(ui.click(500, 425) == UiAction::MENU);
    ui.setScreen(Screen::SETTINGS);
    assert(ui.click(500, 365) == UiAction::COLLIDERS);
    assert(ui.click(500, 310) == UiAction::FULLSCREEN);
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
