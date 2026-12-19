// Menu rows, navigation and difficulty editing.

#include "GameUI.h"

using Action = UiAction;
using Page = Screen;

// The same rows drive drawing, keyboard navigation and mouse hit testing.
// Build the current rows shared by rendering and input.
std::vector<GameUI::Button> GameUI::buttons() const {
    const Button menu{"MAIN MENU", Page::MENU}, shop{"UPGRADES", Page::UPGRADES};
    const Button fresh{"NEW RUN", save.hasRun() ? Page::REPLACE : Page::DIFFICULTY};
    switch (screen) {
    case Page::MENU:
        return {fresh,
                {"CONTINUE", Page::CAMP, save.hasRun()},
                shop,
                {"SETTINGS", Page::SETTINGS},
                {"CREDITS", Page::CREDITS},
                {"QUIT GAME", Action::EXIT}};
    case Page::SETTINGS:
        return {{save.preferredFullscreen ? "FULLSCREEN   ON" : "FULLSCREEN   OFF", Action::FULLSCREEN},
                {save.showColliders ? "COLLIDERS    ON" : "COLLIDERS    OFF", Action::COLLIDERS},
                {"RESET ALL", Page::RESET},
                {"BACK", Page::MENU}};
    case Page::UPGRADES: {
        const char *names[] = {"MAX HP +20", "BASE DAMAGE +15%", "SPEED +8%", "HEAL 25%", "EXTRA REROLL"};
        std::vector<Button> rows;
        for (int i = 0; i < (save.hasRun() ? 5 : 3); ++i) {
            int price = save.price(i);
            std::string label = names[i];
            if (i < 3) label += "   LV " + std::to_string(save.ranks()[i]) + "/5";
            label += price ? "    " + std::to_string(price) + " G" : i < 3 ? "    MAX" : "    UNAVAILABLE";
            rows.push_back({label, Action::BUY, price > 0 && save.gold >= price});
        }
        rows.emplace_back("BACK", previous);
        return rows;
    }
    case Page::DIFFICULTY:
        return {{"PRESET", Action::ADJUST},     {"SPAWN RATE", Action::ADJUST},
                {"ENEMY HP", Action::ADJUST},   {"ATTACK POWER", Action::ADJUST},
                {"START STAGE", Action::START}, {"BACK", previous}};
    case Page::VICTORY:
    case Page::CAMP:
        return {{"CONTINUE", Page::DIFFICULTY}, shop, {"SAVE AND RETURN", Page::MENU}};
    case Page::COMPLETE:
        return {fresh, shop, menu};
    case Page::DEFEAT:
        return {fresh, menu};
    case Page::PAUSED:
        return {{"RESUME", Action::RESUME}, {"ABANDON RUN", Page::ABANDON}};
    case Page::RESET:
        return {{"CANCEL", save.invalid ? Page::INVALID : Page::SETTINGS},
                {"ERASE ALL PROGRESS", Action::ERASE}};
    case Page::REPLACE:
        return {{"CANCEL", Page::MENU}, {"REPLACE SAVED RUN", Page::DIFFICULTY}};
    case Page::ABANDON:
        return {{"CANCEL", Page::PAUSED}, {"CONFIRM ABANDON", Action::FORFEIT}};
    case Page::PRACTICE_WIN:
    case Page::PRACTICE_LOSS:
        return {menu};
    case Page::INVALID:
        return {{"QUIT GAME", Action::EXIT}, {"RESET ALL", Page::RESET}};
    case Page::SAVE_ERROR:
        return {{"RETRY SAVE", Action::RETRY}};
    case Page::CREDITS:
        return {{"BACK", Page::MENU}};
    default:
        return {};
    }
}

// Return the number of rows on the current screen.
int GameUI::optionCount() const {
    return int(buttons().size());
}

// Remember the current page and show the retry screen after a failed write.
void GameUI::checkSave() {
    if (!save.writeFailed || screen == Page::SAVE_ERROR) return;
    afterRetry = screen;
    setScreen(Page::SAVE_ERROR);
}

