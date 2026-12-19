#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"

#define DEBUG_FONT_CHAR_SIZE 0x2000
#define DEBUG_FONT_PLTT_OFFSET 0x1a0
#define DEBUG_FONT_PLTT_SIZE 0x60

extern "C" {
extern void set_debug_font_loaded(void);

extern u8 g_debug_font_chars[];
extern u8 g_font2_d_ncl[];

void load_debug_font(void) {
    GX_LoadBG1Char(g_debug_font_chars, 0, DEBUG_FONT_CHAR_SIZE);
    GX_LoadBGPltt(g_font2_d_ncl, DEBUG_FONT_PLTT_OFFSET, DEBUG_FONT_PLTT_SIZE);
    set_debug_font_loaded();
}
}
