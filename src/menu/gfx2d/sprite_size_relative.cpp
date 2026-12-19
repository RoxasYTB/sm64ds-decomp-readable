#include "menu/gfx2d/menu_sprite.h"

void Ov007Sprite::SizeRelative(Ov007Sprite *sprite, struct Ov007Camera *camera) {
    int *slot = &sprite->depth;
    int addend = depth;
    int value = *slot;
    int old = sprite->depth;

    *slot = value + addend;
    sprite->SizeForCamera(camera);
    sprite->depth = old;
}