// Process a row index and return any command left for the game.
UiAction GameUI::activate(int index) {
    auto rows = buttons();
    if (index < 0 || index >= int(rows.size()) || !rows[index].enabled) return Action::NONE;
    const auto &button = rows[index];
    switch (button.action) {
    case Action::NONE:
        if (button.destination == Page::DIFFICULTY) {
            bool continuing = screen == Page::CAMP || screen == Page::VICTORY;
            difficulty = {continuing ? save.run.stage : 1};
            previous = continuing ? Page::CAMP : Page::MENU;
        }
        if (button.destination == Page::UPGRADES) previous = screen;
        setScreen(button.destination);
        break;
    case Action::BUY:
        save.purchase(index);
        break;
    case Action::ERASE:
        save.resetAll();
        setScreen(Page::MENU);
        break;
    case Action::FORFEIT:
        save.endRun();
        setScreen(Page::MENU);
        break;
    case Action::ADJUST:
        adjust(index, 1);
        break;
    case Action::RETRY:
        if (save.save()) setScreen(afterRetry);
        break;
    default:
        return button.action;
    }
    checkSave();
    return Action::NONE;
}

// Handle a key code and return the resulting menu command.
UiAction GameUI::key(int key) {
    int count = optionCount();
    if (!count) return Action::NONE;
    if (key == ALLEGRO_KEY_ESCAPE) {
        if (screen == Page::PAUSED) return Action::RESUME;
        if (screen == Page::ABANDON || screen == Page::RESET || screen == Page::REPLACE) return activate(0);
        if (screen != Page::MENU && screen != Page::INVALID && screen != Page::SAVE_ERROR)
            return activate(count - 1);
    }
    if (key == ALLEGRO_KEY_UP || key == ALLEGRO_KEY_W) selected = (selected + count - 1) % count;
    if (key == ALLEGRO_KEY_DOWN || key == ALLEGRO_KEY_S) selected = (selected + 1) % count;
    if (screen == Page::DIFFICULTY && selected < 4) {
        if (key == ALLEGRO_KEY_LEFT || key == ALLEGRO_KEY_A) adjust(selected, -1);
        if (key == ALLEGRO_KEY_RIGHT || key == ALLEGRO_KEY_D) adjust(selected, 1);
    }
    if (key == ALLEGRO_KEY_ENTER || key == ALLEGRO_KEY_PAD_ENTER) return activate(selected);
    return Action::NONE;
}

// Return the horizontal half-size of the current menu buttons.
float GameUI::halfWidth() const {
    if (screen == Page::DIFFICULTY) return 232;
    return screen == Page::UPGRADES ? 210 : 147;
}

// Return the vertical position of a menu row by index.
float GameUI::buttonY(int i) const {
    switch (screen) {
    case Page::DIFFICULTY:
        return 208 + 58 * i + (i >= 4 ? 74 : 0);
    case Page::VICTORY:
    case Page::COMPLETE:
    case Page::DEFEAT:
    case Page::PRACTICE_WIN:
    case Page::PRACTICE_LOSS:
        return 495 + 54 * i;
    case Page::CREDITS:
    case Page::CAMP:
        return 330 + 54 * i;
    default:
        return 260 + 54 * i;
    }
}

// Hit-test a logical screen point and return the resulting command.
UiAction GameUI::click(float x, float y) {
    mouse(x, y);
    if (screen == Page::PAUSED && slime.click({x, y})) return Action::NONE;
    if (std::abs(x - 512) > halfWidth()) return Action::NONE;
    int count = optionCount();
    for (int i = 0; i < count; ++i) {
        float top = buttonY(i);
        if (y < top || y > top + 42) continue;
        selected = i;
        if (screen == Page::DIFFICULTY && i < 4) {
            adjust(i, x < 512 ? -1 : 1);
            return Action::NONE;
        }
        return activate(i);
    }
    return Action::NONE;
}

