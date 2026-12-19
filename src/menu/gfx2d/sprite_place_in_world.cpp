#include "menu/gfx2d/menu_sprite.h"
#include "menu/gfx3d/gfx3d.h"

void Ov007Sprite::PlaceInWorld(Ov007Camera *camera) {
    Camera_Unproject(camera, screenX, screenY, depth, &pos);
}
