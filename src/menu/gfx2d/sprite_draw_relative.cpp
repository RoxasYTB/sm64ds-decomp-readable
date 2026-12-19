#include "menu/gfx2d/menu_sprite.h"
#include "nitro/fx/fx_vector.h"

void Ov007Sprite::DrawRelative(Ov007Sprite *child, struct Ov007Camera *camera) {
    int savedDepth, savedX, savedY;

    child->scaleX = scaleX;
    child->scaleY = scaleY;
    child->color = color;
    child->alpha = alpha;

    savedDepth = child->depth;
    savedX = child->screenX;
    savedY = child->screenY;

    child->screenX += screenX;
    child->screenY += screenY;
    child->depth += depth;

    child->PlaceInWorld(camera);
    VEC_Subtract(&child->pos, &pos, &child->pos);
    child->Draw();

    child->screenX = savedX;
    child->screenY = savedY;
    child->depth = savedDepth;
}
