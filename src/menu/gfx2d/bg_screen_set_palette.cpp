#include "menu/gfx2d/gfx2d.h"
#define BG_SCREEN_TILE_MASK 0xfff
#define BG_SCREEN_PALETTE_SHIFT 12

void bg_screen_set_palette(unsigned short *entries, int count, int palette) {
    int i;
    for (i = 0; i < count; i++) {
        *entries = (palette << BG_SCREEN_PALETTE_SHIFT) | (*entries & BG_SCREEN_TILE_MASK);
        entries++;
    }
}
