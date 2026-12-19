// Attack data, targeting helpers and weapon interface.

#pragma once
#include "UpgradeSystem.h"
#include "WaveSpawner.h"
#include <cmath>
#include <cstdlib>

// One instance per run. Actions copy their ranks so swapping cannot rewrite a live attack.
// Manage active attacks and their timers for one combat world.
class WeaponSystem {
    using Style = upgrades::Style;
    using Levels = upgrades::Levels;
    using Id = std::uint64_t;
    // Snapshot attack style, ranks and damage at cast time.
    struct Action {
        Style style;
        Levels levels;
        float damage;
    };
    // Track a shot's path, remaining range, split depth and previous targets.
    struct Projectile {
        Action skill;
        Vec2 p, dir;
        float remaining = 650;
        int depth = 0;
        std::vector<Id> history{};
        // Return the collision radius after applying the shot's size upgrade.
        float radius() const {
            int sizeRank = skill.levels[skill.style == upgrades::Fire ? 5 : 3];
            return 9 * (1 + 0.25f * sizeRank);
        }
    };
    // Store a timed area with damage, pull and spread parameters.
    struct Field {
        Style style;
        Vec2 p;
        float radius, life, power;
        float tick = 0;
        float pull = 0;
        int spread = 0;
    };
    // Schedule a delayed cast or repeated attack at a world position.
    struct Event {
        Action skill;
        Vec2 p;
        float delay;
        int repeats;
    };
    // Describe a short-lived visual effect between two positions.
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
    // Return point p shifted along d by the given amount.
    static Vec2 offset(Vec2 p, Vec2 d, float amount) { return {p.x + d.x * amount, p.y + d.y * amount}; }
    // Convert an angle in radians to a unit vector.
    static Vec2 unit(float angle) { return {std::cos(angle), std::sin(angle)}; }
    // Return the straight-line distance between two points.
    static float distance(Vec2 a, Vec2 b) { return std::hypot(a.x - b.x, a.y - b.y); }
    // Return a unit direction from a to b, defaulting right for coincident points.
    static Vec2 toward(Vec2 a, Vec2 b) {
        float d = distance(a, b);
        return d > 0.001f ? Vec2{(b.x - a.x) / d, (b.y - a.y) / d} : Vec2{1, 0};
    }
    // Remove entries whose remaining lifetime is effectively zero.
    template <class T> static void expire(std::vector<T> &items) {
        // Discard effects whose lifetime has elapsed.
        items.erase(
            std::remove_if(items.begin(), items.end(), [](auto &item) { return item.life <= 0.00001f; }),
            items.end());
    }
    // Return the closest live enemy in range outside the skip list, or null.
    Enemy *nearest(Vec2 p, float range, const std::vector<Id> &skip = {});
    // Apply damage and queue any burn or frost effects triggered by a kill.
    void hit(Enemy &enemy, float damage);
    // Push the enemy along dir with reduced displacement for bosses.
    void move(Enemy &enemy, Vec2 dir, float amount);
    // Fire a spread from p toward the target using the action's ranks.
    void volley(Vec2 p, Vec2 target, Action action);
    // Start a field burn on a living enemy if it is not already burning.
    void ignite(Enemy &enemy, const Field &f);
    // Return true to keep the projectile flying after contact.
    using ImpactEffect = bool (WeaponSystem::*)(Projectile &, Enemy &, float);
    // Return the impact handler for a style, or null for a plain hit.
    static ImpactEffect effectFor(Style style);
    // Record contact, apply damage and stop the shot unless its handler continues it.
    void impact(Projectile &projectile, Enemy &enemy);
    // Leave fire at the impact point and return false to consume the shot.
    bool onFire(Projectile &projectile, Enemy &, float);
    // Create a pulling field and return false to stop the projectile.
    bool onGravity(Projectile &projectile, Enemy &, float);
    // Apply cold effects to the target and return false to stop the shot.
    bool onFrost(Projectile &projectile, Enemy &enemy, float);
    // Resolve the energy burst using the blast radius and consume the shot.
    bool onEnergy(Projectile &projectile, Enemy &enemy, float blast);
    // Queue child shots within the split limit and consume the parent.
    bool onSplit(Projectile &projectile, Enemy &, float);
    // Return true if the shot can continue through this target.
    bool onPierce(Projectile &projectile, Enemy &, float);
    // Redirect to another eligible target and return whether the shot continues.
    bool onBounce(Projectile &projectile, Enemy &, float);
    // Sweep shots over dt seconds, resolve first contacts and merge new shots.
    void updateProjectiles(float dt);
    // Tick burns and area effects for dt seconds and discard expired fields.
    void updateFields(float dt);

    // Chain damage through nearby targets, scaling each jump and skipping the supplied ID.
    void arc(Vec2 p, float range, int count, float damage, float factor, Id skip = 0);
    // Resolve one attack step at the player or target point and report success.
    bool execute(Action action, Vec2 player, Vec2 point, bool last);
    struct AttackStrategy;
    struct RadialAttack;
    struct VolleyAttack;
    struct ThunderAttack;
    struct BlackHoleAttack;
    // Dispatch by attack style and return whether the cast started.
    bool cast(Action action, Vec2 p);
    // Advance automatic fire and apply the equipped weapon using the supplied power.
    void autoAttack(float dt, Vec2 p, const upgrades::Build &build, float power);

  public:
    // Bind weapons to the supplied world without taking ownership.
    explicit WeaponSystem(WaveSpawner &w) : world(w) {}
    // Return the effective range of the equipped automatic weapon.
    static float autoRange(const upgrades::Build &build);
    // Clear active attacks, timers and combo progress for a new stage.
    void reset();
    // Clear the yellow bonus and perfect streak after a miss.
    void miss() {
        primed = false;
        streak = 0;
    }
    // Return whether a yellow hit primed the next perfect attack.
    bool readyCombo() const { return primed; }
    // Return the number of active shots.
    size_t projectileCount() const { return projectiles.size(); }
    // Return the current perfect streak modulo three.
    int perfectCount() const { return streak; }
    // Try the green or yellow attack with the permanent damage factor. Return false on failed cast.
    bool strong(bool perfect, Vec2 p, const upgrades::Build &build, float meta);
    // Step delayed attacks, automatic fire and active effects for dt seconds.
    void update(float dt, Vec2 p, const upgrades::Build &build, float meta);

    // Draw persistent weapon effects beneath the actors.
    void drawGround() const;
    // Draw shots, orbiting weapons and hit flashes above the ground.
    void draw() const;
};
