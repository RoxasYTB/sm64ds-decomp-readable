#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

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
