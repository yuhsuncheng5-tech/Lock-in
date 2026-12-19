// Player movement, recovery, progression and rendering.

#include "Player.h"
#include "SpriteAssets.h"
#include <allegro5/allegro_primitives.h>
// Place the hero at center and restore stats and stage bonuses from the save.
void Player::reset(Vec2 center, const SaveData &save) {
    body = {center, 18, true};
    speedMultiplier = save.getSpeedMultiplier();
    const auto &run = save.run;
    build = run.build;
    level = run.level;
    exp = run.exp;
    expToNext = 30 + 8 * (level - 1);
    maxHp = save.maxHealth();
    hp = maxHp;
    if (save.hasRun()) {
        hp = std::min(maxHp, run.hp + maxHp * 0.25f);
        build.rerolls = std::min(2, build.rerolls + 1) + run.extraRoll;
    }
    moving = false;
    facing = pendingUpgrades = 0;
    regenTimer = animationTime = 0;
    refreshStats();
}

// Copy HP, level, experience and build into the supplied checkpoint.
void Player::store(Checkpoint &run) const {
    run.level = level;
    run.exp = exp;
    run.hp = hp;
    run.build = build;
    run.healed = run.extraRoll = false;
}

// Recalculate movement speed and pickup range from upgrades.
void Player::refreshStats() {
    speed = 230 * speedMultiplier * (1 + 0.1f * build.stat[upgrades::Speed]);
    magnetRadius = 110 * (1 + 0.35f * build.stat[upgrades::Magnet]);
}

// Use the input axes to move for dt seconds within the world bounds.
void Player::move(float dt, float moveX, float moveY, float WORLD_W, float WORLD_H) {
    moving = moveX != 0.0f || moveY != 0.0f;
    animationTime += dt;
    facing = spriteDirection(moveX, moveY, facing);
    if (moveX != 0.0f || moveY != 0.0f) {
        float len = std::sqrt(moveX * moveX + moveY * moveY);
        body.pos.x += (moveX / len) * speed * dt;
        body.pos.y += (moveY / len) * speed * dt;
        body.pos.x = std::clamp(body.pos.x, body.radius, WORLD_W - body.radius);
        body.pos.y = std::clamp(body.pos.y, body.radius, WORLD_H - body.radius);
    }
}

// Advance the healing timer and apply regeneration from the build.
void Player::regenerate(float dt) {
    regenTimer += dt;
    if (regenTimer >= 5) {
        regenTimer -= 5;
        hp = std::min(maxHp, hp + 2 * build.stat[upgrades::Regen]);
    }
}

// Apply incoming damage and update the player's life state.
void Player::takeDamage(float amount) {
    if (amount <= 0) return;
    hp = std::max(0.0f, hp - amount * (1 - 0.05f * build.stat[upgrades::Armor]));
    body.isAlive = hp > 0;
}

// Restore the requested HP up to the current maximum.
void Player::heal(int amount) {
    if (body.isAlive && amount > 0) hp = std::min(maxHp, hp + amount);
}

// Add experience and queue a choice for each level gained.
void Player::gainExp(int amount) {
    if (amount <= 0) return;
    exp += amount;
    while (exp >= expToNext) {
        exp -= expToNext;
        level++;
        expToNext = 30 + 8 * (level - 1);
        ++pendingUpgrades;
    }
    if (pendingUpgrades) build.deal(offerLevel(), cardRng);
}

// Request a fresh card offer using an available reroll.
void Player::reroll() {
    if (pendingUpgrades && build.rerolls) build.deal(offerLevel(), cardRng, true);
}

// Apply a valid zero-based card choice and prepare any remaining offer.
void Player::chooseUpgrade(int choice) {
    if (pendingUpgrades <= 0 || choice < 0 || choice >= 3) return;
    auto card = build.cards[choice];
    build.apply(card);
    if (card.kind == upgrades::StatUp && card.id == upgrades::Health) {
        maxHp += 20;
        hp = std::min(maxHp, hp + 20);
    }
    refreshStats();
    if (--pendingUpgrades > 0) build.deal(offerLevel(), cardRng);
}

// Draw the hero with the current facing, motion and slow effect.
void Player::draw(const SpriteAssets &spriteAssets, bool slowed) const {
    if (body.isAlive) {
        al_draw_circle(body.pos.x, body.pos.y, body.radius + 5.0f, al_map_rgb(70, 220, 160), 2.0f);
        if (slowed) {
            al_draw_circle(body.pos.x, body.pos.y, body.radius + 9.0f, al_map_rgb(185, 95, 255), 2.5f);
        }
        if (!spriteAssets.drawHero(animationTime, body.pos.x, body.pos.y, 64.0f, moving, facing)) {
            al_draw_filled_circle(body.pos.x, body.pos.y, body.radius, al_map_rgb(70, 220, 160));
            al_draw_circle(body.pos.x, body.pos.y, body.radius, al_map_rgb(255, 255, 255), 2.0f);
        }
    }
}
