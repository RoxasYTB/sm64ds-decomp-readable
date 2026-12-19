#ifndef NITRO_GX_GX_BGCNT_H
#define NITRO_GX_GX_BGCNT_H

#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map.h"

#define G2_SetBG0Priority(priority) (REG_BG0CNT = (u16)((REG_BG0CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2_SetBG1Priority(priority) (REG_BG1CNT = (u16)((REG_BG1CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2_SetBG2Priority(priority) (REG_BG2CNT = (u16)((REG_BG2CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2_SetBG3Priority(priority) (REG_BG3CNT = (u16)((REG_BG3CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2S_SetBG0Priority(priority) (REG_DB_BG0CNT = (u16)((REG_DB_BG0CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2S_SetBG1Priority(priority) (REG_DB_BG1CNT = (u16)((REG_DB_BG1CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2S_SetBG2Priority(priority) (REG_DB_BG2CNT = (u16)((REG_DB_BG2CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))
#define G2S_SetBG3Priority(priority) (REG_DB_BG3CNT = (u16)((REG_DB_BG3CNT & ~BG_CONTROL_PRIORITY_MASK) | (priority)))

#define G2_BG0Mosaic(enable) ((enable) ? (void)(REG_BG0CNT |= BG_CONTROL_MOSAIC) : (void)(REG_BG0CNT &= ~BG_CONTROL_MOSAIC))
#define G2_BG1Mosaic(enable) ((enable) ? (void)(REG_BG1CNT |= BG_CONTROL_MOSAIC) : (void)(REG_BG1CNT &= ~BG_CONTROL_MOSAIC))
#define G2_BG2Mosaic(enable) ((enable) ? (void)(REG_BG2CNT |= BG_CONTROL_MOSAIC) : (void)(REG_BG2CNT &= ~BG_CONTROL_MOSAIC))
#define G2_BG3Mosaic(enable) ((enable) ? (void)(REG_BG3CNT |= BG_CONTROL_MOSAIC) : (void)(REG_BG3CNT &= ~BG_CONTROL_MOSAIC))
#define G2S_BG0Mosaic(enable) ((enable) ? (void)(REG_DB_BG0CNT |= BG_CONTROL_MOSAIC) : (void)(REG_DB_BG0CNT &= ~BG_CONTROL_MOSAIC))
#define G2S_BG1Mosaic(enable) ((enable) ? (void)(REG_DB_BG1CNT |= BG_CONTROL_MOSAIC) : (void)(REG_DB_BG1CNT &= ~BG_CONTROL_MOSAIC))
#define G2S_BG2Mosaic(enable) ((enable) ? (void)(REG_DB_BG2CNT |= BG_CONTROL_MOSAIC) : (void)(REG_DB_BG2CNT &= ~BG_CONTROL_MOSAIC))
#define G2S_BG3Mosaic(enable) ((enable) ? (void)(REG_DB_BG3CNT |= BG_CONTROL_MOSAIC) : (void)(REG_DB_BG3CNT &= ~BG_CONTROL_MOSAIC))

