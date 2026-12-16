#include "../Enemy.h"
#include "../SpriteAssets.h"
#include <cassert>
int main() {
    assert(al_init() && al_init_primitives_addon() && al_init_image_addon());
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    spriteAssets.load();
    auto* bmp=al_create_bitmap(1040,320);
    al_set_target_bitmap(bmp);
    al_clear_to_color(al_map_rgb(22,26,36));
    ALLEGRO_TRANSFORM t;
    al_identity_transform(&t);
    al_scale_transform(&t,2,2);
    al_use_transform(&t);
    PlayerSnapshot p;
    Enemy eye(EnemyType::RANGED,{60,85}), cast(EnemyType::RANGED,{180,85}), dash(EnemyType::CHARGER,{435,85});
    assert(eye.getCollider().radius==22.5f && dash.getCollider().radius==37.5f);
    p.pos={380,85};
    eye.update(0.3f,p);
    cast.update(1.2f,p);
    cast.update(0.6f,p);
    assert(cast.getAIState()==EnemyAIState::CAST);
    eye.draw();
    cast.draw();
    dash.takeDamage(1);
    dash.update(0.3f,{{435,285}});
    dash.draw();
    assert(al_save_bitmap("tmp/enemy-size-preview.png",bmp));
    al_destroy_bitmap(bmp);
    spriteAssets.clear();
}
