#include "Ov007Display.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

Ov007Palette *Ov007Palette::Create(const u16 *colors, int colorCount) {
    Ov007Palette *pal = (Ov007Palette *)MenuMem_Alloc(0, sizeof(Ov007Palette));
    pal->colors = colors;
    pal->colorCount = colorCount;
    pal->reserved = 0;
    return pal;
}
