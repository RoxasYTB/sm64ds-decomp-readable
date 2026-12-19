#include "Ov007Display.h"
#include "Ov007MenuMem.h"

void Display_AllocBgLayers(Ov007Display *display, int n) {
    display->bgLayerCount = n;
    display->bgLayers = MenuMem_AllocClear(0, n * sizeof(Ov007BgLayer *));
}
