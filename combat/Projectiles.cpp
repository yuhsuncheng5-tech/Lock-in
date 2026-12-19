// Projectile travel and contact effects.

#include "WeaponSystem.h"

// Fire a spread from p toward the target using the action's ranks.
void WeaponSystem::volley(Vec2 p, Vec2 target, Action action) {
    float center = std::atan2(target.y - p.y, target.x - p.x);
    int count = 1 + action.levels[0];
    for (int i = 0; i < count; ++i) {
        // Keep one guaranteed center ray even when the count is even.
        float degrees = (i - (count - 1) * 0.5f) * 10;
        if (count % 2 == 0 && i == count / 2) degrees = 0;
        projectiles.push_back({action, p, unit(center + degrees * pi / 180)});
    }
}

// Return the impact handler for a style, or null for a plain hit.
WeaponSystem::ImpactEffect WeaponSystem::effectFor(Style style) {
    using namespace upgrades;
    switch (style) {
    case Fire:
        return &WeaponSystem::onFire;
    case Gravity:
        return &WeaponSystem::onGravity;
    case Frost:
        return &WeaponSystem::onFrost;
    case Energy:
        return &WeaponSystem::onEnergy;
    case Split:
        return &WeaponSystem::onSplit;
    case Pierce:
        return &WeaponSystem::onPierce;
    case Bounce:
        return &WeaponSystem::onBounce;
    default:
        return nullptr;
    }
}

// Record contact, apply damage and stop the shot unless its handler continues it.
void WeaponSystem::impact(Projectile &projectile, Enemy &enemy) {
    using namespace upgrades;
    auto &action = projectile.skill;
    auto ranks = action.levels;
    projectile.history.push_back(enemy.getId());
    float blast = action.style == Energy && (ranks[1] || ranks[2]) ? 50 + 30 * ranks[1] : 0;
    if (action.style == Energy && enemy.effects().burnTicks > 0) {
        action.damage += enemy.effects().burnTicks * enemy.effects().burnDamage;
        enemy.effects().burnTicks = 0;
        blast = std::max(blast, 85.f);
    }
    flashes.push_back({action.style, projectile.p, projectile.p, blast > 0 ? blast : 45, 0});
    hit(enemy, action.damage);
    auto effect = effectFor(action.style);
    if (!effect || !(this->*effect)(projectile, enemy, blast)) projectile.remaining = 0;
}

// Leave fire at the impact point and return false to consume the shot.
bool WeaponSystem::onFire(Projectile &projectile, Enemy &, float) {
    using namespace upgrades;

    const int radiusRank = projectile.skill.levels[1];
    const int duration = projectile.skill.levels[2];
    const int burnPower = projectile.skill.levels[3];
    const int spreadRank = projectile.skill.levels[4];

    float radius = 85 * (1 + 0.25f * radiusRank);
    for (auto &f : fields)
        if (f.style == Gravity && distance(f.p, projectile.p) <= f.radius) {
            radius *= 1.5f;
            break;
        }
    fields.push_back({Fire, projectile.p, radius, 3.f + duration,
                      projectile.skill.damage * (0.5f + 0.1f * burnPower) / 6, 0, 0, spreadRank});
    for (const auto &ptr : world.getEnemies()) {
        auto &other = *ptr;
        if (other.getCollider().overlaps({projectile.p, radius})) ignite(other, fields.back());
    }

    return false;
}

// Create a pulling field and return false to stop the projectile.
bool WeaponSystem::onGravity(Projectile &projectile, Enemy &, float) {
    using namespace upgrades;

    const int radiusRank = projectile.skill.levels[1];
    const int duration = projectile.skill.levels[2];

    fields.push_back({Gravity, projectile.p, 110.f + 25 * radiusRank, 1.5f + 0.5f * duration, 115});

    return false;
}

// Apply cold effects to the target and return false to stop the shot.
bool WeaponSystem::onFrost(Projectile &projectile, Enemy &enemy, float) {
    using namespace upgrades;

    const int slowRank = projectile.skill.levels[1];
    const int freezeRank = projectile.skill.levels[2];

    enemy.effects().slow = 0.25f + 0.1f * slowRank;
    enemy.effects().slowTime = 2;
    if (freezeRank && ++enemy.effects().frostHits >= 3) {
        enemy.effects().frostHits = 0;
        enemy.effects().frozen = 0.5f * freezeRank * (enemy.isBoss() ? 0.25f : 1.f);
        enemy.effects().vulnerability = 0;
        enemy.effects().shards = 0;
    }

    return false;
}

