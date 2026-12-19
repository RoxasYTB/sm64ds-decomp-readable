#include "menu/gfx2d/sprite_bank.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteBank::destroy()
{
    int i;
    int j;
    for (i = 0; i < cell_count; i++) {
        cells[i].Free();
    }
    menu_mem_free(cells);
    for (j = 0; j < anim_count; j++) {
        anims[j].Free();
    }
    menu_mem_free(anims);
    menu_mem_free(this);
}
