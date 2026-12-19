// Upgrade catalog, card data and player build interface.

#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

// Group upgrade definitions and player build logic.
namespace upgrades {
// Identify automatic, yellow and green attack slots.
enum Slot { Auto, Yellow, Green, Slots };
// Index the attack forms and their independent upgrade ranks.
enum Style {
    Shot,
    Chain,
    Orbit,
    Slash,
    Frost,
    Energy,
    Split,
    Pierce,
    Bounce,
    Gravity,
    Wave,
    Fire,
    Thunder,
    Hole,
    Ice,
    Styles
};
// Index the player's general stat upgrades.
enum Stat { Health, Speed, Power, Haste, Focus, Magnet, Precision, Regen, Armor, Stats };
// Describe one upgrade and its maximum rank.
struct Trait {
    const char *label;
    int cap;
};
// Associate an attack style with its slot and available traits.
struct Form {
    Slot slot;
    const char *name;
    const char *effect;
    Trait traits[6];
};
inline constexpr const char *slotNames[] = {"AUTO", "YELLOW", "GREEN"};
inline constexpr Trait stats[] = {
    {"Max HP +20 / heal 20", 5}, {"Move speed +10%", 5},    {"All damage +15%", 5},
    {"Auto delay -10%", 5},      {"Skill cooldown -8%", 4}, {"Loot range +35%", 4},
    {"Perfect width +12%", 4},   {"Heal 2 HP every 5s", 5}, {"Damage taken -5%", 5}};
inline constexpr Form forms[] = {
    {Auto,
     "Precision",
     "Instant nearest hit",
     {{"Extra target +1", 3}, {"Critical chance +10%", 5}, {"Extra shot +1", 2}}},
    {Auto,
     "Chain lightning",
     "Arc to 2 more enemies",
     {{"Extra jump +1", 4}, {"Jump range +40", 3}, {"Falloff -5%", 3}}},
    {Auto,
     "Orbit",
     "Two circling orbs",
     {{"Orb count +1", 3}, {"Spin speed +25%", 4}, {"Orbit radius +15", 3}}},
    {Auto,
     "Cleave",
     "Slash a 120 degree fan",
     {{"Arc +30 degrees", 4}, {"Extra slash +1", 2}, {"Reach +30", 4}}},
    {Auto,
     "Frost shot",
     "Slow by 25% for 2s",
     {{"Extra shot +1", 4}, {"Slow +10%", 3}, {"Freeze on third hit", 3}, {"Ball size +25%", 3}}},
    {Yellow,
     "Energy",
     "Straight energy shot",
     {{"Extra shot +1", 4}, {"Blast radius +30", 4}, {"Splash damage +20%", 4}, {"Ball size +25%", 3}}},
    {Yellow,
     "Split",
     "Fork into two on contact",
     {{"Extra shot +1", 4}, {"Split depth +1", 2}, {"Child damage +10%", 3}, {"Ball size +25%", 3}}},
    {Yellow,
     "Pierce",
     "Pass through 1 enemy",
     {{"Extra shot +1", 4}, {"Pierce count +1", 3}, {"Per-hit power +10%", 3}, {"Ball size +25%", 3}}},
    {Yellow,
     "Ricochet",
     "Seek another enemy",
     {{"Extra shot +1", 4}, {"Extra bounce +1", 3}, {"Seek radius +50", 3}, {"Ball size +25%", 3}}},
    {Yellow,
     "Gravity",
     "Pull targets for 1.5s",
     {{"Extra shot +1", 4}, {"Pull radius +25", 3}, {"Duration +0.5s", 3}, {"Ball size +25%", 3}}},
    {Green,
     "Shockwave",
     "Burst around you",
     {{"Extra wave / 0.3s", 4}, {"Radius +20%", 4}, {"Knockback +25", 3}, {"Aftershock +1s", 3}}},
    {Green,
     "Fireball",
     "Burn the ground for 3s",
     {{"Extra shot +1", 4},
      {"Fire radius +25%", 3},
      {"Ground time +1s", 3},
      {"Burn damage +10%", 3},
      {"Spread fire on kill", 3},
      {"Ball size +25%", 3}}},
    {Green,
     "Thunder",
     "Mark then strike",
     {{"Extra target +1", 4}, {"Repeat strike +1", 2}, {"Arc to +1 enemy", 3}, {"Stun +0.25s", 3}}},
    {Green,
     "Black hole",
     "Pull then detonate",
     {{"Pull speed +40", 3}, {"Pull radius +30", 4}, {"Duration +0.5s", 3}, {"Blast power +25%", 3}}},
    {Green,
     "Ice nova",
     "Freeze nearby enemies",
     {{"Freeze time +0.4s", 3}, {"Radius +25%", 4}, {"Frozen damage +15%", 3}, {"Death shards +2", 3}}}};
static_assert(std::size(forms) == Styles && std::size(stats) == Stats);
// Select the rule used to interpret a card's indices.
enum Kind { StatUp, Swap, Enhance, Rhythm };
// Identify one stat, form swap, enhancement or rhythm bonus.
struct Card {
    Kind kind;
    int id;
    int trait = 0;
    // Return whether both cards select the same kind, ID and trait.
    bool operator==(const Card &b) const { return kind == b.kind && id == b.id && trait == b.trait; }
};
using Levels = std::array<int, 6>;

// Store equipped forms, ranks, rhythm bonuses and pending offers.
struct Build {
    std::array<Style, Slots> equipped{Shot, Energy, Wave};
    std::array<Levels, Styles> rank{};
    std::array<int, Stats> stat{};
    int combo = 0, resonance = 0;
    int rerolls = 2;
    Style lastSwap = Wave;
    std::array<Card, 3> cards{};
    // Return the damage multiplier from power ranks.
    float power() const { return 1 + 0.15f * stat[Power]; }
    // Return the perfect timing window in pixels on either side of the target.
    float tolerance() const { return 6 * (1 + 0.12f * stat[Precision]); }
    // Return the strong attack cooldown multiplier after focus upgrades.
    float cooldown() const { return 1 - 0.08f * stat[Focus]; }
    // Return the automatic attack interval multiplier after haste upgrades.
    float tempo() const { return 1 - 0.10f * stat[Haste]; }

    // Use level and RNG to fill three choices, spending a reroll only when requested and available.
    void deal(int level, std::mt19937 &rng, bool reroll = false);
    // Apply one offered card to the matching stat, slot, trait or rhythm bonus.
    void apply(Card c);
};
} // namespace upgrades
