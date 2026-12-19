#include "menu/gfx2d/sprite_bank.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteBank::Destroy() {
    int i;
    int j;
    for (i = 0; i < cellCount; i++) {
        cells[i].Free();
    }
    MenuMem_Free(cells);
    for (j = 0; j < animCount; j++) {
        anims[j].Free();
    }
    MenuMem_Free(anims);
    MenuMem_Free(this);
}
