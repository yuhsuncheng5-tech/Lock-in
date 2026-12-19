// Enemy construction, attack decisions and visual telegraphs.

#include <stdexcept>
#include "Enemy.h"
#include "SpriteAssets.h"
#include <cmath>
#include <algorithm>

// Keep file-specific constants and helpers private.
namespace {
constexpr float normalWindup = 0.275f;
constexpr float bossWindup = 0.35f;
constexpr float strikeDuration = 0.09f;
constexpr float recoveryDuration = 0.35f;

// 衝刺怪、遠程法師與 Boss 技能參數
constexpr float chargerTriggerRange = 260.0f;
constexpr float chargerChargeTime = 0.75f;
constexpr float chargerDashTime = 0.35f;
constexpr float chargerDashSpeed = 520.0f;
constexpr float chargerRecoverTime = 0.90f;

constexpr float rangedAttackRange = 360.0f;
constexpr float rangedCastTime = 0.75f;
constexpr float rangedRecoverTime = 0.65f;

constexpr float bossAoeRadius = 175.0f;
constexpr float bossAoeChargeTime = 0.95f;

// A floating crystal eye with six orbiting facets. The eye tracks the cast direction.
// Draw the turret eye from facing, size, animation time, charge and hit state.
void drawCrystalEye(Vec2 center, Vec2 aim, float r, float time, float charge, bool hit) {
    const auto ink = al_map_rgb(24, 14, 46);
    const auto light = hit ? al_map_rgb(255, 255, 255) : al_map_rgb(220, 175, 255);
    const auto violet = al_map_rgb(139, 73, 222);
    const auto dark = al_map_rgb(73, 40, 135);
    const float x = center.x, y = center.y;
    al_draw_filled_circle(x, y, r * 0.78f, ink);
    for (int i = 0; i < 6; ++i) {
        float angle = i * ALLEGRO_PI / 3 + time * 0.45f + charge * 0.7f;
        float dx = std::cos(angle) * r, dy = std::sin(angle) * r;
        float orbit = 0.78f + charge * 0.15f;
        float cx = x + orbit * dx, cy = y + orbit * dy;
        float tipX = cx + dx * 0.26f, tipY = cy + dy * 0.26f;
        float baseX = cx - dx * 0.18f, baseY = cy - dy * 0.18f;
        al_draw_filled_triangle(tipX, tipY, cx - dy * 0.32f, cy + dx * 0.32f, baseX, baseY, violet);
        al_draw_filled_triangle(tipX, tipY, cx + dy * 0.32f, cy - dx * 0.32f, baseX, baseY, light);
    }
    al_draw_filled_circle(x, y, r * 0.54f, dark);
    al_draw_circle(x, y, r * 0.54f, violet, 2);
    float eyeX = x + aim.x * r * 0.16f, eyeY = y + aim.y * r * 0.16f;
    al_draw_filled_circle(eyeX, eyeY, r * (0.32f + charge * 0.14f), hit ? light : al_map_rgb(100, 244, 255));
    al_draw_filled_ellipse(eyeX, eyeY, r * 0.10f, r * 0.25f, ink);
    al_draw_filled_circle(eyeX - 2, eyeY - 3, 2, al_map_rgb(255, 255, 255));
}
} // namespace

