#include "base_types.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/gfx2d/gfx2d.h"

#define PALETTE_BUF_COLORS 32

void PaletteBuf_Blend(int fraction, Ov007PaletteBuf *from, Ov007PaletteBuf *to, Ov007PaletteBuf *out) {
    int i = 0;
    u16 *fromColors = from->colors;
    u16 *toColors = to->colors;
    do {
        out->colors[i] = Color_Blend(fraction, fromColors[i], toColors[i]);
        i++;
    } while (i < PALETTE_BUF_COLORS);
}
