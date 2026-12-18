//cpp
#include "types.h"
#include "nitro/gx/gx_load.h"

extern "C" {

extern void SetDebugFontLoaded(void);

extern u8 gDebugFontChars[];
extern u8 gFont2DNcl[];

void LoadDebugFont(void) {
    GX_LoadBG1Char(gDebugFontChars, 0, 0x2000);
    GX_LoadBGPltt(gFont2DNcl, 0x1a0, 0x60);
    SetDebugFontLoaded();
}
}
