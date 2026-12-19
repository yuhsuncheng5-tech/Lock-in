// Persistent fields and damage over time.

#include "WeaponSystem.h"

// Start a field burn on a living enemy if it is not already burning.
void WeaponSystem::ignite(Enemy &enemy, const Field &field) {
    if (enemy.isAlive()) enemy.effects().ignite(field.power, field.spread);
}

// Tick burns and area effects for dt seconds and discard expired fields.
void WeaponSystem::updateFields(float dt) {
    using namespace upgrades;
    // Finish the previous burn before checking contact with still-live patches.
    for (const auto &ptr : world.getEnemies()) {
        auto &enemy = *ptr;
        auto &status = enemy.effects();
        status.orbitDelay -= dt;
        status.marked -= dt;
        if (!status.burnTicks) continue;
        status.burnNext -= dt;
        while (enemy.isAlive() && status.burnTicks && status.burnNext <= 0.00001f) {
            hit(enemy, status.burnDamage);
            --status.burnTicks;
            status.burnNext += 0.5f;
        }
    }
    for (auto &field : fields) {
        field.life -= dt;
        field.tick -= dt;
        bool collapse = field.life <= 0.00001f && field.style == Hole;
        for (const auto &ptr : world.getEnemies()) {
            auto &enemy = *ptr;
            if (!enemy.isAlive() || !enemy.getCollider().overlaps({field.p, field.radius})) continue;
            if (collapse)
                hit(enemy, field.power);
            else if (field.life <= 0.00001f)
                continue;
            else if (field.style == Fire) {
                ignite(enemy, field);
            } else if (field.style == Wave) {
                if (field.tick <= 0) hit(enemy, field.power);
            } else {
                float speed = field.style == Gravity ? field.power : field.pull;
                move(enemy, toward(enemy.getPos(), field.p),
                     std::min(distance(enemy.getPos(), field.p), speed * dt));
            }
        }
        if (collapse) flashes.push_back({Hole, field.p, {}, field.radius, 0});
        if (field.style == Wave && field.tick <= 0) field.tick += 0.5f;
    }
    expire(fields);
}
