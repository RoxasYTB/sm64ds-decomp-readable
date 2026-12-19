#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void Ov007Display::AllocBgLayers(int n) {
    bgLayerCount = n;
    bgLayers = (Ov007BgLayer **)MenuMem_AllocClear(0, n * sizeof(Ov007BgLayer *));
}
