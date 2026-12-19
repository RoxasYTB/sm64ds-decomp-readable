#include "Ov007Display.h"
#include "Ov007MenuMem.h"

Ov007CharRecord *CharRecord_Create(const void *tiles, int width, int height, int is8bpp) {
    Ov007CharRecord *rec = MenuMem_Alloc(0, sizeof(Ov007CharRecord));
    rec->tiles = tiles;
    rec->width = width;
    rec->height = height;
    rec->is8bpp = is8bpp;
    rec->reserved = 0;
    return rec;
}
