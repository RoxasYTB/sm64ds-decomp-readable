#include "menu/gfx2d/menu_sprite.h"

void Ov007Sprite::size_relative(Ov007Sprite* sprite, struct Ov007Camera* camera)
{
    int* slot = &sprite->depth;
    int addend = depth;
    int value = *slot;
    int old = sprite->depth;

    *slot = value + addend;
    sprite->size_for_camera(camera);
    sprite->depth = old;
}
