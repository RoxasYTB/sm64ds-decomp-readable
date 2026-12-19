#include "Ov007BgLayer.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

Ov007BgList *Ov007BgList::Create(int engines, int mask) {
    Ov007BgList *list = (Ov007BgList *)MenuMem_Alloc(0, sizeof(Ov007BgList));
    list->Clear();
    list->engines = engines;
    list->mask = mask;
    return list;
}
