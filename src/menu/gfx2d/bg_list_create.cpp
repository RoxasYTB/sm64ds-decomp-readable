#include "menu/gfx2d/bg_layer.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007BgList *Ov007BgList::Create(int engines, int mask) {
    Ov007BgList *list = (Ov007BgList *)MenuMem_Alloc(0, sizeof(Ov007BgList));
    list->Clear();
    list->engines = engines;
    list->mask = mask;
    return list;
}