// Create and return the requested enemy at spawn with scaled HP.
std::unique_ptr<Enemy> makeEnemy(EnemyType type, Vec2 spawn, float hpScale) {
    switch (type) {
    case EnemyType::NORMAL:
        return std::make_unique<Slime>(spawn, hpScale);
    case EnemyType::TANK:
        return std::make_unique<Tank>(spawn, hpScale);
    case EnemyType::CHARGER:
        return std::make_unique<Charger>(spawn, hpScale);
    case EnemyType::RANGED:
        return std::make_unique<CrystalTurret>(spawn, hpScale);
    case EnemyType::BOSS:
        return std::make_unique<Boss>(spawn, hpScale);
    }
    throw std::invalid_argument("Unknown enemy type");
}
// Set the Slime spawn position, scaled HP and combat stats.
Slime::Slime(Vec2 spawn, float hpScale) : Enemy(EnemyType::NORMAL, spawn) {
    radius = 16.0f;
    speed = 95.0f;
    hp = maxHp = 30.0f * hpScale * 2;
    contactDamage = 10.0f * 2;
    expReward = 10;
}
// Set the Tank spawn position, scaled HP and combat stats.
Tank::Tank(Vec2 spawn, float hpScale) : Enemy(EnemyType::TANK, spawn) {
    radius = 26.0f;
    speed = 55.0f;
    hp = maxHp = 110.0f * hpScale * 2;
    contactDamage = 20.0f * 2;
    expReward = 35;
}
// Set the Charger spawn position, scaled HP and combat stats.
Charger::Charger(Vec2 spawn, float hpScale) : Enemy(EnemyType::CHARGER, spawn) {
    radius = 37.5f;
    speed = 105.0f;
    hp = maxHp = 36.0f * hpScale * 2;
    contactDamage = 14.0f * 2;
    expReward = 22;
    skillCooldown = 1.0f;
}
// Set the CrystalTurret spawn position, scaled HP and combat stats.
CrystalTurret::CrystalTurret(Vec2 spawn, float hpScale) : Enemy(EnemyType::RANGED, spawn) {
    radius = 22.5f;
    speed = 82.0f;
    hp = maxHp = 26.0f * hpScale * 2;
    contactDamage = 6.0f * 2;
    expReward = 24;
    skillCooldown = 1.1f;
}
// Set the Boss spawn position, scaled HP and combat stats.
Boss::Boss(Vec2 spawn, float hpScale) : Enemy(EnemyType::BOSS, spawn) {
    radius = 46.0f;
    speed = 80.0f;
    hp = maxHp = 1800.0f * hpScale * 2;
    contactDamage = 30.0f * 2;
    expReward = 500;
    skillCooldown = 2.0f;
}
// Move by delta and clamp the enemy to the world bounds.
void Enemy::displace(Vec2 delta, float width, float height) {
    pos.x = std::clamp(pos.x + delta.x, radius, width - radius);
    pos.y = std::clamp(pos.y + delta.y, radius, height - radius);
}
// Return the boss phase based on remaining HP.
int Boss::getBossPhase() const {
    if (type != EnemyType::BOSS || maxHp <= 0.0f) return 1;
    float ratio = hp / maxHp;
    if (ratio <= 0.30f) return 3; // 第三階段：狂暴震地 + 高速追蹤
    if (ratio <= 0.60f) return 2; // 第二階段：預警線衝刺突進
    return 1;                     // 第一階段：基礎追蹤與近戰揮擊
}

// Switch AI state and initialize its duration and hit tracking.
void Enemy::enterState(EnemyAIState nextState, float duration) {
    aiState = nextState;
    stateTimer = duration;
    stateMaxDuration = duration;
    hasHitThisAction = false;
}

// Write the pending shot origin and direction once, returning false if none is ready.
bool Enemy::consumeProjectileRequest(Vec2 &outOrigin, Vec2 &outDir) {
    if (!pendingProjectile) return false;
    pendingProjectile = false;
    outOrigin = {pos.x + actionDirection.x * (radius + 8.0f), pos.y + actionDirection.y * (radius + 8.0f)};
    outDir = actionDirection;
    return true;
}

