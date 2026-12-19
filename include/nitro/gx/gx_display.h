#ifndef NITRO_GX_GX_H
#define NITRO_GX_GX_H

#include "nitro/hw/io_registers.h"

#define REG_GX_DISPCNT_BGMODE_SHIFT         0
#define REG_GX_DISPCNT_BGMODE_MASK          0x00000007
#define REG_GX_DISPCNT_BGCHAROFFSET_SHIFT   24
#define REG_GX_DISPCNT_BGCHAROFFSET_MASK    0x07000000
#define REG_GX_DISPCNT_BGSCREENOFFSET_SHIFT 27
#define REG_GX_DISPCNT_BGSCREENOFFSET_MASK  0x38000000

#define GX_DISPMODE_OFF      0
#define GX_DISPMODE_GRAPHICS 1
#define GX_DISPMODE_VRAM_A   2
#define GX_DISPMODE_VRAM_B   6
#define GX_DISPMODE_VRAM_C   10
#define GX_DISPMODE_VRAM_D   14
#define GX_DISPMODE_MMEM     3

#define GX_BGMODE_0 0
#define GX_BGMODE_1 1
#define GX_BGMODE_2 2
#define GX_BGMODE_3 3
#define GX_BGMODE_4 4
#define GX_BGMODE_5 5
#define GX_BGMODE_6 6

#define GX_BG0_AS_2D 0
#define GX_BG0_AS_3D 1

#ifdef __cplusplus
extern "C" {
#endif

void GX_Init(void);
int GX_HBlankIntr(int);
int GX_VBlankIntr(int);
void GX_DispOff(void);
void GX_DispOn(void);
void GX_SetGraphicsMode(int, int, int);
void GXS_SetGraphicsMode(int);
void GXx_SetMasterBrightness_(volatile unsigned short*, int);

#ifdef __cplusplus
}
#endif

#define GX_SetMasterBrightness(brightness)     GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT, (brightness))
#define GXS_SetMasterBrightness(brightness)     GXx_SetMasterBrightness_(&REG_DB_MASTER_BRIGHT, (brightness))

#define GX_SetVisiblePlane(plane) (REG_DISPCNT = (u32)((REG_DISPCNT & ~0x1f00) | ((plane) << 8)))
#define GXS_SetVisiblePlane(plane) (REG_DISPCNT_SUB = (u32)((REG_DISPCNT_SUB & ~0x1f00) | ((plane) << 8)))
#define GX_PLANEMASK_BG0 0x01
#define GX_PLANEMASK_BG1 0x02
#define GX_PLANEMASK_BG2 0x04
#define GX_PLANEMASK_BG3 0x08
#define GX_PLANEMASK_OBJ 0x10
#define GX_PLANEMASK_ALL 0x1f

#define GX_OBJVRAMMODE_CHAR_2D      0x000000
#define GX_OBJVRAMMODE_CHAR_1D_32K  0x000010
#define GX_OBJVRAMMODE_CHAR_1D_64K  0x100010
#define GX_OBJVRAMMODE_CHAR_1D_128K 0x200010
#define GX_OBJVRAMMODE_CHAR_1D_256K 0x300010
#define GX_SetOBJVRamModeChar(char_mode) (REG_DISPCNT = (u32)((REG_DISPCNT & ~0x300010) | (char_mode)))
#define GXS_SetOBJVRamModeChar(char_mode) (REG_DISPCNT_SUB = (u32)((REG_DISPCNT_SUB & ~0x300010) | (char_mode)))

#define GX_OBJVRAMMODE_BMP_2D_W128 0x000000
#define GX_OBJVRAMMODE_BMP_2D_W256 0x000020
#define GX_OBJVRAMMODE_BMP_1D_128K 0x000040
#define GX_OBJVRAMMODE_BMP_1D_256K 0x400040
#define GX_SetOBJVRamModeBmp(char_mode) (REG_DISPCNT = (u32)((REG_DISPCNT & ~0x400060) | (char_mode)))

#define GXS_SetOBJVRamModeBmp(char_mode) (REG_DISPCNT_SUB = (u32)((REG_DISPCNT_SUB & ~0x400060) | (char_mode)))

#define GX_WNDMASK_NONE 0
#define GX_WNDMASK_W0   1
#define GX_WNDMASK_W1   2
#define GX_WNDMASK_OW   4
#define GX_SetVisibleWnd(window_mask) (REG_DISPCNT = (u32)((REG_DISPCNT & ~0xe000) | ((window_mask) << 13)))
#define GXS_SetVisibleWnd(window_mask) (REG_DISPCNT_SUB = (u32)((REG_DISPCNT_SUB & ~0xe000) | ((window_mask) << 13)))

#define GX_SetBGCharOffset(offset) \
    (REG_DISPCNT = (u32)((REG_DISPCNT & ~REG_GX_DISPCNT_BGCHAROFFSET_MASK) | ((offset) << REG_GX_DISPCNT_BGCHAROFFSET_SHIFT)))
#define GX_SetBGScrOffset(offset) \
    (REG_DISPCNT = (u32)((REG_DISPCNT & ~REG_GX_DISPCNT_BGSCREENOFFSET_MASK) | ((offset) << REG_GX_DISPCNT_BGSCREENOFFSET_SHIFT)))

#define GX_HBlankOBJProc(proc) ((proc) ? (void)(REG_DISPCNT |= 0x800000) : (void)(REG_DISPCNT &= ~0x800000))
#define GXS_HBlankOBJProc(proc) ((proc) ? (void)(REG_DISPCNT_SUB |= 0x800000) : (void)(REG_DISPCNT_SUB &= ~0x800000))

#define GXS_DispOn() (REG_DISPCNT_SUB |= 0x10000)
#define GXS_DispOff() (REG_DISPCNT_SUB &= ~0x10000)

#define GX_POWER_OFF     0
#define GX_POWER_2D_MAIN 0x0002
#define GX_POWER_RE      0x0004
#define GX_POWER_GE      0x0008
#define GX_POWER_2D_SUB  0x0200
#define GX_POWER_2D      (GX_POWER_2D_MAIN | GX_POWER_2D_SUB)
#define GX_POWER_3D      (GX_POWER_GE | GX_POWER_RE)
#define GX_POWER_ALL     (GX_POWER_2D | GX_POWER_3D)
#define GX_SetPower(power_flags) (REG_POWCNT1 = (u16)((REG_POWCNT1 & ~GX_POWER_ALL) | (power_flags)))

#define GX_DISP_SELECT_SUB_MAIN 0
#define GX_DISP_SELECT_MAIN_SUB 1
#define GX_SetDispSelect(sel) (REG_POWCNT1 = (u16)((REG_POWCNT1 & ~0x8000) | ((sel) << 15)))
#define GX_GetDispSelect()    ((REG_POWCNT1 & 0x8000) >> 15)

#endif