// Resolve the energy burst using the blast radius and consume the shot.
bool WeaponSystem::onEnergy(Projectile &projectile, Enemy &enemy, float blast) {
    using namespace upgrades;

    const int splash = projectile.skill.levels[2];

    if (blast > 0)
        for (const auto &ptr : world.getEnemies()) {
            auto &other = *ptr;
            if (&other != &enemy && other.getCollider().overlaps({projectile.p, blast}))
                hit(other, projectile.skill.damage * (0.45f + 0.2f * splash));
        }

    return false;
}

// Queue child shots within the split limit and consume the parent.
bool WeaponSystem::onSplit(Projectile &projectile, Enemy &, float) {
    using namespace upgrades;

    const int generations = projectile.skill.levels[1];
    const int childPower = projectile.skill.levels[2];

    if (projectile.depth < 1 + generations) {
        float angle = std::atan2(projectile.dir.y, projectile.dir.x);
        for (float spread : {-0.48f, 0.48f}) {
            Projectile child = projectile;
            child.dir = unit(angle + spread);
            child.remaining = 360;
            child.skill.damage *= 0.6f + 0.1f * childPower;
            ++child.depth;
            children.push_back(std::move(child));
        }
    }

    return false;
}

// Return true if the shot can continue through this target.
bool WeaponSystem::onPierce(Projectile &projectile, Enemy &, float) {
    using namespace upgrades;

    const int penetrations = projectile.skill.levels[1];
    const int gain = projectile.skill.levels[2];
    const int hits = static_cast<int>(projectile.history.size());
    if (hits <= 1 + penetrations) {
        projectile.skill.damage *= 1 + 0.1f * gain;
        return true;
    }

    return false;
}

// Redirect to another eligible target and return whether the shot continues.
bool WeaponSystem::onBounce(Projectile &projectile, Enemy &, float) {
    using namespace upgrades;

    const int bounces = projectile.skill.levels[1];
    const int seekRange = projectile.skill.levels[2];
    const int hits = static_cast<int>(projectile.history.size());
    if (hits <= 1 + bounces) {
        if (auto *next = nearest(projectile.p, 210 + 50 * seekRange, projectile.history)) {
            projectile.dir = toward(projectile.p, next->getPos());
            projectile.remaining = 400;
            return true;
        }
    }

    return false;
}

// Sweep shots over dt seconds, resolve first contacts and merge new shots.
void WeaponSystem::updateProjectiles(float dt) {
    for (auto &projectile : projectiles) {
        float step = std::min(600 * dt, projectile.remaining);
        Enemy *first = nullptr;
        // Sweep the entire step against each expanded circle, keeping the first contact.
        for (const auto &ptr : world.getEnemies()) {
            auto &enemy = *ptr;
            if (!enemy.isAlive() || std::find(projectile.history.begin(), projectile.history.end(),
                                              enemy.getId()) != projectile.history.end())
                continue;
            float dx = enemy.getPos().x - projectile.p.x, dy = enemy.getPos().y - projectile.p.y;
            float along = dx * projectile.dir.x + dy * projectile.dir.y;
            float side = dx * projectile.dir.y - dy * projectile.dir.x,
                  r = enemy.getCollider().radius + projectile.radius();
            if (std::abs(side) > r) continue;
            float half = std::sqrt(std::max(0.f, r * r - side * side));
            if (along + half < 0 || along - half > step) continue;
            step = std::max(0.f, along - half);
            first = &enemy;
        }
        projectile.p = offset(projectile.p, projectile.dir, step);
        projectile.remaining -= step;
        if (first) impact(projectile, *first);
    }
    // Remove shots that stopped on impact or ran out of range.
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                                     [](auto &projectile) { return projectile.remaining <= 0; }),
                      projectiles.end());
    for (auto &child : children)
        projectiles.push_back(std::move(child));
    children.clear();
}
