#include "GameUI.h"
#include "SpriteAssets.h"
#include "Player.h"
#include "TimingRing.h"
#include <allegro5/allegro_primitives.h>
#include <cassert>

int main() {
    assert(al_init());
    assert(al_init_primitives_addon());
    al_init_font_addon();
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    ALLEGRO_BITMAP *canvas = al_create_bitmap(1024, 720);
    ALLEGRO_FONT *font = al_create_builtin_font();
    assert(canvas && font);
    al_set_target_bitmap(canvas);

    GameUI ui;
    assert(ui.screen == Screen::MENU && ui.optionCount() == 5);
    assert(ui.click(500, 280) == UiAction::START);
    ui.save.gold = 100;
    ui.setScreen(Screen::UPGRADES);
    ui.click(500, 270);
    assert(ui.save.metaHpLv == 1 && ui.save.gold == 50 && ui.save.getBonusMaxHp() == 20.0f);
    ui.setScreen(Screen::PAUSED);
    assert(ui.key(ALLEGRO_KEY_ENTER) == UiAction::RESUME);
    assert(ui.click(500, 330) == UiAction::RESTART);
    assert(ui.click(500, 385) == UiAction::MENU);
    ui.setScreen(Screen::SETTINGS);
    assert(ui.click(500, 330) == UiAction::COLLIDERS);
    assert(ui.click(500, 280) == UiAction::FULLSCREEN);
    ui.setScreen(Screen::PLAYING);
    EnemyList enemies;
    // The game must still draw even when external images could not be loaded.
    SpriteAssets noImages;
    Player player;
    player.reset({300, 300}, ui.save);
    player.draw(noImages, false);
    TimingRing ring;
    ring.draw(player.snapshot().pos, 6, font);
    for (auto type :
         {EnemyType::NORMAL, EnemyType::CHARGER, EnemyType::RANGED, EnemyType::TANK, EnemyType::BOSS}) {
        enemies.push_back(makeEnemy(type, {200, 200}));
        enemies.back()->update(1.f / 60, player.snapshot());
        enemies.back()->draw(noImages);
    }
    for (int i = 0; i < 60; ++i)
        ui.capture(0.1f, {0, 0}, enemies);
    ui.perfectHits = 4;
    for (auto screen :
         {Screen::MENU, Screen::SETTINGS, Screen::CREDITS, Screen::PAUSED, Screen::VICTORY, Screen::DEFEAT}) {
        ui.setScreen(screen);
        ui.update(0.1f);
        ui.draw(font, 10, 3, false);
    }
    ui.resetRun();
    assert(ui.perfectHits == 0 && ui.survivalTime == 0.0f);
    ui.grantRunGold(10, true);
    ui.grantRunGold(10, true);
    SaveData reloaded;
    assert(reloaded.gold == 180 && reloaded.metaHpLv == 1);
    al_destroy_font(font);
    al_destroy_bitmap(canvas);
}
