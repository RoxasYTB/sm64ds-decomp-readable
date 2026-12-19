#include "base_types.h"
#include "menu/gfx2d/palette_buffer.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007PaletteBuf::reload() {
    if (source != 0) {
        MI_CpuCopy16(source, colors, sizeof(colors));
    } else {
        volatile unsigned short fill = 0;
        MI_CpuFill16(colors, fill, sizeof(colors));
    }
}
