#include "Ov007Sprite.h"
#include "nitro/fx/fx_vec.h"

void Sprite_DrawRelative(Ov007Sprite *parent, Ov007Sprite *child, struct Ov007Camera *camera) {
    int savedDepth, savedX, savedY;

    child->scaleX = parent->scaleX;
    child->scaleY = parent->scaleY;
    child->color = parent->color;
    child->alpha = parent->alpha;

    savedDepth = child->depth;
    savedX = child->screenX;
    savedY = child->screenY;

    child->screenX += parent->screenX;
    child->screenY += parent->screenY;
    child->depth += parent->depth;

    Sprite_PlaceInWorld(child, camera);
    VEC_Subtract(&child->pos, &parent->pos, &child->pos);
    Sprite_Draw(child);

    child->screenX = savedX;
    child->screenY = savedY;
    child->depth = savedDepth;
}
