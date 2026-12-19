#include "nitro/mi/mi_memory_ops.h"
#include "menu/gfx2d/gfx2d.h"

void BgScreen_Fill(void *screen, int rows, unsigned short tile) {
    volatile unsigned short fill = tile;
    MI_CpuFill16(screen, fill, rows << 6);
}
