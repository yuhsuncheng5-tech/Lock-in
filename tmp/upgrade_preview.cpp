#include "../UpgradeUI.h"
#include "../WeaponSystem.h"
#include <allegro5/allegro_image.h>
#include <cassert>
using namespace upgrades;
int main(){
 assert(al_init()&&al_init_primitives_addon()&&al_init_image_addon());
 al_init_font_addon();
 al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
 auto canvas=al_create_bitmap(1024,720);
 auto font=al_create_builtin_font();
 al_set_target_bitmap(canvas);
 al_clear_to_color(al_map_rgb(22,26,36));
 std::mt19937 rng(170);
 Build b;
 b.deal(2,rng);
 drawBuild(font,b,false,0);
 drawCards(font,b,2,1,800,330);
 assert(al_save_bitmap("tmp/upgrade-preview.png",canvas));
 al_clear_to_color(al_map_rgb(22,26,36));
 WaveSpawner w(2400,2400);
 WeaponSystem skills(w);
 PlayerSnapshot p{{512,470}};
 w.startBossFight(p);
 b.equipped={Orbit,Split,Fire};
 b.rank[Fire][0]=4;
 skills.strong(true,p.pos,b,1);
 for (int i=0;i<27;++i) skills.update(1.f/60,p.pos,b,1);
 skills.drawGround();
 w.draw();
 skills.draw();
 drawBuild(font,b,false,1);
 assert(al_save_bitmap("tmp/fire-preview.png",canvas));
 al_destroy_bitmap(canvas);
 al_destroy_font(font);
}
