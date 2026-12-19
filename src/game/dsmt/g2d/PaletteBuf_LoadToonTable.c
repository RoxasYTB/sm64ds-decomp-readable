#include "Ov007PaletteBuf.h"

#include "nitro/gx/g3x.h"

void PaletteBuf_LoadToonTable(Ov007PaletteBuf *buf) {
    G3X_SetToonTable(buf->colors);
}
