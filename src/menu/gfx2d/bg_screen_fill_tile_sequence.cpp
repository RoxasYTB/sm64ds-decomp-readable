#include "base_types.h"
#include "menu/gfx2d/gfx2d.h"

void bg_screen_fill_tile_sequence(u16* screen, int rows, int palette)
{
    u32 index = 0;
    u32 high_bound;
    u32 count;
    if ((rows << 5) == 0)
        return;
    high_bound = ((u32)(palette << 28)) >> 16;
    count = rows << 5;
    do {
        u16 low_bound = index;
        screen[index] = high_bound | low_bound;
        index++;
    } while (index < count);
}
