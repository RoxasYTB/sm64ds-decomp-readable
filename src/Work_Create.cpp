#include "types.h"
#include "Ov007Work.h"
#include "Ov007MenuMem.h"
#include "dsmt/menu.h"

void Work_Create(void) {
    gMenuWork = (Ov007Work *)MenuMem_Alloc(gWorkHeapName, sizeof(Ov007Work));
    Work_CreateSystems();
    Work_CreateTextures();
    Work_CreatePalettes();
    Work_CreateItemViews();
    Work_CreateDisplay();
    gMenuWork->pad_184 = 0;
}
