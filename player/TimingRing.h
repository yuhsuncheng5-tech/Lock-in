#pragma once
#include "CombatInterface.h"
#include <allegro5/allegro_font.h>
class TimingRing {
  public:
    enum class Result { Perfect, Good, Miss, NoTarget };
    bool ready() const { return strongCooldown <= 0 && missTimer <= 0; }
    bool slowed() const { return slowDebuffTimer > 0; }
    void slow() { slowDebuffTimer = 3.5f; }
    void update(float dt);
    Result judge(float tolerance) const;
    void resolve(Result result, float cooldown);
    void draw(Vec2 pos, float tolerance, ALLEGRO_FONT *font) const;

  private:
    float radius() const { return ringOuter - (ringOuter - ringInner) * ringTime / ringPeriod; }
    static constexpr float ringOuter = 130.0f, ringInner = 25.0f, ringTarget = 60.0f, ringPeriod = 1.0f;
    float ringTime = 0.0f, strongCooldown = 0.0f, missTimer = 0.0f, slowDebuffTimer = 0.0f;

    float effectTimer = 0;
    Result feedback = Result::Miss;
};
