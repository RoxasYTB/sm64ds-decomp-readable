#include "Ov007Sprite.h"

/* Sizes sprite s for the camera (Sprite_SizeForCamera) as if it sat base's
 * depth further away, then restores its own depth. NumberSprite_Create
 * passes an item view's sprite as base. */
void Sprite_SizeRelative(Ov007Sprite *base, Ov007Sprite *sprite, struct Ov007Camera *camera) {
    int *slot = &sprite->depth;
    int addend = base->depth;
    int value = *slot;
    int old = sprite->depth;

    *slot = value + addend;
    Sprite_SizeForCamera(sprite, camera);
    sprite->depth = old;
}
