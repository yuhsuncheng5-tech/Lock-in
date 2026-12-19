// Character asset loading checks.

#include "SpriteAssets.h"
#include <cassert>

// Initialize Allegro and verify the sprite cache.
int main() {
    assert(al_init());
    assert(al_init_image_addon());
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    SpriteAssets spriteAssets;
    spriteAssets.load();
    for (const auto &type : spriteAssets.images)
        for (const auto &direction : type)
            for (auto *frame : direction)
                assert(frame != nullptr);
    assert(spriteAssets.slime != nullptr);
    assert(al_get_bitmap_width(spriteAssets.slime) == 64);
    assert(al_get_bitmap_height(spriteAssets.slime) == 128);
    spriteAssets.clear();
    al_shutdown_image_addon();
}
