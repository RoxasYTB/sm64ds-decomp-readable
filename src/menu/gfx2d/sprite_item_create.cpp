#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuSpriteItem* MenuSpriteItem::create(int anim_count)
{
    MenuSpriteItem* item = (MenuSpriteItem*)menu_mem_alloc(0, sizeof(MenuSpriteItem));
    item->node = MenuOamNode::create(anim_count);
    item->unread_6 = 0;
    item->unread_4 = item->unread_6;
    item->margin = 0;
    item->reset();
    return item;
}
