#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"

#define DEBUG_FONT_CHAR_SIZE 0x2000
#define DEBUG_FONT_PLTT_OFFSET 0x1a0
#define DEBUG_FONT_PLTT_SIZE 0x60

extern "C" {
extern void SetDebugFontLoaded(void);

extern u8 gDebugFontChars[];
extern u8 gFont2DNcl[];

void LoadDebugFont(void) {
    GX_LoadBG1Char(gDebugFontChars, 0, DEBUG_FONT_CHAR_SIZE);
    GX_LoadBGPltt(gFont2DNcl, DEBUG_FONT_PLTT_OFFSET, DEBUG_FONT_PLTT_SIZE);
    SetDebugFontLoaded();
}
}
