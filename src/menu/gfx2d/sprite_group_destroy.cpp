#include "menu/gfx2d/sprite_group.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteGroup::destroy()
{
    int i;
    for (i = 0; i < *layout; i++) {
        items[i]->destroy();
    }
    menu_mem_free(items);
    root->destroy();
    extra->destroy();
    menu_mem_free(this);
}
