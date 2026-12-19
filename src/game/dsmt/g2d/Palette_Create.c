#include "Ov007Display.h"
#include "Ov007MenuMem.h"

Ov007Palette *Palette_Create(const void *colors, int colorCount) {
    Ov007Palette *pal = MenuMem_Alloc(0, sizeof(Ov007Palette));
    pal->colors = colors;
    pal->colorCount = colorCount;
    pal->reserved = 0;
    return pal;
}
