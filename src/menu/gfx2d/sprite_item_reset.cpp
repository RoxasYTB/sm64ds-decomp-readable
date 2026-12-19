#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteItem::reset()
{
    half8 = -1;
    half6 = 0;
    half4 = half6;
    node->visible = 0;
}
