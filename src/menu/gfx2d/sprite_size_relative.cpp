#include "menu/gfx2d/menu_sprite.h"

void MenuSprite::size_relative(MenuSprite* sprite, struct MenuCamera* camera)
{
    int* slot = &sprite->depth;
    int addend = depth;
    int value = *slot;
    int old = sprite->depth;

    *slot = value + addend;
    sprite->size_for_camera(camera);
    sprite->depth = old;
}
