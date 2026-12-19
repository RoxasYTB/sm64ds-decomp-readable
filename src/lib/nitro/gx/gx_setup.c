#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_dma_transfer.h"

#define GX_MAIN_REGS_SIZE 0x60
#define GX_SUB_REGS_SIZE  0x70
#define BG_AFFINE_IDENTITY 0x100

#define REG_BG0CNT_ADDR   ((void *)&REG_BG0CNT)
#define REG_DB_DISPCNT_ADDR ((void *)&REG_DISPCNT_SUB)

#define POWER_DISPLAY_SWAP 0x8000
#define POWER_ALL_ENGINES  0x020e

#define DISPLAY_STATUS_VBLANK_IRQ 0x0008
#define DISPLAY_STATUS_HBLANK_IRQ 0x0010

#define DISPLAY_BGMODE_MASK 0x00000007
#define DISPLAY_BG0_3D      0x00000008
#define DISPLAY_MODE_MASK   0x00030000
#define DISPLAY_VRAM_MASK   0x000c0000
#define DISPLAY_MODE_SHIFT  16
#define DISPLAY_BG0_3D_SHIFT 3

#define DISPLAY_MODE_GRAPHICS   1

#define BRIGHTNESS_UP    0x4000
#define BRIGHTNESS_DOWN  0x8000

extern int GXi_DmaId;

u16 s_disp_on = 1;
extern u16 s_disp_mode;

void GX_InitGXState(void);

void GX_Init(void)
{
    REG_POWCNT1 |= POWER_DISPLAY_SWAP;
    REG_POWCNT1 = (u16)((REG_POWCNT1 & ~POWER_ALL_ENGINES) | POWER_ALL_ENGINES);
    REG_POWCNT1 |= LCD_POWER_ON;

    GX_InitGXState();

    REG_DISPSTAT = 0;
    REG_DISPCNT = 0;

    if (GXi_DmaId != GX_DMA_NOT_USE) {
        MI_DmaClear32(GXi_DmaId, REG_BG0CNT_ADDR, GX_MAIN_REGS_SIZE);
        REG_MASTER_BRIGHT = 0;
        MI_DmaClear32(GXi_DmaId, REG_DB_DISPCNT_ADDR, GX_SUB_REGS_SIZE);
    } else {
        volatile u32 zero = 0;
        MI_CpuFill32(REG_BG0CNT_ADDR, zero, GX_MAIN_REGS_SIZE);
        REG_MASTER_BRIGHT = 0;
        volatile u32 sub_zero = 0;
        MI_CpuFill32(REG_DB_DISPCNT_ADDR, sub_zero, GX_SUB_REGS_SIZE);
    }

    REG_BG2PA = BG_AFFINE_IDENTITY;
    REG_BG2PD = BG_AFFINE_IDENTITY;
    REG_BG3PA = BG_AFFINE_IDENTITY;
    REG_BG3PD = BG_AFFINE_IDENTITY;
    REG_DB_BG2PA = BG_AFFINE_IDENTITY;
    REG_DB_BG2PD = BG_AFFINE_IDENTITY;
    REG_DB_BG3PA = BG_AFFINE_IDENTITY;
    REG_DB_BG3PD = BG_AFFINE_IDENTITY;
}

int GX_HBlankIntr(int enable)
{
    int old = REG_DISPSTAT & DISPLAY_STATUS_HBLANK_IRQ;
    if (enable)
        REG_DISPSTAT |= DISPLAY_STATUS_HBLANK_IRQ;
    else
        REG_DISPSTAT &= ~DISPLAY_STATUS_HBLANK_IRQ;
    return old;
}

int GX_VBlankIntr(int enable)
{
    int old = REG_DISPSTAT & DISPLAY_STATUS_VBLANK_IRQ;
    if (enable)
        REG_DISPSTAT |= DISPLAY_STATUS_VBLANK_IRQ;
    else
        REG_DISPSTAT &= ~DISPLAY_STATUS_VBLANK_IRQ;
    return old;
}

void GX_DispOff(void)
{
    u32 cnt = REG_DISPCNT;
    s_disp_on = 0;
    s_disp_mode = (u16)((cnt & DISPLAY_MODE_MASK) >> DISPLAY_MODE_SHIFT);
    REG_DISPCNT = cnt & ~DISPLAY_MODE_MASK;
}

void GX_DispOn(void)
{
    s_disp_on = 1;
    if (s_disp_mode != 0)
        REG_DISPCNT = (REG_DISPCNT & ~DISPLAY_MODE_MASK) | ((u32)s_disp_mode << DISPLAY_MODE_SHIFT);
    else
        REG_DISPCNT |= DISPLAY_MODE_GRAPHICS << DISPLAY_MODE_SHIFT;
}

void GX_SetGraphicsMode(int disp_mode, int bg_mode, int bg0_as3_d)
{
    u32 cnt = REG_DISPCNT;
    s_disp_mode = (u16)disp_mode;
    if (s_disp_on == 0)
        disp_mode = 0;
    cnt &= ~(DISPLAY_BGMODE_MASK | DISPLAY_BG0_3D | DISPLAY_MODE_MASK | DISPLAY_VRAM_MASK);
    REG_DISPCNT = cnt | (disp_mode << DISPLAY_MODE_SHIFT) | bg_mode | (bg0_as3_d << DISPLAY_BG0_3D_SHIFT);
    if (s_disp_mode == 0)
        s_disp_on = 0;
}

void GXS_SetGraphicsMode(int bg_mode)
{
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~DISPLAY_BGMODE_MASK) | bg_mode;
}

void GXx_SetMasterBrightness_(volatile u16* reg, int brightness)
{
    if (brightness == 0)
        *reg = 0;
    else if (brightness > 0)
        *reg = (u16)(BRIGHTNESS_UP | brightness);
    else
        *reg = (u16)(BRIGHTNESS_DOWN | -brightness);
}