// Step the AI using the player snapshot and return damage dealt to the player.
float Enemy::update(float dt, const PlayerSnapshot &player) {

    if (!status.advance(dt)) return 0;
    if (hitFlashTimer > 0.0f) {
        hitFlashTimer = std::max(0.0f, hitFlashTimer - dt);
    }
    if (skillCooldown > 0.0f) {
        skillCooldown = std::max(0.0f, skillCooldown - dt);
    }

    if (!isAlive() || !player.isAlive) return 0.0f;
    // Keep idle/recovery animation advancing even while movement is paused.
    if (aiState != EnemyAIState::CHASE && aiState != EnemyAIState::DASH) animationTime += dt;

    float dx = player.pos.x - pos.x;
    float dy = player.pos.y - pos.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    Vec2 dirToPlayer = (dist > 0.001f) ? Vec2{dx / dist, dy / dist} : Vec2{1.0f, 0.0f};
    // Track the player visually even while the attack warning and dash path stay locked.
    facing = spriteDirection(dx, dy, facing);

    // --- 狀態 1：近戰揮擊前搖 (WINDUP) ---
    if (aiState == EnemyAIState::WINDUP) {
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            enterState(EnemyAIState::STRIKE, strikeDuration);
            CircleCollider strike{
                {pos.x + actionDirection.x * (radius + 14.0f), pos.y + actionDirection.y * (radius + 14.0f)},
                radius + 10.0f};
            return strike.overlaps({player.pos, player.radius}) ? contactDamage : 0.0f;
        }
        return 0.0f;
    }

    // --- 狀態 2：近戰揮擊判定 (STRIKE) ---
    if (aiState == EnemyAIState::STRIKE) {
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            enterState(EnemyAIState::RECOVER, recoveryDuration);
        }
        return 0.0f;
    }

    // --- 狀態 3：衝刺蓄力預警 (CHARGE) ---
    if (aiState == EnemyAIState::CHARGE) {
        stateTimer -= dt;
        if (stateTimer > stateMaxDuration * 0.35f) {
            actionDirection = dirToPlayer;
        }
        if (stateTimer <= 0.0f) {
            float dashTime = (type == EnemyType::BOSS) ? 0.45f : chargerDashTime;
            enterState(EnemyAIState::DASH, dashTime);
        }
        return 0.0f;
    }

    // --- 狀態 4：高速衝刺突進 (DASH) ---
    if (aiState == EnemyAIState::DASH) {
        stateTimer -= dt;
        animationTime += dt * 2.5f;
        float dashSpd = (type == EnemyType::BOSS) ? 580.0f : chargerDashSpeed;
        pos.x += actionDirection.x * dashSpd * dt;
        pos.y += actionDirection.y * dashSpd * dt;

        pos.x = std::clamp(pos.x, radius, 2400.0f - radius);
        pos.y = std::clamp(pos.y, radius, 2400.0f - radius);

        float dmg = 0.0f;
        if (!hasHitThisAction && getCollider().overlaps({player.pos, player.radius})) {
            hasHitThisAction = true;
            dmg = contactDamage * 1.25f;
        }

        if (stateTimer <= 0.0f) {
            skillCooldown = (type == EnemyType::BOSS) ? 3.2f : 2.2f;
            enterState(EnemyAIState::RECOVER, (type == EnemyType::BOSS) ? 0.65f : chargerRecoverTime);
        }
        return dmg;
    }

    // --- 狀態 5：遠程法師施法蓄力 (CAST) ---
    if (aiState == EnemyAIState::CAST) {
        stateTimer -= dt;
        actionDirection = dirToPlayer;
        if (stateTimer <= 0.0f) {
            pendingProjectile = true;
            skillCooldown = 2.1f;
            enterState(EnemyAIState::RECOVER, rangedRecoverTime);
        }
        return 0.0f;
    }

    // --- 狀態 6：Boss 範圍震地蓄力 (AOE_CHARGE) ---
    if (aiState == EnemyAIState::AOE_CHARGE) {
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            skillCooldown = 3.0f;
            enterState(EnemyAIState::RECOVER, 0.70f);
            CircleCollider aoeCollider{pos, bossAoeRadius};
            return aoeCollider.overlaps({player.pos, player.radius}) ? contactDamage * 1.4f : 0.0f;
        }
        return 0.0f;
    }

    // --- 狀態 7：攻擊後硬直恢復 (RECOVER) ---
    if (aiState == EnemyAIState::RECOVER) {
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            enterState(EnemyAIState::CHASE, 0.0f);
        }
        return 0.0f;
    }

    // --- 狀態 8：追蹤玩家與技能觸發判斷 (CHASE) ---

    if (trySkill(dt, dist, dirToPlayer)) return 0;
    // D. 進入近戰距離 -> 切換至近戰前搖
    if (type != EnemyType::RANGED && dist <= radius + player.radius + 28.0f) {
        actionDirection = dirToPlayer;
        float windup = (type == EnemyType::BOSS) ? bossWindup : normalWindup;
        enterState(EnemyAIState::WINDUP, windup);
        return 0.0f;
    }

    // E. 一般追蹤移動
    if (dist > 0.001f) {
        animationTime += dt;
        if (type == EnemyType::RANGED) actionDirection = dirToPlayer;
        float currentSpeed = speed;
        if (type == EnemyType::BOSS && getBossPhase() == 3) {
            currentSpeed *= 1.35f;
        }
        pos.x += dirToPlayer.x * currentSpeed * dt;
        pos.y += dirToPlayer.y * currentSpeed * dt;
    }

    return 0.0f;
}

