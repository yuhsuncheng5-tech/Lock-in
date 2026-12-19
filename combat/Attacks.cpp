// Automatic attacks and strong attack strategies.

#include "WeaponSystem.h"

// Chain damage through nearby targets, scaling each jump and skipping the supplied ID.
void WeaponSystem::arc(Vec2 p, float range, int count, float damage, float factor, Id skip) {
    std::vector<Id> seen{skip};
    for (int i = 0; i < count; ++i) {
        Enemy *enemy = nearest(p, range, seen);
        if (!enemy) break;
        seen.push_back(enemy->getId());
        flashes.push_back({upgrades::Chain, p, enemy->getPos(), 0, 0});
        p = enemy->getPos();
        enemy->effects().marked = 2;
        hit(*enemy, damage);
        damage *= factor;
    }
}

// Resolve one attack step at the player or target point and report success.
bool WeaponSystem::execute(Action action, Vec2 player, Vec2 point, bool last) {
    using namespace upgrades;
    auto ranks = action.levels;
    if (action.style == Wave || action.style == Ice) {
        float radius = 150 * (1 + (action.style == Wave ? 0.2f : 0.25f) * ranks[1]);
        flashes.push_back({action.style, player, {}, radius, 0});
        for (const auto &ptr : world.getEnemies()) {
            auto &enemy = *ptr;
            if (!enemy.isAlive() || !enemy.getCollider().overlaps({player, radius})) continue;
            bool shatter = action.style == Wave && enemy.effects().frozen > 0;
            hit(enemy, action.damage * (shatter ? 2 : 1));
            if (action.style == Ice) {
                enemy.effects().frozen = (1 + 0.4f * ranks[0]) * (enemy.isBoss() ? 0.25f : 1.f);
                enemy.effects().vulnerability = 0.15f * ranks[2];
                enemy.effects().shards = 2 * ranks[3];
            } else {
                if (shatter) enemy.effects().frozen = 0;
                move(enemy, toward(player, enemy.getPos()), 25 * ranks[2]);
            }
        }
        if (action.style == Wave && last && ranks[3])
            fields.push_back({Wave, player, radius, float(ranks[3]), action.damage * 0.2f});
        return true;
    }
    if (action.style == Thunder) {
        flashes.push_back({Thunder, point, {}, 68, 0});
        for (const auto &ptr : world.getEnemies()) {
            auto &enemy = *ptr;
            if (!enemy.isAlive() || !enemy.getCollider().overlaps({point, 68})) continue;
            hit(enemy, action.damage);
            enemy.effects().stun = 0.25f * ranks[3] * (enemy.isBoss() ? 0.25f : 1.f);
            int jumps = ranks[2] + (enemy.effects().marked > 0 ? 2 : 0);
            if (jumps) arc(enemy.getPos(), 145, jumps, action.damage * 0.35f, 0.8f, enemy.getId());
        }
        return true;
    }
    float range = action.style == Slash ? 150 + 30 * ranks[2] : 280;
    Enemy *target = nearest(player, range);
    if (!target) return false;
    if (action.style == Shot) {
        std::vector<Id> seen;
        for (int i = 0; i <= ranks[0]; ++i) {
            Enemy *enemy = nearest(player, range, seen);
            if (!enemy) break;
            seen.push_back(enemy->getId());
            hit(*enemy, action.damage * (ranks[1] && std::rand() % 10 < ranks[1] ? 2 : 1));
            flashes.push_back({Shot, player, enemy->getPos(), 0, 0, 0.09f});
        }
    } else if (action.style == Chain) {
        flashes.push_back({Chain, player, target->getPos(), 0, 0});
        target->effects().marked = 2;
        hit(*target, action.damage);
        float factor = 0.8f + 0.05f * ranks[2];
        arc(target->getPos(), 160 + 40 * ranks[1], 2 + ranks[0], action.damage * factor, factor,
            target->getId());
    } else if (action.style == Slash) {
        Vec2 d = toward(player, target->getPos());
        float half = (60 + 15 * ranks[0]) * pi / 180;
        flashes.push_back({Slash, player, d, range, half});
        for (const auto &ptr : world.getEnemies()) {
            auto &enemy = *ptr;
            Vec2 u = toward(player, enemy.getPos());
            if (distance(player, enemy.getPos()) <= range + enemy.getCollider().radius &&
                u.x * d.x + u.y * d.y >= std::cos(half))
                hit(enemy, action.damage);
        }
    } else if (action.style == Frost)
        volley(player, target->getPos(), action);
    return true;
}

