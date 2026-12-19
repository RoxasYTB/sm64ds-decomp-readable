#include "Ov007Display.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

Ov007CharRecord *Ov007CharRecord::Create(const void *tiles, int width, int height, int is8bpp) {
    Ov007CharRecord *rec = (Ov007CharRecord *)MenuMem_Alloc(0, sizeof(Ov007CharRecord));
    rec->tiles = tiles;
    rec->width = width;
    rec->height = height;
    rec->is8bpp = is8bpp;
    rec->reserved = 0;
    return rec;
}
