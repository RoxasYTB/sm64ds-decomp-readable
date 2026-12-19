#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteGroup::Destroy() {
    int i;
    for (i = 0; i < *layout; i++) {
        items[i]->Destroy();
    }
    MenuMem_Free(items);
    root->Destroy();
    extra->Destroy();
    MenuMem_Free(this);
}
