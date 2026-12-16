#pragma once
#include "UpgradeSystem.h"
#include "WaveSpawner.h"
#include <cmath>
#include <cstdlib>

// One instance per run. Actions copy their ranks so swapping cannot rewrite a live attack.
class WeaponSystem {
    using Style = upgrades::Style;
    using Levels = upgrades::Levels;
    using Id = std::uint64_t;
    struct Action {
        Style style;
        Levels levels;
        float damage;
    };
    struct Projectile {
        Action skill;
        Vec2 p, dir;
        float remaining = 650;
        int depth = 0;
        std::vector<Id> history{};
        float radius() const {
            int sizeRank = skill.levels[skill.style == upgrades::Fire ? 5 : 3];
            return 9 * (1 + 0.25f * sizeRank);
        }
    };
    struct Field {
        Style style;
        Vec2 p;
        float radius, life, power;
        float tick = 0;
        float pull = 0;
        int spread = 0;
    };
    struct Event {
        Action skill;
        Vec2 p;
        float delay;
        int repeats;
    };
    struct Flash {
        Style style;
        Vec2 p, end;
        float radius, angle, life = 0.24f;
    };
    WaveSpawner &world;
    std::vector<Projectile> projectiles, children;
    std::vector<Field> fields;
    std::vector<Field> embers;
    std::vector<Event> events;
    std::vector<Flash> flashes;
    std::vector<Vec2> orbs;
    float autoTimer = 0, rotation = 0, boost = 0;
    bool primed = false;
    int streak = 0;
    static constexpr float pi = 3.14159265f;
    static Vec2 offset(Vec2 p, Vec2 d, float amount) { return {p.x + d.x * amount, p.y + d.y * amount}; }
    static Vec2 unit(float angle) { return {std::cos(angle), std::sin(angle)}; }
    static float distance(Vec2 a, Vec2 b) { return std::hypot(a.x - b.x, a.y - b.y); }
    static Vec2 toward(Vec2 a, Vec2 b) {
        float d = distance(a, b);
        return d > 0.001f ? Vec2{(b.x - a.x) / d, (b.y - a.y) / d} : Vec2{1, 0};
    }
    template <class T> static void expire(std::vector<T> &items) {
        items.erase(
            std::remove_if(items.begin(), items.end(), [](auto &item) { return item.life <= 0.00001f; }),
            items.end());
    }
    Enemy *nearest(Vec2 p, float range, const std::vector<Id> &skip = {});
    void hit(Enemy &enemy, float damage);
    void move(Enemy &enemy, Vec2 dir, float amount);
    void volley(Vec2 p, Vec2 target, Action action);
    void ignite(Enemy &enemy, const Field &f);
    // Return true to keep the projectile flying after contact.
    using ImpactEffect = bool (WeaponSystem::*)(Projectile &, Enemy &, float);
    static ImpactEffect effectFor(Style style);
    void impact(Projectile &projectile, Enemy &enemy);
    bool onFire(Projectile &projectile, Enemy &, float);
    bool onGravity(Projectile &projectile, Enemy &, float);
    bool onFrost(Projectile &projectile, Enemy &enemy, float);
    bool onEnergy(Projectile &projectile, Enemy &enemy, float blast);
    bool onSplit(Projectile &projectile, Enemy &, float);
    bool onPierce(Projectile &projectile, Enemy &, float);
    bool onBounce(Projectile &projectile, Enemy &, float);
    void updateProjectiles(float dt);
    void updateFields(float dt);

    void arc(Vec2 p, float range, int count, float damage, float factor, Id skip = 0);
    bool execute(Action action, Vec2 player, Vec2 point, bool last);
    struct AttackStrategy;
    struct RadialAttack;
    struct VolleyAttack;
    struct ThunderAttack;
    struct BlackHoleAttack;
    bool cast(Action action, Vec2 p);
    void autoAttack(float dt, Vec2 p, const upgrades::Build &build, float power);

  public:
    explicit WeaponSystem(WaveSpawner &w) : world(w) {}
    static float autoRange(const upgrades::Build &build);
    void reset();
    void miss() {
        primed = false;
        streak = 0;
    }
    bool readyCombo() const { return primed; }
    size_t projectileCount() const { return projectiles.size(); }
    int perfectCount() const { return streak; }
    bool strong(bool perfect, Vec2 p, const upgrades::Build &build, float meta);
    void update(float dt, Vec2 p, const upgrades::Build &build, float meta);

    void drawGround() const;
    void draw() const;
};
