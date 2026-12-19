#include "menu/gfx2d/palette_buffer.h"

#include "nitro/gx/gx_3d_engine.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007PaletteBuf::load_toon_table() {
    G3X_SetToonTable(colors);
}
