#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_2d.h"
#include "menu/gfx2d/bg_layer.h"
#include "game/game_decls.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007BgLayer::Upload(int engines) {
    int x = (scrollX + fineScrollX) >> 12;
    int y = (scrollY + fineScrollY) >> 12;
    int size;

    if (screen == 0)
        return;

    if (dirty != 0) {
        size = width * height * 2;
        DC_FlushRange(screen, size);
        if (engines & BG_ENGINE_MAIN) {
            switch (bg) {
            case 0:
                GX_LoadBG0Scr(screen, screenOffset, size);
                break;
            case 1:
                GX_LoadBG1Scr(screen, screenOffset, size);
                break;
            case OV007_BG2:
                GX_LoadBG2Scr(screen, screenOffset, size);
                break;
            case OV007_BG3:
                GX_LoadBG3Scr(screen, screenOffset, size);
                break;
            }
        }
        if (engines & BG_ENGINE_SUB) {
            switch (bg) {
            case 0:
                GXS_LoadBG0Scr(screen, screenOffset, size);
                break;
            case 1:
                GXS_LoadBG1Scr(screen, screenOffset, size);
                break;
            case OV007_BG2:
                GXS_LoadBG2Scr(screen, screenOffset, size);
                break;
            case OV007_BG3:
                GXS_LoadBG3Scr(screen, screenOffset, size);
                break;
            }
        }
        dirty = 0;
    }

    if (engines & BG_ENGINE_MAIN) {
        switch (bg) {
        case 0:
            G2_SetBG0Offset(x, y);
            break;
        case 1:
            G2_SetBG1Offset(x, y);
            break;
        case OV007_BG2:
            G2_SetBG2Offset(x, y);
            break;
        case OV007_BG3:
            G2_SetBG3Offset(x, y);
            break;
        }
    }

    if (engines & BG_ENGINE_SUB) {
        switch (bg) {
        case 0:
            G2S_SetBG0Offset(x, y);
            break;
        case 1:
            G2S_SetBG1Offset(x, y);
            break;
        case OV007_BG2:
            G2S_SetBG2Offset(x, y);
            break;
        case OV007_BG3:
            G2S_SetBG3Offset(x, y);
            break;
        }
    }
}
