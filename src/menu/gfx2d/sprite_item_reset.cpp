#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/gfx2d.h"

void MenuSpriteItem::reset()
{
    unread_8 = -1;
    unread_6 = 0;
    unread_4 = unread_6;
    node->visible = 0;
}
