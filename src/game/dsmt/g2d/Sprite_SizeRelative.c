#include "Ov007Sprite.h"

void Sprite_SizeRelative(Ov007Sprite *base, Ov007Sprite *sprite, struct Ov007Camera *camera) {
    int *slot = &sprite->depth;
    int addend = base->depth;
    int value = *slot;
    int old = sprite->depth;

    *slot = value + addend;
    Sprite_SizeForCamera(sprite, camera);
    sprite->depth = old;
}