// Keep file-specific constants and helpers private.
namespace {
constexpr std::array<int, 3> presets[] = {{0, 0, 0}, {2, 0, 0}, {0, 1, 2}, {2, 2, 2}};
// Return the matching difficulty preset index or four for custom settings.
int presetIndex(const StageConfig &config) {
    return int(std::find(std::begin(presets), std::end(presets), config.risk) - std::begin(presets));
}
} // namespace

// Cycle a preset or change one risk value by the signed step.
void GameUI::adjust(int row, int step) {
    if (row == 0) {
        int i = presetIndex(difficulty);
        difficulty.risk = presets[i == 4 ? 0 : (i + step + 4) % 4];
    } else {
        int &risk = difficulty.risk[row - 1];
        risk = std::clamp(risk + step, 0, 2);
    }
}

// Draw the selected risk levels and resulting stage modifiers.
void GameUI::drawDifficulty(ALLEGRO_FONT *font, const std::vector<Button> &rows) const {
    const auto mint = al_map_rgb(104, 240, 210), gold = al_map_rgb(255, 211, 106),
               white = al_map_rgb(225, 237, 249);
    const char *names[] = {"STANDARD", "SWARM", "HEAVY", "MAXIMUM", "CUSTOM"};
    title(font, "DIFFICULTY", "LEFT / RIGHT TO ADJUST    -    ENTER TO SELECT");
    for (int i = 1; i <= 3; ++i) {
        float x = 283 + 155 * (i - 1);
        auto color = i == difficulty.stage ? mint : al_map_rgb(85, 111, 137);
        al_draw_filled_rectangle(x, 176, x + 148, 179, color);
        al_draw_textf(font, color, x + 74, 161, ALLEGRO_ALIGN_CENTRE, "STAGE 0%d", i);
    }
    const float values[] = {difficulty.frequency(), difficulty.health(), difficulty.damage()};
    for (int i = 0; i < 4; ++i) {
        float y = buttonY(i);
        bool hover = std::abs(mouseX - 512) <= halfWidth() && mouseY >= y && mouseY <= y + 42;
        auto color = hover || selected == i ? mint : al_map_rgb(109, 146, 175);
        al_draw_filled_rounded_rectangle(280, y, 744, y + 42, 6, 6, al_map_rgb(26, 43, 62));
        al_draw_rounded_rectangle(280, y, 744, y + 42, 6, 6, color, 1.5f);
        al_draw_text(font, color, 300, y + 17, 0, "<");
        al_draw_text(font, color, 716, y + 17, 0, ">");
        al_draw_text(font, white, 340, y + 17, 0, rows[i].label.c_str());
        if (i == 0)
            al_draw_text(font, mint, 675, y + 17, ALLEGRO_ALIGN_RIGHT, names[presetIndex(difficulty)]);
        else {
            for (int n = 0; n < 3; ++n) {
                float x = 490 + n * 34;
                al_draw_filled_rectangle(x, y + 17, x + 28, y + 25,
                                         n <= difficulty.risk[i - 1] ? mint : al_map_rgb(54, 78, 98));
            }
            al_draw_textf(font, white, 675, y + 17, ALLEGRO_ALIGN_RIGHT, "%.2fx", values[i - 1]);
        }
    }
    al_draw_textf(font, white, 512, 454, ALLEGRO_ALIGN_CENTRE,
                  "BOSS HP %.2fx    /    SURVIVE %02d:%02d    /    BOSS %02d:%02d", difficulty.bossHealth(),
                  StageConfig::survivalSeconds / 60, StageConfig::survivalSeconds % 60,
                  StageConfig::bossSeconds / 60, StageConfig::bossSeconds % 60);
    al_draw_textf(font, gold, 512, 478, ALLEGRO_ALIGN_CENTRE, "VICTORY BONUS    +%d GOLD",
                  difficulty.bonus());
}
