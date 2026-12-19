// Integration checks for campaign and screen transitions.

#include "GameUI.h"
#include "Game.h"
#include "SpriteAssets.h"
#include "Player.h"
#include "TimingRing.h"
#include <allegro5/allegro_primitives.h>
#include <cassert>
#include <filesystem>
#include <fstream>

// Exercise game state directly without interactive input.
struct GameFlowTest {
    // Check damage immunity and its reset between stages.
    static void invincibility() {
        Game game;
        game.startStage();
        game.spawner.startBossFight(game.hero.snapshot());
        game.spawner.displace(*game.spawner.getEnemies().back(), {0, 200});
        game.handleKeyDown(ALLEGRO_KEY_I, 0);
        game.handleKeyDown(ALLEGRO_KEY_I, 0); // Holding I must not toggle it twice.
        assert(game.invincible);
        for (int i = 0; i < 30; ++i) game.update(1.f / 60);
        assert(game.hero.health() == game.hero.maxHealth());
        ALLEGRO_EVENT release{};
        release.type = ALLEGRO_EVENT_KEY_UP;
        release.keyboard.keycode = ALLEGRO_KEY_I;
        game.handleEvent(release);
        game.handleKeyDown(ALLEGRO_KEY_I, 0);
        assert(!game.invincible);
        for (int i = 0; i < 60; ++i) game.update(1.f / 60);
        assert(game.hero.health() < game.hero.maxHealth());
        game.handleEvent(release);
        game.handleKeyDown(ALLEGRO_KEY_I, 0);
        game.startStage();
        assert(!game.invincible);
    }

    // Check stage progression, rewards and checkpoint handling.
    static void campaign() {
        Game game;
        auto &ui = game.ui;
        ui.save.resetAll();
        ui.activate(0);
        ui.key(ALLEGRO_KEY_RIGHT);
        assert(ui.difficulty.risk[0] == 2);
        game.handleUiAction(ui.activate(4));
        for (const Vec2 pos : {Vec2{100, 100}, Vec2{110, 100}, Vec2{120, 110}}) {
            game.updateDust(0.07f, pos, true);
            assert(game.dust.back().pos.x == pos.x && game.dust.back().pos.y == pos.y);
        }
        game.updateDust(0.4f, {}, false);
        assert(game.dust.empty());
        game.hero.gainExp(69);
        game.hero.chooseUpgrade(2);
        game.hero.chooseUpgrade(0);
        game.hero.takeDamage(70);
        game.spawner.startBossFight(game.hero.snapshot());
        game.spawner.dealDamage(*game.spawner.getEnemies().back(), 50000);
        game.update(1.f / 60);
        assert(ui.screen == Screen::VICTORY && ui.lastRunGold == 123);
        ui.activate(2);
        assert(ui.screen == Screen::MENU);
        Game restored;
        auto &camp = restored.ui;
        camp.activate(1);
        assert(camp.screen == Screen::CAMP && camp.save.run.stage == 2);
        assert(camp.save.run.history[0][0] == 2);
        camp.activate(1);
        camp.activate(3);
        camp.activate(3);
        assert(camp.save.gold == 63 && camp.save.run.hp == 55);
        camp.activate(0);
        assert(camp.save.gold == 13 && camp.save.run.hp == 75);
        camp.key(ALLEGRO_KEY_ESCAPE);
        assert(camp.screen == Screen::CAMP);
        for (int stage = 2; stage <= 3; ++stage) {
            camp.activate(0);
            assert(camp.screen == Screen::DIFFICULTY && camp.difficulty.stage == stage);
            restored.handleUiAction(camp.activate(4));
            const auto &player = restored.hero;
            assert(player.currentLevel() == 3 && player.experience() == 1);
            assert(player.health() == (stage == 2 ? 105 : 120));
            assert(player.loadout().rank[upgrades::Fire][0] == 1);
            assert(player.loadout().equipped[upgrades::Green] == upgrades::Fire);
            auto &world = restored.spawner;
            world.startBossFight(player.snapshot());
            auto &boss = *world.getEnemies().back();
            assert(std::abs(boss.getHp() - 3600 * camp.difficulty.bossHealth()) < 0.01f);
            world.dealDamage(boss, 50000);
            restored.update(1.f / 60);
        }
        assert(camp.screen == Screen::COMPLETE && camp.summary.kills == 3);
        SaveData done;
        assert(!done.hasRun() && done.clears == 1 && done.bestScore == 329);
        assert(done.gold == 219 && done.metaHpLv == 1);
        camp.activate(2);
        camp.activate(3);
        camp.activate(2);
        assert(camp.screen == Screen::RESET && camp.save.gold == 219);
        camp.activate(1);
        SaveData empty;
        assert(empty.gold == 0 && empty.clears == 0 && empty.metaHpLv == 0);
    }