// Begin a dash windup if ready and in range, returning true when started.
bool Charger::trySkill(float, float dist, Vec2 dirToPlayer) {
    // A. 衝刺怪進入射程且冷卻完畢 -> 切換至蓄力預警
    if (skillCooldown <= 0.0f && dist <= chargerTriggerRange) {
        actionDirection = dirToPlayer;
        enterState(EnemyAIState::CHARGE, chargerChargeTime);
        return true;
    }

    return false;
}
// Handle ranged combat and return false outside casting range.
bool CrystalTurret::trySkill(float dt, float dist, Vec2 dirToPlayer) {
    // B. 遠程法師進入施法射程
    if (dist <= rangedAttackRange) {
        animationTime += dt;
        actionDirection = dirToPlayer;
        if (skillCooldown <= 0.0f) {
            enterState(EnemyAIState::CAST, rangedCastTime);
        } else if (dist < 170.0f) {
            // 若玩家貼太近且施法還在冷卻，緩慢往後拉開距離
            pos.x = std::clamp(pos.x - dirToPlayer.x * speed * 0.75f * dt, radius, 2400.0f - radius);
            pos.y = std::clamp(pos.y - dirToPlayer.y * speed * 0.75f * dt, radius, 2400.0f - radius);
        }
        return true;
    }

    return false;
}
// Start a phase-specific dash or slam and return whether it began.
bool Boss::trySkill(float, float dist, Vec2 dirToPlayer) {
    // C. Boss 依階段觸發專屬技能
    if (skillCooldown <= 0.0f) {
        int phase = getBossPhase();
        if (phase == 2 && dist <= 420.0f) {
            actionDirection = dirToPlayer;
            enterState(EnemyAIState::CHARGE, 0.85f);
            return true;
        } else if (phase == 3 && dist <= bossAoeRadius + 40.0f) {
            enterState(EnemyAIState::AOE_CHARGE, bossAoeChargeTime);
            return true;
        }
    }

    return false;
}
// Draw the crystal eye using cast progress and report success.
bool CrystalTurret::drawBody(const SpriteAssets &, float, float, float castProgress) const {
    drawCrystalEye(pos, actionDirection, radius, animationTime, castProgress, hitFlashTimer > 0.0f);

    return true;
}
// Draw the slime action frame and report whether a sprite was available.
bool Slime::drawBody(const SpriteAssets &spriteAssets, float drawX, float drawY, float charge) const {
    SpriteAssets::SlimeAction action = SpriteAssets::IDLE;
    int frame = 0;
    if (aiState == EnemyAIState::WINDUP) {
        action = SpriteAssets::ATTACK;
        frame = std::min(4, static_cast<int>((normalWindup - stateTimer) / normalWindup * 5.0f));
    } else if (aiState == EnemyAIState::STRIKE) {
        action = SpriteAssets::ATTACK;
        frame = 5 + std::min(4, static_cast<int>((strikeDuration - stateTimer) / strikeDuration * 5.0f));
    } else if (hitFlashTimer > 0.0f) {
        action = SpriteAssets::HURT;
        frame = std::min(4, static_cast<int>((0.25f - hitFlashTimer) / 0.25f * 5.0f));
    } else if (aiState == EnemyAIState::CHASE) {
        action = SpriteAssets::WALK;
        frame = static_cast<int>(animationTime * 10.0f) % 8;
    } else {
        frame = static_cast<int>(animationTime * 6.0f) % 6;
    }
    return spriteAssets.drawSlime(action, facing, frame, drawX, drawY, radius * 6.0f) ||
           Enemy::drawBody(spriteAssets, drawX, drawY, charge);
}
// Draw the selected sprite and return whether a fallback can be skipped.
bool Enemy::drawBody(const SpriteAssets &spriteAssets, float drawX, float drawY, float) const {
    return spriteAssets.drawAsset(type == EnemyType::CHARGER ? SpriteAssets::Skeleton : SpriteAssets::Monster,
                                  facing, animationTime, drawX, drawY, radius * 3.0f,
                                  aiState == EnemyAIState::CHASE || aiState == EnemyAIState::DASH);
}
// Draw the body, attack warnings and HP bar using shared sprites.
void Enemy::draw(const SpriteAssets &spriteAssets) const {
    if (!isAlive()) return;

    // 1. 繪製衝刺預警線（CHARGE 狀態）
    if (aiState == EnemyAIState::CHARGE && stateMaxDuration > 0.0f) {
        float progress = 1.0f - (stateTimer / stateMaxDuration);
        float dashSpd = (type == EnemyType::BOSS) ? 580.0f : chargerDashSpeed;
        float dashTime = (type == EnemyType::BOSS) ? 0.45f : chargerDashTime;
        float lineLen = dashSpd * dashTime;

        Vec2 endPos{pos.x + actionDirection.x * lineLen, pos.y + actionDirection.y * lineLen};

        ALLEGRO_COLOR warnColor = al_map_rgba(255, static_cast<unsigned char>(60 + 140 * progress), 50, 190);
        al_draw_line(pos.x, pos.y, endPos.x, endPos.y, warnColor, 2.0f + progress * 4.0f);
        al_draw_circle(endPos.x, endPos.y, radius * 0.6f, warnColor, 2.0f);
    }

    float castProgress = 0.0f;
    if (aiState == EnemyAIState::CAST && stateMaxDuration > 0.0f) {
        castProgress = 1.0f - (stateTimer / stateMaxDuration);
        Vec2 orbPos{pos.x + actionDirection.x * (radius + 8.0f), pos.y + actionDirection.y * (radius + 8.0f)};
        al_draw_line(orbPos.x, orbPos.y, orbPos.x + actionDirection.x * 160.0f,
                     orbPos.y + actionDirection.y * 160.0f, al_map_rgba(180, 90, 255, 130), 1.5f);
        al_draw_filled_circle(orbPos.x, orbPos.y, 3.0f + 6.0f * castProgress, al_map_rgb(195, 110, 255));
        al_draw_circle(pos.x, pos.y, radius + 10.5f * (1.0f - castProgress), al_map_rgb(175, 85, 255), 2.0f);
    }

    // 2. 繪製 Boss 範圍震地預警圈（AOE_CHARGE 狀態）
    if (aiState == EnemyAIState::AOE_CHARGE && stateMaxDuration > 0.0f) {
        float progress = 1.0f - (stateTimer / stateMaxDuration);
        al_draw_filled_circle(pos.x, pos.y, bossAoeRadius * progress, al_map_rgba(255, 45, 45, 55));
        al_draw_circle(pos.x, pos.y, bossAoeRadius, al_map_rgb(255, 70, 70), 3.0f);
    }

    // 3. 決定怪物主體顏色
    ALLEGRO_COLOR bodyColor;
    switch (type) {
    case EnemyType::NORMAL:
        bodyColor = al_map_rgb(220, 75, 75);
        break; // 紅色
    case EnemyType::TANK:
        bodyColor = al_map_rgb(130, 80, 190);
        break; // 紫色
    case EnemyType::CHARGER:
        bodyColor = al_map_rgb(255, 115, 30);
        break; // 亮橘色衝刺怪
    case EnemyType::RANGED:
        bodyColor = al_map_rgb(75, 185, 235);
        break; // 奧術藍法師怪
    case EnemyType::BOSS:
        if (getBossPhase() == 3)
            bodyColor = al_map_rgb(255, 20, 80);
        else if (getBossPhase() == 2)
            bodyColor = al_map_rgb(220, 60, 20);
        else
            bodyColor = al_map_rgb(185, 25, 45);
        break;
    }

    if (hitFlashTimer > 0.0f) {
        bodyColor = al_map_rgb(255, 255, 255);
    } else if (aiState == EnemyAIState::RECOVER) {
        bodyColor = al_map_rgb(120, 130, 145);
    }

    float poseOffset = (aiState == EnemyAIState::WINDUP || aiState == EnemyAIState::CHARGE) ? -6.0f
                       : (aiState == EnemyAIState::STRIKE || aiState == EnemyAIState::DASH) ? 12.0f
                                                                                            : 0.0f;
    float drawX = pos.x + actionDirection.x * poseOffset;
    float drawY = pos.y + actionDirection.y * poseOffset;

    if (aiState == EnemyAIState::WINDUP || aiState == EnemyAIState::STRIKE) {
        float x = pos.x + actionDirection.x * (radius + 14.0f);
        float y = pos.y + actionDirection.y * (radius + 14.0f);
        ALLEGRO_COLOR color =
            (aiState == EnemyAIState::WINDUP) ? al_map_rgb(240, 100, 70) : al_map_rgb(255, 220, 120);
        al_draw_circle(x, y, radius + 10.0f, color, (aiState == EnemyAIState::WINDUP) ? 2.0f : 4.0f);
    }

    bool drawn = drawBody(spriteAssets, drawX, drawY, castProgress);
    if (!drawn) {
        al_draw_filled_circle(drawX, drawY, radius, bodyColor);
        al_draw_circle(drawX, drawY, radius, al_map_rgb(255, 255, 255),
                       (type == EnemyType::BOSS) ? 3.0f : 1.5f);
    } else if (hitFlashTimer > 0.0f) {
        al_draw_circle(drawX, drawY, radius * 1.15f, al_map_rgb(255, 255, 255), 2.0f);
    }

    // Both rings originally measured 20 px around a 15 px collider.
    float ringRadius = radius;
    if (type == EnemyType::CHARGER || type == EnemyType::RANGED) {
        ringRadius = radius * (20.0f / 15.0f);
        auto color = type == EnemyType::CHARGER ? al_map_rgb(255, 160, 45) : al_map_rgb(165, 95, 255);
        al_draw_circle(pos.x, pos.y, ringRadius, color, 2.0f);
    }
    if (drawn && type == EnemyType::BOSS && getBossPhase() > 1)
        al_draw_circle(pos.x, pos.y, radius + 7.0f,
                       getBossPhase() == 3 ? al_map_rgb(255, 45, 95) : al_map_rgb(255, 140, 35), 3.0f);

    if (status.frozen > 0 || status.slowTime > 0 || status.stun > 0)
        al_draw_circle(pos.x, pos.y, radius + 3, al_map_rgb(115, 225, 255), status.frozen > 0 ? 4 : 2);
    if (status.burnTicks > 0) {
        for (int i = -1; i <= 1; ++i) {
            float x = pos.x + i * 7, y = pos.y - radius * 0.6f;
            float rise = 12 + 5 * std::sin(status.burnNext * 16 + i * 2);
            al_draw_filled_triangle(x - 5, y, x + 5, y, x + 2, y - rise, al_map_rgb(255, 89, 25));
            al_draw_filled_circle(x, y, 3, al_map_rgb(255, 215, 55));
        }
    }
    // 4. 血條顯示
    if (type == EnemyType::BOSS || hp < maxHp) {
        float barWidth = radius * 2.2f;
        float barHeight = (type == EnemyType::BOSS) ? 8.0f : 5.0f;
        float barX = pos.x - barWidth * 0.5f;
        float barY = pos.y - ringRadius - 12.0f;
        float hpRatio = std::max(0.0f, hp / maxHp);

        al_draw_filled_rectangle(barX, barY, barX + barWidth, barY + barHeight, al_map_rgb(40, 40, 40));
        al_draw_filled_rectangle(barX, barY, barX + barWidth * hpRatio, barY + barHeight,
                                 al_map_rgb(230, 55, 55));

        if (type == EnemyType::BOSS) {
            al_draw_line(barX + barWidth * 0.6f, barY, barX + barWidth * 0.6f, barY + barHeight,
                         al_map_rgb(255, 255, 255), 1.5f);
            al_draw_line(barX + barWidth * 0.3f, barY, barX + barWidth * 0.3f, barY + barHeight,
                         al_map_rgb(255, 255, 255), 1.5f);
        }
    }
}

// Subtract incoming damage and return true on a killing hit.
bool Enemy::takeDamage(float amount) {
    if (!isAlive()) return false;

    hp -= amount;
    hitFlashTimer = 0.25f;

    if (hp <= 0.0f) {
        hp = 0.0f;
        return true;
    }
    return false;
}
