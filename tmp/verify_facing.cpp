#include "../SpriteAssets.h"
#include "../Enemy.h"
#include <cassert>
int main(){
    assert(al_init() && al_init_primitives_addon() && al_init_image_addon());
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    spriteAssets.load();
    auto *canvas=al_create_bitmap(960,320);
    al_set_target_bitmap(canvas);
    al_clear_to_color(al_map_rgb(22,26,36));
    ALLEGRO_TRANSFORM t;
    al_identity_transform(&t);
    al_scale_transform(&t,2,2);
    al_use_transform(&t);
    PlayerSnapshot p{{240,80}};
    for (float x : {65.f,165.f,315.f,415.f}) {
        Enemy e(x==65||x==415?EnemyType::CHARGER:EnemyType::NORMAL,{x,80});
        e.update(1.f/60,p);
        e.draw();
    }
    assert(spriteAssets.drawHero(0,240,80,96,false,0));
    assert(al_save_bitmap("tmp/facing.png",canvas));
    al_destroy_bitmap(canvas);
    spriteAssets.clear();
}