// Advance automatic fire and apply the equipped weapon using the supplied power.
void WeaponSystem::autoAttack(float dt, Vec2 p, const upgrades::Build &build, float power) {
    using namespace upgrades;
    Style s = build.equipped[Auto];
    auto ranks = build.rank[s];
    orbs.clear();
    boost = std::max(0.f, boost - dt);
    autoTimer -= dt;
    if (s == Orbit) {
        rotation += dt * 2.8f * (1 + 0.25f * ranks[1]) * (boost > 0 ? 2 : 1) / build.tempo();
        for (int i = 0; i < 2 + ranks[0]; ++i) {
            Vec2 orb = offset(p, unit(rotation + 2 * pi * i / (2 + ranks[0])), 92 + 15 * ranks[2]);
            orbs.push_back(orb);
            for (const auto &ptr : world.getEnemies()) {
                auto &enemy = *ptr;
                if (enemy.isAlive() && enemy.effects().orbitDelay <= 0 &&
                    enemy.getCollider().overlaps({orb, 17})) {
                    hit(enemy, 32 * power);
                    enemy.effects().orbitDelay = 0.28f * build.tempo();
                }
            }
        }
    } else if (autoTimer <= 0) {
        Action action{s, ranks, (s == Slash ? 30.f : 18.f) * power};
        if (execute(action, p, p, true)) {
            autoTimer = 0.55f * build.tempo();
            int extra = s == Shot ? ranks[2] : s == Slash ? ranks[1] : 0;
            if (extra) events.push_back({action, p, 0.1f, extra});
        }
    }
}

// Define how a strong attack starts in the supplied weapon system.
struct WeaponSystem::AttackStrategy {
    // Allow cleanup through the common strategy interface.
    virtual ~AttackStrategy() = default;
    // Start an action at the origin and report whether it fired.
    virtual bool cast(WeaponSystem &system, Action action, Vec2 origin) const = 0;
};
// Handle attacks centered on the caster.
struct WeaponSystem::RadialAttack final : AttackStrategy {
    // Apply the initial pulse, queue extra waves and report success.
    bool cast(WeaponSystem &system, Action action, Vec2 origin) const override {
        int extra = action.style == upgrades::Wave ? action.levels[0] : 0;
        system.execute(action, origin, origin, !extra);
        if (extra) {
            action.damage *= 0.6f;
            system.events.push_back({action, origin, 0.3f, extra});
        }
        return true;
    }
};
// Aim projectile attacks at a nearby enemy.
struct WeaponSystem::VolleyAttack final : AttackStrategy {
    // Launch a spread at the nearest target or return false if none is in range.
    bool cast(WeaponSystem &system, Action action, Vec2 origin) const override {
        auto *target = system.nearest(origin, 500);
        if (!target) return false;
        system.volley(origin, target->getPos(), action);
        return true;
    }
};
// Schedule lightning at distinct enemy positions.
struct WeaponSystem::ThunderAttack final : AttackStrategy {
    // Queue repeated strikes and return whether any target was found.
    bool cast(WeaponSystem &system, Action action, Vec2 origin) const override {
        std::vector<Id> seen;
        int targets = 1 + action.levels[0], repeats = 1 + action.levels[1];
        for (int i = 0; i < targets; ++i) {
            auto *target = system.nearest(origin, 500, seen);
            if (!target) break;
            system.events.push_back({action, target->getPos(), 0.3f, repeats});
            seen.push_back(target->getId());
        }
        return !seen.empty();
    }
};
// Place a persistent pull field on a nearby enemy.
struct WeaponSystem::BlackHoleAttack final : AttackStrategy {
    // Create the field at the target or return false if no target is in range.
    bool cast(WeaponSystem &system, Action action, Vec2 origin) const override {
        auto *target = system.nearest(origin, 500);
        if (!target) return false;
        const auto &ranks = action.levels;
        float radius = 160.f + 30 * ranks[1], duration = 1.5f + 0.5f * ranks[2];
        float damage = action.damage * (1 + 0.25f * ranks[3]), pull = 110.f + 40 * ranks[0];
        system.fields.push_back({upgrades::Hole, target->getPos(), radius, duration, damage, 0, pull});
        return true;
    }
};
// Dispatch by attack style and return whether the cast started.
bool WeaponSystem::cast(Action action, Vec2 origin) {
    static const RadialAttack radial;
    static const ThunderAttack thunder;
    static const BlackHoleAttack hole;
    static const VolleyAttack volleyAttack;
    const AttackStrategy *strategy = &volleyAttack;
    switch (action.style) {
    case upgrades::Ice:
    case upgrades::Wave:
        strategy = &radial;
        break;
    case upgrades::Thunder:
        strategy = &thunder;
        break;
    case upgrades::Hole:
        strategy = &hole;
        break;
    default:
        break;
    }
    return strategy->cast(*this, action, origin);
}
