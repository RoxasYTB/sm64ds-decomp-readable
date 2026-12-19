#include "menu/gfx2d/menu_sprite.h"
#include "menu/gfx3d/gfx3d.h"

void MenuSprite::place_in_world(MenuCamera* camera)
{
    camera_unproject(camera, screen_x, screen_y, depth, &pos);
}
