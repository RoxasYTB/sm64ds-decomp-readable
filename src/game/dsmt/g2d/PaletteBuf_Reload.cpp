#include "types.h"
#include "Ov007PaletteBuf.h"
#include "nitro/mi/memory.h"
#include "dsmt/g2d.h"

void Ov007PaletteBuf::Reload() {
    if (source != 0) {
        MI_CpuCopy16(source, colors, sizeof(colors));
    } else {
        volatile unsigned short fill = 0;
        MI_CpuFill16(colors, fill, sizeof(colors));
    }
}
