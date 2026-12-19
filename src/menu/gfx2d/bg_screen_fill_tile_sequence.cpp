#include "base_types.h"
#include "menu/gfx2d/gfx2d.h"

void bg_screen_fill_tile_sequence(u16* screen, int rows, int palette)
{
    u32 i = 0;
    u32 hi;
    u32 n;
    if ((rows << 5) == 0)
        return;
    hi = ((u32)(palette << 28)) >> 16;
    n = rows << 5;
    do {
        u16 lo = i;
        screen[i] = hi | lo;
        i++;
    } while (i < n);
}
