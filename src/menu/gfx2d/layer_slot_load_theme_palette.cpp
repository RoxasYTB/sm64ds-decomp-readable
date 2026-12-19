#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "nitro/gx/gx_vram_load.h"

#include "nitro/os/os_cache_ops.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_screen_fade.h"

#define THEME_PALETTE_ROW_BYTES 0x20

void layer_slot_load_theme_palette(void)
{
    Ov007Work* work = g_menu_work;
    short st = work->palette_state->current_state;
    Ov007Display* display = work->display;
    int n = THEME_A_OBJ_ROW;
    switch (st) {
        case TOON_PALETTE_THEME_A:
            display->palettes[THEME_A_BG_PALETTE]->Load(PALETTE_TARGET_SUB_BG, 0, 0);
            break;
        case TOON_PALETTE_THEME_B:
            display->palettes[THEME_B_BG_PALETTE]->Load(PALETTE_TARGET_SUB_BG, 0, 0);
            n = THEME_B_OBJ_ROW;
            break;
        case TOON_PALETTE_THEME_C:
            display->palettes[THEME_C_BG_PALETTE]->Load(PALETTE_TARGET_SUB_BG, 0, 0);
            n = THEME_C_OBJ_ROW;
            break;
        case TOON_PALETTE_THEME_D:
            display->palettes[THEME_D_BG_PALETTE]->Load(PALETTE_TARGET_SUB_BG, 0, 0);
            n = THEME_D_OBJ_ROW;
            break;
    }
    const u16* dst = display->palettes[1]->colors + n * 16;
    DC_FlushRange(dst, THEME_PALETTE_ROW_BYTES);
    GXS_LoadOBJPltt(dst, THEME_A_OBJ_ROW * THEME_PALETTE_ROW_BYTES, THEME_PALETTE_ROW_BYTES);
    request_screen_fade(SCREEN_FADE_CROSSFADE, SCREEN_FADE_FORWARD, layer_slot_uncover_sub_screen);
}
