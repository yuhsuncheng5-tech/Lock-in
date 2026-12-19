// Target selection, hit resolution and attack scheduling.

#include "WeaponSystem.h"

// Return the closest live enemy in range outside the skip list, or null.
Enemy *WeaponSystem::nearest(Vec2 p, float range, const std::vector<Id> &skip) {
    Enemy *target = nullptr;
    for (const auto &ptr : world.getEnemies()) {
        auto &enemy = *ptr;
        if (!enemy.isAlive() || std::find(skip.begin(), skip.end(), enemy.getId()) != skip.end()) continue;
        float d = distance(enemy.getPos(), p);
        if (d <= range) {
            range = d;
            target = &enemy;
        }
    }
    return target;
}

// Apply damage and queue any burn or frost effects triggered by a kill.
void WeaponSystem::hit(Enemy &enemy, float damage) {
    if (!enemy.isAlive()) return;
    const auto &status = enemy.effects();
    if (status.frozen > 0) damage *= 1 + status.vulnerability;
    if (!world.dealDamage(enemy, damage)) return;
    if (status.burnTicks && status.fireSpread)
        embers.push_back(
            {upgrades::Fire, enemy.getPos(), 35.f + 15 * status.fireSpread, 2, status.burnDamage});
    if (status.frozen > 0 && status.shards > 0) {
        for (int i = 0; i < status.shards; ++i)
            children.push_back(
                {{upgrades::Ice, {}, 20}, enemy.getPos(), unit(2 * pi * i / status.shards), 220});
    }
}

// Push the enemy along dir with reduced displacement for bosses.
void WeaponSystem::move(Enemy &enemy, Vec2 dir, float amount) {
    if (enemy.isBoss()) amount *= 0.15f;
    world.displace(enemy, {dir.x * amount, dir.y * amount});
}

// Return the effective range of the equipped automatic weapon.
float WeaponSystem::autoRange(const upgrades::Build &build) {
    using namespace upgrades;
    if (build.equipped[Auto] == Slash) return 150 + 30 * build.rank[Slash][2];
    if (build.equipped[Auto] == Orbit) return 109 + 15 * build.rank[Orbit][2];
    return 280;
}

// Clear active attacks, timers and combo progress for a new stage.
void WeaponSystem::reset() {
    projectiles.clear();
    children.clear();
    fields.clear();
    events.clear();
    flashes.clear();
    orbs.clear();
    embers.clear();
    autoTimer = rotation = boost = 0;
    miss();
}

// Try the green or yellow attack with the permanent damage factor. Return false on failed cast.
bool WeaponSystem::strong(bool perfect, Vec2 p, const upgrades::Build &build, float meta) {
    using namespace upgrades;
    Style s = build.equipped[perfect ? Green : Yellow];
    float damage = (perfect ? 80.f : 40.f) * meta * build.power();
    if (perfect && primed) damage *= 1 + 0.3f * build.combo;
    Action action{s, build.rank[s], damage};
    if (!cast(action, p)) return false;
    primed = !perfect;
    streak = perfect ? (streak + 1) % 3 : 0;
    if (perfect && build.equipped[Auto] == Orbit) boost = 3;
    if (perfect && streak == 0 && build.resonance) {
        action.damage *= build.resonance == 1 ? 0.7f : 1.f;
        events.push_back({action, p, 0.16f, 0});
    }
    return true;
}

// Step delayed attacks, automatic fire and active effects for dt seconds.
void WeaponSystem::update(float dt, Vec2 p, const upgrades::Build &build, float meta) {
    using namespace upgrades;
    for (auto &f : flashes)
        f.life -= dt;
    expire(flashes);
    updateFields(dt);
    // Process only events already queued. Echo casts can schedule their own waves.
    for (size_t i = events.size(); i > 0; --i) {
        Event &ev = events[i - 1];
        ev.delay -= dt;
        if (ev.delay > 0.00001f) continue;
        if (!ev.repeats) {
            Action echo = ev.skill;
            events.erase(events.begin() + i - 1);
            cast(echo, p);
        } else {
            execute(ev.skill, p, ev.p, ev.repeats == 1);
            if (--ev.repeats == 0)
                events.erase(events.begin() + i - 1);
            else
                ev.delay += ev.skill.style == Wave ? 0.3f : ev.skill.style == Thunder ? 0.25f : 0.1f;
        }
    }
    autoAttack(dt, p, build, meta * build.power());
    updateProjectiles(dt);
    fields.insert(fields.end(), embers.begin(), embers.end());
    embers.clear();
}