#define GX_BG_SCRSIZE_TEXT_256x256 0
#define GX_BG_SCRSIZE_TEXT_512x256 1
#define GX_BG_SCRSIZE_TEXT_256x512 2
#define GX_BG_SCRSIZE_TEXT_512x512 3
#define GX_BG_SCRSIZE_DCBMP_128x128 0
#define GX_BG_SCRSIZE_DCBMP_256x256 1
#define GX_BG_SCRSIZE_DCBMP_512x256 2
#define GX_BG_SCRSIZE_DCBMP_512x512 3
#define GX_BG_COLORMODE_16 0
#define GX_BG_COLORMODE_256 1
#define GX_BG_EXTPLTT_01 0
#define GX_BG_EXTPLTT_23 1
#define GX_BG_AREAOVER_XLU 0
#define GX_BG_AREAOVER_REPEAT 1
#define GX_BG_SCRBASE_0x0000 0
#define GX_BG_SCRBASE_0x0800 1
#define GX_BG_SCRBASE_0x1000 2
#define GX_BG_SCRBASE_0x1800 3
#define GX_BG_SCRBASE_0x2000 4
#define GX_BG_SCRBASE_0x2800 5
#define GX_BG_SCRBASE_0x3000 6
#define GX_BG_SCRBASE_0x3800 7
#define GX_BG_SCRBASE_0x4000 8
#define GX_BG_SCRBASE_0x4800 9
#define GX_BG_SCRBASE_0x5000 10
#define GX_BG_SCRBASE_0x5800 11
#define GX_BG_SCRBASE_0x6000 12
#define GX_BG_SCRBASE_0x6800 13
#define GX_BG_SCRBASE_0x7000 14
#define GX_BG_SCRBASE_0x7800 15
#define GX_BG_SCRBASE_0x8000 16
#define GX_BG_SCRBASE_0x8800 17
#define GX_BG_SCRBASE_0x9000 18
#define GX_BG_SCRBASE_0x9800 19
#define GX_BG_SCRBASE_0xa000 20
#define GX_BG_SCRBASE_0xa800 21
#define GX_BG_SCRBASE_0xb000 22
#define GX_BG_SCRBASE_0xb800 23
#define GX_BG_SCRBASE_0xc000 24
#define GX_BG_SCRBASE_0xc800 25
#define GX_BG_SCRBASE_0xd000 26
#define GX_BG_SCRBASE_0xd800 27
#define GX_BG_SCRBASE_0xe000 28
#define GX_BG_SCRBASE_0xe800 29
#define GX_BG_SCRBASE_0xf000 30
#define GX_BG_SCRBASE_0xf800 31
#define GX_BG_CHARBASE_0x00000 0
#define GX_BG_CHARBASE_0x04000 1
#define GX_BG_CHARBASE_0x08000 2
#define GX_BG_CHARBASE_0x0c000 3
#define GX_BG_CHARBASE_0x10000 4
#define GX_BG_CHARBASE_0x14000 5
#define GX_BG_CHARBASE_0x18000 6
#define GX_BG_CHARBASE_0x1c000 7
#define GX_BG_CHARBASE_0x20000 8
#define GX_BG_CHARBASE_0x24000 9
#define GX_BG_CHARBASE_0x28000 10
#define GX_BG_CHARBASE_0x2c000 11
#define GX_BG_CHARBASE_0x30000 12
#define GX_BG_CHARBASE_0x34000 13
#define GX_BG_CHARBASE_0x38000 14
#define GX_BG_CHARBASE_0x3c000 15
#define GX_BG_BMPSCRBASE_0x00000 0
#define GX_BG_BMPSCRBASE_0x04000 1
#define GX_BG_BMPSCRBASE_0x08000 2
#define GX_BG_BMPSCRBASE_0x0c000 3
#define GX_BG_BMPSCRBASE_0x10000 4
#define GX_BG_BMPSCRBASE_0x14000 5
#define GX_BG_BMPSCRBASE_0x18000 6
#define GX_BG_BMPSCRBASE_0x1c000 7
#define GX_BG_BMPSCRBASE_0x20000 8
#define GX_BG_BMPSCRBASE_0x24000 9
#define GX_BG_BMPSCRBASE_0x28000 10
#define GX_BG_BMPSCRBASE_0x2c000 11
#define GX_BG_BMPSCRBASE_0x30000 12
#define GX_BG_BMPSCRBASE_0x34000 13
#define GX_BG_BMPSCRBASE_0x38000 14
#define GX_BG_BMPSCRBASE_0x3c000 15
#define GX_BG_BMPSCRBASE_0x40000 16
#define GX_BG_BMPSCRBASE_0x44000 17
#define GX_BG_BMPSCRBASE_0x48000 18
#define GX_BG_BMPSCRBASE_0x4c000 19
#define GX_BG_BMPSCRBASE_0x50000 20
#define GX_BG_BMPSCRBASE_0x54000 21
#define GX_BG_BMPSCRBASE_0x58000 22
#define GX_BG_BMPSCRBASE_0x5c000 23
#define GX_BG_BMPSCRBASE_0x60000 24
#define GX_BG_BMPSCRBASE_0x64000 25
#define GX_BG_BMPSCRBASE_0x68000 26
#define GX_BG_BMPSCRBASE_0x6c000 27
#define GX_BG_BMPSCRBASE_0x70000 28
#define GX_BG_BMPSCRBASE_0x74000 29
#define GX_BG_BMPSCRBASE_0x78000 30
#define GX_BG_BMPSCRBASE_0x7c000 31

