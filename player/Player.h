// Player state and public combat and upgrade interface.

#pragma once
struct SpriteAssets;
#include "CombatInterface.h"
#include "UpgradeSystem.h"
#include "SaveData.h"

// Own the hero's combat state, progression and upgrade offers.
class Player {
  public:
    // Place the hero at center and restore stats and stage bonuses from the save.
    void reset(Vec2 center, const SaveData &save);
    // Copy HP, level, experience and build into the supplied checkpoint.
    void store(Checkpoint &run) const;
    // Use the input axes to move for dt seconds within the world bounds.
    void move(float dt, float moveX, float moveY, float width, float height);
    // Advance the healing timer and apply regeneration from the build.
    void regenerate(float dt);
    // Apply incoming damage and update the player's life state.
    void takeDamage(float amount);
    // Restore the requested HP up to the current maximum.
    void heal(int amount);
    // Add experience and queue a choice for each level gained.
    void gainExp(int amount);
    // Request a fresh card offer using an available reroll.
    void reroll();
    // Apply a valid zero-based card choice and prepare any remaining offer.
    void chooseUpgrade(int choice);
    // Return the level associated with the oldest pending upgrade.
    int offerLevel() const { return level - pendingUpgrades + 1; }
    // Return a read-only view of the hero for collision and targeting.
    const PlayerSnapshot &snapshot() const { return body; }
    // Return the current build without copying it.
    const upgrades::Build &loadout() const { return build; }
    // Return the distance at which drops start moving toward the hero.
    float pickupRadius() const { return magnetRadius; }
    // Return the number of unspent level-up choices.
    int pending() const { return pendingUpgrades; }
    // Return the current player level.
    int currentLevel() const { return level; }
    // Return remaining HP.
    float health() const { return hp; }
    // Return the current HP cap.
    float maxHealth() const { return maxHp; }
    // Return progress toward the next level in XP.
    int experience() const { return exp; }
    // Return the XP required for the next level.
    int threshold() const { return expToNext; }
    // Draw the hero with the current facing, motion and slow effect.
    void draw(const SpriteAssets &spriteAssets, bool slowed) const;

  private:
    // Recalculate movement speed and pickup range from upgrades.
    void refreshStats();
    PlayerSnapshot body;
    float animationTime = 0, hp = 100, maxHp = 100, speed = 230, speedMultiplier = 1, regenTimer = 0,
          magnetRadius = 110;
    bool moving = false;
    int facing = 0, level = 1, exp = 0, expToNext = 30, pendingUpgrades = 0;
    upgrades::Build build;
    std::mt19937 cardRng{std::random_device{}()};
};
