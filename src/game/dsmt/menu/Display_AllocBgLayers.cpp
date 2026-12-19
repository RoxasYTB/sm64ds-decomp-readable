#include "Ov007Display.h"
#include "Ov007MenuMem.h"
#include "dsmt/menu.h"

void Ov007Display::AllocBgLayers(int n) {
    bgLayerCount = n;
    bgLayers = (Ov007BgLayer **)MenuMem_AllocClear(0, n * sizeof(Ov007BgLayer *));
}
