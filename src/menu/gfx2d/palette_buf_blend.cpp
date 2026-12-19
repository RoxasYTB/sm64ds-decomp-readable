#include "base_types.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/gfx2d/gfx2d.h"

#define PALETTE_BUF_COLORS 32

void palette_buf_blend(int fraction, Ov007PaletteBuf* from, Ov007PaletteBuf* to, Ov007PaletteBuf* out)
{
    int i = 0;
    u16* from_colors = from->colors;
    u16* to_colors = to->colors;
    do {
        out->colors[i] = color_blend(fraction, from_colors[i], to_colors[i]);
        i++;
    } while (i < PALETTE_BUF_COLORS);
}
