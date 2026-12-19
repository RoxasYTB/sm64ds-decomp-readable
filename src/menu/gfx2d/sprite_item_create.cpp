#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007SpriteItem *Ov007SpriteItem::Create(int animCount) {
    Ov007SpriteItem *item = (Ov007SpriteItem *)MenuMem_Alloc(0, sizeof(Ov007SpriteItem));
    item->node = Ov007OamNode::Create(animCount);
    item->half6 = 0;
    item->half4 = item->half6;
    item->margin = 0;
    item->Reset();
    return item;
}
