#include "base_types.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/hw/memory_map.h"
#include "nitro/hw/io_registers.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_graphics.h"

#define MENUGFX_PRIORITY_FRONT     0
#define MENUGFX_PRIORITY_UPPER_MID 1
#define MENUGFX_PRIORITY_LOWER_MID 2
#define MENUGFX_PRIORITY_BACK      3

#define MENUGFX_OAM_HIDDEN_Y 0xc0

#define MENUGFX_SUB_OBJ_MAPPING_BITS 0x300010

#define MENUGFX_CAPTURE_CONTROL 0x80370010

void menu_gfx_reset_vram(void)
{
    volatile int a;
    volatile int dummy_b;
    volatile int dummy_c;

    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);

    dummy_b = 0;
    MI_CpuFill32((void*)HW_LCDC_VRAM, dummy_b, HW_LCDC_VRAM_SIZE);

    GX_DisableBankForLCDC();

    a = MENUGFX_OAM_HIDDEN_Y;
    MI_CpuFillFast((void*)HW_OAM, a, HW_OAM_SIZE);

    dummy_c = 0;
    MI_CpuFill32((void*)HW_PLTT, dummy_c, HW_PLTT_SIZE);
}

void menu_gfx_set_bg_mode(int mode)
{
    switch (mode) {
        case MENU_BGMODE_TITLE:
            GX_ResetBankForBG();
            GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
            GX_SetBankForBG(GX_VRAM_BG_128_D);
            G2_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x0000,
                    GX_BG_CHARBASE_0x04000,
                    GX_BG_EXTPLTT_01
            );
            G2_SetBG3ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x0800,
                    GX_BG_CHARBASE_0x0c000
            );
            G2_SetBG2ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x1000,
                    GX_BG_CHARBASE_0x10000
            );
            G2_SetBG0Priority(MENUGFX_PRIORITY_LOWER_MID);
            G2_SetBG1Priority(MENUGFX_PRIORITY_BACK);
            G2_SetBG3Priority(1);
            G2_SetBG2Priority(0);
            break;
        case MENU_BGMODE_PICKER_ENTRY:
            GX_ResetBankForBG();
            GX_SetBankForLCDC(GX_VRAM_LCDC_D);
            GX_SetBankForBG(GX_VRAM_BG_64_E);
            break;
        case MENU_BGMODE_PICKER_CAPTURE:
            GX_ResetBankForBG();
            GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_3, GX_BG0_AS_3D);
            GX_SetBankForBG(GX_VRAM_BG_128_D);
            G2_SetBG3ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x08000);
            G2_SetBG3Priority(1);
            G2_SetBG2ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x0000,
                    GX_BG_CHARBASE_0x04000
            );
            G2_SetBG2Priority(0);
            G2_SetBlendAlpha(0, GX_WND_PLANEMASK_BG3, 0, 0x10);
            break;
        case MENU_BGMODE_PICKER_BG0_TOP:
            G2_SetBG0Priority(1);
            break;
        case MENU_BGMODE_FILE_SELECT:
            GX_ResetBankForBG();
            GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
            GX_SetBankForBG(GX_VRAM_BG_128_D);
            G2_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x0000,
                    GX_BG_CHARBASE_0x04000,
                    GX_BG_EXTPLTT_01
            );
            G2_SetBG3ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x1000,
                    GX_BG_CHARBASE_0x10000
            );
            G2_SetBG2ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x0800,
                    GX_BG_CHARBASE_0x0c000
            );
            G2_SetBG0Priority(MENUGFX_PRIORITY_LOWER_MID);
            G2_SetBG1Priority(MENUGFX_PRIORITY_BACK);
            G2_SetBG2Priority(0);
            break;
    }

    switch (mode) {
        case MENU_BGMODE_TITLE:
            GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ);
            GXS_SetVisiblePlane(DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ);
            break;
        case MENU_BGMODE_PICKER_CAPTURE:
            GX_SetVisiblePlane(DISPLAY_LAYER_BG3);
            break;
        case MENU_BGMODE_PICKER_BG0_TOP:
            GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ);
            break;
        case MENU_BGMODE_PICKER_LEAVE:
            GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ);
            break;
        case MENU_BGMODE_FILE_SELECT:
            GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_OBJ);
            GXS_SetVisiblePlane(
                    DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ
            );
            break;
    }
}

void menu_gfx_init_main_engine(void)
{
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0_F);
    GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);

    G2_BG0Mosaic(0);
    G2_BG1Mosaic(0);
    G2_BG2Mosaic(0);
    G2_BG3Mosaic(0);
    G2_SetBG2Priority(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
}

void menu_gfx_init_sub_engine(void)
{
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x1800,
            GX_BG_CHARBASE_0x14000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x04000
    );
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE_0x0800, GX_BG_CHARBASE_0x04000
    );
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_256,
            GX_BG_SCRBASE_0x1000,
            GX_BG_CHARBASE_0x04000,
            GX_BG_EXTPLTT_01
    );
    REG_DISPCNT_SUB = REG_DISPCNT_SUB & ~MENUGFX_SUB_OBJ_MAPPING_BITS;
}

void menu_gfx_start_capture(void)
{
    REG_DISPCAPCNT = MENUGFX_CAPTURE_CONTROL;
}
