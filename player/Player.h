#pragma once
struct SpriteAssets;
#include "CombatInterface.h"
#include "UpgradeSystem.h"
#include "SaveData.h"

class Player {
  public:
    void reset(Vec2 center, const SaveData &save);
    void store(Checkpoint &run) const;
    void move(float dt, float moveX, float moveY, float width, float height);
    void regenerate(float dt);
    void takeDamage(float amount);
    void heal(int amount);
    void gainExp(int amount);
    void reroll();
    void chooseUpgrade(int choice);
    int offerLevel() const { return level - pendingUpgrades + 1; }
    const PlayerSnapshot &snapshot() const { return body; }
    const upgrades::Build &loadout() const { return build; }
    float pickupRadius() const { return magnetRadius; }
    int pending() const { return pendingUpgrades; }
    int currentLevel() const { return level; }
    float health() const { return hp; }
    float maxHealth() const { return maxHp; }
    int experience() const { return exp; }
    int threshold() const { return expToNext; }
    void draw(const SpriteAssets &spriteAssets, bool slowed) const;

  private:
    void refreshStats();
    PlayerSnapshot body;
    float animationTime = 0, hp = 100, maxHp = 100, speed = 230, speedMultiplier = 1, regenTimer = 0,
          magnetRadius = 110;
    bool moving = false;
    int facing = 0, level = 1, exp = 0, expToNext = 30, pendingUpgrades = 0;
    upgrades::Build build;
    std::mt19937 cardRng{std::random_device{}()};
};
