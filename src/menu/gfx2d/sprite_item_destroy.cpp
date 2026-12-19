#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteItem::Destroy() {
    node->Destroy();
    MenuMem_Free(this);
}
