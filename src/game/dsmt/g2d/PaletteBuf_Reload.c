#include "types.h"
#include "Ov007PaletteBuf.h"
#include "nitro/mi/memory.h"

/* Reloads the buffer's colours from its source, or clears them when it has
 * none. */
void PaletteBuf_Reload(Ov007PaletteBuf *buf) {
    if (buf->source != 0) {
        MI_CpuCopy16(buf->source, buf->colors, sizeof(buf->colors));
    } else {
        volatile unsigned short fill = 0;
        MI_CpuFill16(buf->colors, fill, sizeof(buf->colors));
    }
}
