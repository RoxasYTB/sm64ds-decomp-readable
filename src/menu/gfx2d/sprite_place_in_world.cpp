#include "menu/gfx2d/menu_sprite.h"
#include "menu/gfx3d/gfx3d.h"

void Ov007Sprite::place_in_world(Ov007Camera *camera) {
    camera_unproject(camera, screen_x, screen_y, depth, &pos);
}
