#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007CharRecord *Ov007CharRecord::create(const void *tiles, int width, int height, int is8bpp) {
    Ov007CharRecord *rec = (Ov007CharRecord *)menu_mem_alloc(0, sizeof(Ov007CharRecord));
    rec->tiles = tiles;
    rec->width = width;
    rec->height = height;
    rec->is8bpp = is8bpp;
    rec->reserved = 0;
    return rec;
}