    // Check menu transitions when leaving an active stage.
    static void leaveStage() {
        Game game;
        auto &ui = game.ui;
        ui.save.run.stage = 2;
        ui.save.gold = 27;
        ui.save.save();
        ui.activate(0);
        assert(ui.screen == Screen::REPLACE);
        ui.key(ALLEGRO_KEY_ESCAPE);
        assert(ui.save.hasRun());
        ui.activate(1);
        ui.activate(0);
        game.handleUiAction(ui.activate(4));
        game.handleKeyDown(ALLEGRO_KEY_B, 0);
        game.spawner.dealDamage(*game.spawner.getEnemies().back(), 50000);
        game.update(1.f / 60);
        assert(ui.screen == Screen::PRACTICE_WIN && ui.save.run.stage == 2 && ui.save.gold == 27);
        ui.activate(0);
        ui.activate(1);
        ui.activate(0);
        game.handleUiAction(ui.activate(4));
        game.handleKeyDown(ALLEGRO_KEY_ESCAPE, 0);
        ui.activate(1);
        assert(ui.screen == Screen::ABANDON && ui.save.hasRun());
        ui.activate(1);
        SaveData loaded;
        assert(ui.screen == Screen::MENU && !loaded.hasRun() && loaded.gold == 27);
    }

    // Verify an immediate kill opens the correct result screen.
    static void instantBossKill(ALLEGRO_FONT *font) {
        Game game;
        game.handleUiAction(UiAction::START);
        game.spawner.startBossFight(game.hero.snapshot());
        auto &boss = *game.spawner.getEnemies().back();
        game.spawner.displace(boss, {0, 150});
        game.spawner.dealDamage(boss, boss.getHp() - 1);
        game.ring.update(2.0f / 3);
        const int gold = game.ui.save.gold;
        game.handleKeyDown(ALLEGRO_KEY_SPACE, 0);
        assert(game.spawner.getPhase() == GamePhase::VICTORY);
        assert(game.ui.screen == Screen::VICTORY);
        game.update(1.0f / 60);
        assert(game.ui.screen == Screen::VICTORY);
        assert(game.ui.perfectHits == 1 && game.ui.lastRunGold == 105);
        game.ui.draw(font, 1, 1, game.spriteAssets);
        game.update(1.0f / 60);
        assert(game.ui.save.gold == gold + 105);

        game.handleUiAction(UiAction::START);
        game.spawner.startBossFight(game.hero.snapshot());
        auto &nextBoss = *game.spawner.getEnemies().back();
        game.spawner.dealDamage(nextBoss, nextBoss.getHp() - 1);
        game.update(1.0f / 60); // The automatic shot lands during the timer event.
        assert(game.ui.screen == Screen::VICTORY && game.ui.lastRunGold == 103);

        game.handleUiAction(UiAction::START);
        game.spawner.startBossFight(game.hero.snapshot());
        game.spawner.update(90.0f, game.hero.snapshot());
        game.update(1.0f / 60);
        assert(game.ui.screen == Screen::DEFEAT && game.ui.bossTimeout);
        assert(game.ui.optionCount() == 2);
        game.ui.click(512, 565);
        assert(game.ui.screen == Screen::MENU);
        game.ui.setScreen(Screen::DEFEAT);
        game.ui.key(ALLEGRO_KEY_ENTER);
        assert(game.ui.screen == Screen::DIFFICULTY);
    }
};

