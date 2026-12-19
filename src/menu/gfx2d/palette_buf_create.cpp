#include "base_types.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007PaletteBuf *Ov007PaletteBuf::create(const void *source) {
    Ov007PaletteBuf *buf = (Ov007PaletteBuf *)menu_mem_alloc(0, sizeof(Ov007PaletteBuf));
    buf->source = source;
    buf->reload();
    return buf;
}
