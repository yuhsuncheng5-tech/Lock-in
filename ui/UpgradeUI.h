// Level-up card layout, rendering and hit tests.

#pragma once
#include "UpgradeSystem.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

// Provide screen helpers for upgrade selection.
namespace upgrades {
// Return the zero-based card under the cursor or -1 outside all cards.
inline int cardAt(float x, float y) {
    for (int i = 0; i < 3; ++i)
        if (x >= 71 + i * 302 && x <= 349 + i * 302 && y >= 258 && y <= 452) return i;
    return -1;
}
// Return whether the cursor is inside the reroll button.
inline bool rerollAt(float x, float y) {
    return x >= 396 && x <= 628 && y >= 490 && y <= 534;
}

// Draw the currently equipped attack forms.
inline void drawBuild(ALLEGRO_FONT *font, const Build &b, bool combo, int streak) {
    al_draw_filled_rectangle(0, 32, 1024, 56, al_map_rgba(9, 12, 27, 212));
    ALLEGRO_COLOR palette[] = {al_map_rgb(128, 220, 255), al_map_rgb(255, 210, 85), al_map_rgb(93, 243, 167)};
    for (int i = 0; i < Slots; ++i)
        al_draw_textf(font, palette[i], 14 + i * 220, 40, 0, "%s / %s", slotNames[i],
                      forms[b.equipped[i]].name);
    if (b.combo)
        al_draw_textf(font, palette[1], 670, 40, 0, combo ? "NEXT GREEN +%d%%" : "Y > G +%d%%", 30 * b.combo);
    if (b.resonance) al_draw_textf(font, palette[2], 1008, 40, ALLEGRO_ALIGN_RIGHT, "PERFECT %d/3", streak);
}
// Draw the three upgrade choices and reroll control for the current build.
inline void drawCards(ALLEGRO_FONT *font, const Build &b, int level, int left, float mx, float my) {
    auto white = al_map_rgb(240, 245, 255), gray = al_map_rgb(176, 195, 217);
    ALLEGRO_COLOR palette[] = {al_map_rgb(115, 195, 255), al_map_rgb(200, 145, 255), al_map_rgb(255, 185, 86),
                               al_map_rgb(90, 245, 181)};
    const char *titles[] = {"STAT", "CHANGE", "ENHANCE", "ENHANCE"};
    al_draw_filled_rectangle(0, 56, 1024, 720, al_map_rgba(3, 6, 15, 220));
    auto center = ALLEGRO_ALIGN_CENTRE;
    al_draw_textf(font, white, 512, 185, center, "LEVEL %d    /    CHOOSE ONE    /    %d PENDING", level,
                  left);
    al_draw_text(font, gray, 512, 213, center, "Click a card or press 1 - 3");
    for (int i = 0; i < 3; ++i) {
        Card c = b.cards[i];
        int x = 210 + 302 * i;
        auto accent = palette[c.kind];
        bool hover = cardAt(mx, my) == i;
        al_draw_filled_rounded_rectangle(x - 139, 258, x + 139, 452, 10, 10,
                                         hover ? al_map_rgb(42, 56, 82) : al_map_rgb(19, 28, 47));
        al_draw_rounded_rectangle(x - 139, 258, x + 139, 452, 10, 10, accent, hover ? 4 : 1.5f);
        const char *tag = "PLAYER";
        const char *name = "";
        const char *effect = "";
        int rank = 0, cap = 0;
        if (c.kind == StatUp) {
            name = stats[c.id].label;
            effect = "Applies this run";
            rank = b.stat[c.id];
            cap = stats[c.id].cap;
        } else if (c.kind == Rhythm) {
            tag = "RHYTHM";
            name = c.id ? "Triple perfect" : "Yellow into green";
            rank = c.id ? b.resonance : b.combo;
            cap = c.id ? 2 : 3;
            effect = c.id ? (rank ? "Extra cast at 100%" : "Extra cast at 70%") : "Next perfect +30% damage";
        } else {
            const auto &form = forms[c.id];
            name = form.name;
            tag = slotNames[form.slot];
            if (c.kind == Swap) {
                effect = form.effect;
                al_draw_textf(font, gray, x, 399, center, "Replaces %s", forms[b.equipped[form.slot]].name);
            } else {
                effect = form.traits[c.trait].label;
                rank = b.rank[c.id][c.trait];
                cap = form.traits[c.trait].cap;
            }
        }
        al_draw_textf(font, accent, x, 282, center, "[ %d ]   %s   /   %s", i + 1, titles[c.kind], tag);
        al_draw_text(font, white, x, 327, center, name);
        al_draw_text(font, accent, x, 359, center, effect);
        if (cap) {
            al_draw_textf(font, gray, x, 399, center, "LV %d -> %d   /   MAX %d", rank, rank + 1, cap);
            for (int j = 0; j < cap; ++j) {
                float xx = x - 12 * cap + 24 * j;
                al_draw_filled_rectangle(xx, 423, xx + 19, 427,
                                         j < rank    ? accent
                                         : j == rank ? white
                                                     : al_map_rgb(58, 72, 96));
            }
        }
    }
    auto color = b.rerolls ? palette[3] : gray;
    al_draw_rounded_rectangle(396, 490, 628, 534, 6, 6, color, b.rerolls && rerollAt(mx, my) ? 3 : 1);
    al_draw_textf(font, color, 512, 508, center, "[TAB]  REROLL   %d / 2", b.rerolls);
    al_draw_text(font, gray, 512, 569, center, "Changing a skill keeps its upgrades for this run.");
}
} // namespace upgrades
