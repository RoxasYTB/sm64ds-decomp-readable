//cpp

#define BG_SCREEN_TILE_MASK 0xfff /* tile number and flip bits of a screen entry */
#define BG_SCREEN_PALETTE_SHIFT 12

extern "C" {
/* Sets the palette (bits 12-15) of count BG screen entries, keeping their
 * tile and flip bits. */
void BgScreen_SetPalette(unsigned short *entries, int count, int palette) {
    int i;
    for (i = 0; i < count; i++) {
        *entries = (palette << BG_SCREEN_PALETTE_SHIFT) | (*entries & BG_SCREEN_TILE_MASK);
        entries++;
    }
}
}