// Check the mascot's movement and response to clicks.
static void pauseSlimeMotion() {
    PauseSlime slime;
    const auto start = slime.position();
    assert(!slime.click({512, 280}));
    assert(slime.click({start.x - 10, start.y}));
    for (int i = 0; i < 16; ++i)
        slime.update(1.f / 60);
    auto mid = slime.position();
    assert(mid.x > start.x + 70 && mid.y < start.y - 60);
    slime.draw(SpriteAssets{});
    assert(slime.click(mid)); // An airborne click queues the next jump.
    float minY = mid.y, maxX = mid.x;
    for (int i = 0; i < 7200; ++i) {
        slime.update(1.f / 60);
        auto p = slime.position();
        assert(p.x >= 49 && p.x <= 975 && p.y >= 88 && p.y <= 646);
        assert(p.x <= 321 || p.x >= 703 || p.y >= 448);
        minY = std::min(minY, p.y);
        maxX = std::max(maxX, p.x);
    }
    assert(minY < 350 && maxX > 704);
}

// Verify fallback behavior for damaged campaign files.
static void saveRecovery() {
    SaveData save;
    save.gold = 345;
    save.run.stage = 2;
    save.run.hp = 60;
    save.purchase(4);
    save.purchase(4);
    assert(save.run.extraRoll && save.gold == 265);
    save.save();
    std::ofstream("lockin_campaign.cfg") << "LOCKIN_1 0";
    SaveData restored;
    assert(restored.recovered && restored.run.extraRoll && restored.gold == 265);
    Player hero;
    hero.reset({}, restored);
    assert(hero.health() == 85 && hero.loadout().rerolls == 3);
    hero.reset({}, restored);
    assert(hero.health() == 85 && hero.loadout().rerolls == 3);
    restored.endRun();
    SaveData ended;
    assert(!ended.hasRun() && ended.gold == 265);
}

// Run game flow checks with isolated save files.
int main() {
    // Direct invocation must never change the player's files either.
    auto original = std::filesystem::current_path();
    char path[] = "/tmp/lockin-ui-XXXXXX";
    if (!mkdtemp(path)) return 1;
    std::filesystem::current_path(path);
    assert(al_init());
    assert(al_init_primitives_addon());
    al_init_font_addon();
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    ALLEGRO_BITMAP *canvas = al_create_bitmap(1024, 720);
    ALLEGRO_FONT *font = al_create_builtin_font();
    assert(canvas && font);
    al_set_target_bitmap(canvas);
    pauseSlimeMotion();

    GameUI ui;
    assert(ui.screen == Screen::MENU && ui.optionCount() == 6);
    ui.click(500, 280);
    assert(ui.screen == Screen::DIFFICULTY);
    ui.click(690, 280);
    assert(ui.difficulty.risk[0] == 1);
    ui.key(ALLEGRO_KEY_LEFT);
    assert(ui.difficulty.bonus() == 100);
    ui.draw(font, 0, 1, SpriteAssets{});
    assert(ui.click(512, 530) == UiAction::START);
    ui.save.gold = 100;
    ui.setScreen(Screen::UPGRADES);
    ui.click(500, 270);
    assert(ui.save.metaHpLv == 1 && ui.save.gold == 50 && ui.save.maxHealth() == 120);
    ui.setScreen(Screen::PAUSED);
    assert(ui.key(ALLEGRO_KEY_ENTER) == UiAction::RESUME);
    ui.click(500, 330);
    assert(ui.screen == Screen::ABANDON);
    ui.key(ALLEGRO_KEY_ESCAPE);
    assert(ui.screen == Screen::PAUSED);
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
        ui.draw(font, 10, 3, noImages);
    }
    ui.resetRun();
    assert(ui.perfectHits == 0 && ui.survivalTime == 0.0f);
    SaveData reloaded;
    assert(reloaded.gold == 50 && reloaded.metaHpLv == 1);
    GameFlowTest::invincibility();
    GameFlowTest::instantBossKill(font);
    GameFlowTest::campaign();
    GameFlowTest::leaveStage();
    saveRecovery();
    std::filesystem::current_path(original);
    std::filesystem::remove_all(path);
    al_destroy_font(font);
    al_destroy_bitmap(canvas);
}