#define G2_SetBG0Control(screen_size, color_mode, screen_base, char_base, bg_ext_pltt) \
    (REG_BG0CNT = (u16)((REG_BG0CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2) | ((bg_ext_pltt) << 13)))
#define G2_SetBG1Control(screen_size, color_mode, screen_base, char_base, bg_ext_pltt) \
    (REG_BG1CNT = (u16)((REG_BG1CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2) | ((bg_ext_pltt) << 13)))
#define G2_SetBG2ControlText(screen_size, color_mode, screen_base, char_base) \
    (REG_BG2CNT = (u16)((REG_BG2CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2)))
#define G2_SetBG3ControlText(screen_size, color_mode, screen_base, char_base) \
    (REG_BG3CNT = (u16)((REG_BG3CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2)))
#define G2_SetBG2ControlDCBmp(screen_size, area_over, screen_base) \
    (REG_BG2CNT = (u16)((REG_BG2CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((area_over) << 13) | \
                ((screen_base) << 8) | 0x84))
#define G2_SetBG3ControlDCBmp(screen_size, area_over, screen_base) \
    (REG_BG3CNT = (u16)((REG_BG3CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((area_over) << 13) | \
                ((screen_base) << 8) | 0x84))
#define G2S_SetBG0Control(screen_size, color_mode, screen_base, char_base, bg_ext_pltt) \
    (REG_DB_BG0CNT = (u16)((REG_DB_BG0CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2) | ((bg_ext_pltt) << 13)))
#define G2S_SetBG1Control(screen_size, color_mode, screen_base, char_base, bg_ext_pltt) \
    (REG_DB_BG1CNT = (u16)((REG_DB_BG1CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2) | ((bg_ext_pltt) << 13)))
#define G2S_SetBG2ControlText(screen_size, color_mode, screen_base, char_base) \
    (REG_DB_BG2CNT = (u16)((REG_DB_BG2CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2)))
#define G2S_SetBG3ControlText(screen_size, color_mode, screen_base, char_base) \
    (REG_DB_BG3CNT = (u16)((REG_DB_BG3CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((color_mode) << 7) | \
                ((screen_base) << 8) | ((char_base) << 2)))
#define G2S_SetBG2ControlDCBmp(screen_size, area_over, screen_base) \
    (REG_DB_BG2CNT = (u16)((REG_DB_BG2CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((area_over) << 13) | \
                ((screen_base) << 8) | 0x84))
#define G2S_SetBG3ControlDCBmp(screen_size, area_over, screen_base) \
    (REG_DB_BG3CNT = (u16)((REG_DB_BG3CNT & (BG_CONTROL_PRIORITY_MASK | BG_CONTROL_MOSAIC)) | ((screen_size) << 14) | ((area_over) << 13) | \
                ((screen_base) << 8) | 0x84))

#ifdef __cplusplus
extern "C" {
#endif

void* G2_GetBG0ScrPtr(void);
void* G2S_GetBG0ScrPtr(void);
void* G2_GetBG1ScrPtr(void);
void* G2S_GetBG1ScrPtr(void);
void* G2_GetBG2ScrPtr(void);
void* G2S_GetBG2ScrPtr(void);
void* G2_GetBG3ScrPtr(void);
void* G2S_GetBG3ScrPtr(void);
void* G2_GetBG0CharPtr(void);
void* G2S_GetBG0CharPtr(void);
void* G2_GetBG1CharPtr(void);
void* G2S_GetBG1CharPtr(void);
void* G2_GetBG2CharPtr(void);
void* G2S_GetBG2CharPtr(void);
void* G2_GetBG3CharPtr(void);
void* G2S_GetBG3CharPtr(void);

#ifdef __cplusplus
}
#endif

static inline void* G2_GetOBJCharPtr(void)
{
    return (void*)HW_OBJ_VRAM;
}

static inline void* G2S_GetOBJCharPtr(void)
{
    return (void*)HW_DB_OBJ_VRAM;
}

#endif
