#include "types.h"
#include "Ov007PaletteBuf.h"

extern unsigned short Color_Blend(int fraction, int from, int to);

#define PALETTE_BUF_COLORS 32

/* Blends all the colours: out = from at fraction 0, to at fraction 1.0. */
void PaletteBuf_Blend(int fraction, Ov007PaletteBuf *from, Ov007PaletteBuf *to, Ov007PaletteBuf *out) {
    int i = 0;
    u16 *fromColors = from->colors;
    u16 *toColors = to->colors;
    do {
        out->colors[i] = Color_Blend(fraction, fromColors[i], toColors[i]);
        i++;
    } while (i < PALETTE_BUF_COLORS);
}
