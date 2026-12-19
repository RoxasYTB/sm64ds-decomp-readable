//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Display.h"
#include "nitro/gx/gx_load.h"

#include "nitro/os/cache.h"

/* Theme A..D: the display palette that holds its BG colours, and the OBJ palette row it uses. */
#define THEME_A_BG_PALETTE 2
#define THEME_B_BG_PALETTE 3
#define THEME_C_BG_PALETTE 4
#define THEME_D_BG_PALETTE 5
#define THEME_A_OBJ_ROW 0xc
#define THEME_B_OBJ_ROW 0xd
#define THEME_C_OBJ_ROW 0xe
#define THEME_D_OBJ_ROW 0xf
#define THEME_PALETTE_ROW_BYTES 0x20 /* 16 colours */

extern void Palette_Load(Ov007Palette *pal, int target, unsigned int row, int skip);

extern "C" void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern "C" void LayerSlot_UncoverSubScreen(void);

/* For palette states 4..7, loads palette 2..5 into the sub BG palette, then
 * copies row 0xc..0xf (0xc by default) of palette 1 into sub OBJ palette
 * row 0xc and starts a screen fade into LayerSlot_UncoverSubScreen. */
void LayerSlot_LoadThemePalette(void) {
    Ov007Work *work = gMenuWork;
    short st = work->paletteState->currentState;
    Ov007Display *display = work->display;
    int n = THEME_A_OBJ_ROW;
    switch (st) {
        case TOON_PALETTE_THEME_A:
            Palette_Load(display->palettes[THEME_A_BG_PALETTE], PALETTE_TARGET_SUB_BG, 0, 0);
            break;
        case TOON_PALETTE_THEME_B:
            Palette_Load(display->palettes[THEME_B_BG_PALETTE], PALETTE_TARGET_SUB_BG, 0, 0);
            n = THEME_B_OBJ_ROW;
            break;
        case TOON_PALETTE_THEME_C:
            Palette_Load(display->palettes[THEME_C_BG_PALETTE], PALETTE_TARGET_SUB_BG, 0, 0);
            n = THEME_C_OBJ_ROW;
            break;
        case TOON_PALETTE_THEME_D:
            Palette_Load(display->palettes[THEME_D_BG_PALETTE], PALETTE_TARGET_SUB_BG, 0, 0);
            n = THEME_D_OBJ_ROW;
            break;
    }
    const u16 *dst = display->palettes[1]->colors + n * 16;
    DC_FlushRange(dst, THEME_PALETTE_ROW_BYTES);
    GXS_LoadOBJPltt(dst, THEME_A_OBJ_ROW * THEME_PALETTE_ROW_BYTES, THEME_PALETTE_ROW_BYTES);
    RequestScreenFade(SCREEN_FADE_CROSSFADE, SCREEN_FADE_FORWARD, LayerSlot_UncoverSubScreen);
}
