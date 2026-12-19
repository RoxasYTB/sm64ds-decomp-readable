#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_background_control.h"

#define GX_BG_SCREEN_BLOCK_SIZE 0x10000

#define REG_G2_BG0CNT_SCREENBASE_SHIFT     8
#define REG_G2_BG0CNT_SCREENBASE_MASK      0x1f00
#define REG_G2_BG0CNT_CHARBASE_SHIFT       2
#define REG_G2_BG0CNT_CHARBASE_MASK        0x003c
#define REG_G2_BG1CNT_SCREENBASE_SHIFT     8
#define REG_G2_BG1CNT_SCREENBASE_MASK      0x1f00
#define REG_G2_BG1CNT_CHARBASE_SHIFT       2
#define REG_G2_BG1CNT_CHARBASE_MASK        0x003c
#define REG_G2_BG2CNT_SCREENBASE_SHIFT     8
#define REG_G2_BG2CNT_SCREENBASE_MASK      0x1f00
#define REG_G2_BG2CNT_COLORMODE_MASK       0x0080
#define REG_G2_BG2CNT_CHARBASE_SHIFT       2
#define REG_G2_BG2CNT_CHARBASE_MASK        0x003c
#define REG_G2_BG3CNT_SCREENBASE_SHIFT     8
#define REG_G2_BG3CNT_SCREENBASE_MASK      0x1f00
#define REG_G2_BG3CNT_COLORMODE_MASK       0x0080
#define REG_G2_BG3CNT_CHARBASE_SHIFT       2
#define REG_G2_BG3CNT_CHARBASE_MASK        0x003c

#define REG_G2S_DB_BG0CNT_SCREENBASE_SHIFT 8
#define REG_G2S_DB_BG0CNT_SCREENBASE_MASK  0x1f00
#define REG_G2S_DB_BG0CNT_CHARBASE_SHIFT   2
#define REG_G2S_DB_BG0CNT_CHARBASE_MASK    0x003c
#define REG_G2S_DB_BG1CNT_SCREENBASE_SHIFT 8
#define REG_G2S_DB_BG1CNT_SCREENBASE_MASK  0x1f00
#define REG_G2S_DB_BG1CNT_CHARBASE_SHIFT   2
#define REG_G2S_DB_BG1CNT_CHARBASE_MASK    0x003c
#define REG_G2S_DB_BG2CNT_SCREENBASE_SHIFT 8
#define REG_G2S_DB_BG2CNT_SCREENBASE_MASK  0x1f00
#define REG_G2S_DB_BG2CNT_COLORMODE_MASK   0x0080
#define REG_G2S_DB_BG2CNT_CHARBASE_SHIFT   2
#define REG_G2S_DB_BG2CNT_CHARBASE_MASK    0x003c
#define REG_G2S_DB_BG3CNT_SCREENBASE_SHIFT 8
#define REG_G2S_DB_BG3CNT_SCREENBASE_MASK  0x1f00
#define REG_G2S_DB_BG3CNT_COLORMODE_MASK   0x0080
#define REG_G2S_DB_BG3CNT_CHARBASE_SHIFT   2
#define REG_G2S_DB_BG3CNT_CHARBASE_MASK    0x003c

void* G2_GetBG0ScrPtr(void)
{
    int offset = (REG_BG0CNT & REG_G2_BG0CNT_SCREENBASE_MASK) >> REG_G2_BG0CNT_SCREENBASE_SHIFT;
    u32 block_offset
            = (REG_DISPCNT & REG_GX_DISPCNT_BGSCREENOFFSET_MASK) >> REG_GX_DISPCNT_BGSCREENOFFSET_SHIFT;

    return (void*)(HW_BG_VRAM + block_offset * 0x10000 + offset * 0x800);
}

void* G2S_GetBG0ScrPtr(void)
{
    int offset = (REG_DB_BG0CNT & REG_G2S_DB_BG0CNT_SCREENBASE_MASK) >> REG_G2S_DB_BG0CNT_SCREENBASE_SHIFT;

    return (void*)(HW_DB_BG_VRAM + offset * 0x800);
}

void* G2_GetBG1ScrPtr(void)
{
    int offset = (REG_BG1CNT & REG_G2_BG1CNT_SCREENBASE_MASK) >> REG_G2_BG1CNT_SCREENBASE_SHIFT;
    u32 block_offset
            = (REG_DISPCNT & REG_GX_DISPCNT_BGSCREENOFFSET_MASK) >> REG_GX_DISPCNT_BGSCREENOFFSET_SHIFT;

    return (void*)(HW_BG_VRAM + block_offset * 0x10000 + offset * 0x800);
}

void* G2S_GetBG1ScrPtr(void)
{
    int offset = (REG_DB_BG1CNT & REG_G2S_DB_BG1CNT_SCREENBASE_MASK) >> REG_G2S_DB_BG1CNT_SCREENBASE_SHIFT;

    return (void*)(HW_DB_BG_VRAM + offset * 0x800);
}

void* G2_GetBG2ScrPtr(void)
{
    u32 bg_mode = (REG_DISPCNT & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_BG2CNT;
    u32 block_offset = GX_BG_SCREEN_BLOCK_SIZE
            * ((REG_DISPCNT & REG_GX_DISPCNT_BGSCREENOFFSET_MASK) >> REG_GX_DISPCNT_BGSCREENOFFSET_SHIFT);
    u32 offset = (bg & REG_G2_BG2CNT_SCREENBASE_MASK) >> REG_G2_BG2CNT_SCREENBASE_SHIFT;

    switch (bg_mode) {
        case GX_BGMODE_0:
        case GX_BGMODE_1:
        case GX_BGMODE_2:
        case GX_BGMODE_3:
        case GX_BGMODE_4:
            return (void*)(HW_BG_VRAM + block_offset + offset * 0x800);
        case GX_BGMODE_5:
            if (bg & REG_G2_BG2CNT_COLORMODE_MASK)
                return (void*)(HW_BG_VRAM + offset * 0x4000);
            return (void*)(HW_BG_VRAM + block_offset + offset * 0x800);
        case GX_BGMODE_6:
            return (void*)HW_BG_VRAM;
        default:
            return 0;
    }
}

void* G2S_GetBG2ScrPtr(void)
{
    int bg_mode = (REG_DISPCNT_SUB & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_DB_BG2CNT;
    u32 offset = (bg & REG_G2S_DB_BG2CNT_SCREENBASE_MASK) >> REG_G2S_DB_BG2CNT_SCREENBASE_SHIFT;

    switch (bg_mode) {
        case GX_BGMODE_0:
        case GX_BGMODE_1:
        case GX_BGMODE_2:
        case GX_BGMODE_3:
        case GX_BGMODE_4:
            return (void*)(HW_DB_BG_VRAM + offset * 0x800);
        case GX_BGMODE_5:
            if (bg & REG_G2S_DB_BG2CNT_COLORMODE_MASK)
                return (void*)(HW_DB_BG_VRAM + offset * 0x4000);
            return (void*)(HW_DB_BG_VRAM + offset * 0x800);
        case GX_BGMODE_6:
            return 0;
        default:
            return 0;
    }
}

void* G2_GetBG3ScrPtr(void)
{
    u32 bg_mode = (REG_DISPCNT & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_BG3CNT;
    u32 block_offset = GX_BG_SCREEN_BLOCK_SIZE
            * ((REG_DISPCNT & REG_GX_DISPCNT_BGSCREENOFFSET_MASK) >> REG_GX_DISPCNT_BGSCREENOFFSET_SHIFT);
    u32 offset = (bg & REG_G2_BG3CNT_SCREENBASE_MASK) >> REG_G2_BG3CNT_SCREENBASE_SHIFT;

    switch (bg_mode) {
        case GX_BGMODE_0:
        case GX_BGMODE_1:
        case GX_BGMODE_2:
            return (void*)(HW_BG_VRAM + block_offset + offset * 0x800);
        case GX_BGMODE_3:
        case GX_BGMODE_4:
        case GX_BGMODE_5:
            if (bg & REG_G2_BG3CNT_COLORMODE_MASK)
                return (void*)(HW_BG_VRAM + offset * 0x4000);
            return (void*)(HW_BG_VRAM + block_offset + offset * 0x800);
        case GX_BGMODE_6:
            return 0;
        default:
            return 0;
    }
}

void* G2S_GetBG3ScrPtr(void)
{
    int bg_mode = (REG_DISPCNT_SUB & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_DB_BG3CNT;
    u32 offset = (bg & REG_G2S_DB_BG3CNT_SCREENBASE_MASK) >> REG_G2S_DB_BG3CNT_SCREENBASE_SHIFT;

    switch (bg_mode) {
        case GX_BGMODE_0:
        case GX_BGMODE_1:
        case GX_BGMODE_2:
            return (void*)(HW_DB_BG_VRAM + offset * 0x800);
        case GX_BGMODE_3:
        case GX_BGMODE_4:
        case GX_BGMODE_5:
            if (bg & REG_G2S_DB_BG3CNT_COLORMODE_MASK)
                return (void*)(HW_DB_BG_VRAM + offset * 0x4000);
            return (void*)(HW_DB_BG_VRAM + offset * 0x800);
        case GX_BGMODE_6:
            return 0;
        default:
            return 0;
    }
}

void* G2_GetBG0CharPtr(void)
{
    int offset = (REG_BG0CNT & REG_G2_BG0CNT_CHARBASE_MASK) >> REG_G2_BG0CNT_CHARBASE_SHIFT;
    u32 block_offset = (REG_DISPCNT & REG_GX_DISPCNT_BGCHAROFFSET_MASK) >> REG_GX_DISPCNT_BGCHAROFFSET_SHIFT;

    return (void*)(HW_BG_VRAM + block_offset * 0x10000 + offset * 0x4000);
}

void* G2S_GetBG0CharPtr(void)
{
    int offset = (REG_DB_BG0CNT & REG_G2S_DB_BG0CNT_CHARBASE_MASK) >> REG_G2S_DB_BG0CNT_CHARBASE_SHIFT;

    return (void*)(HW_DB_BG_VRAM + offset * 0x4000);
}

void* G2_GetBG1CharPtr(void)
{
    int offset = (REG_BG1CNT & REG_G2_BG1CNT_CHARBASE_MASK) >> REG_G2_BG1CNT_CHARBASE_SHIFT;
    u32 block_offset = (REG_DISPCNT & REG_GX_DISPCNT_BGCHAROFFSET_MASK) >> REG_GX_DISPCNT_BGCHAROFFSET_SHIFT;

    return (void*)(HW_BG_VRAM + block_offset * 0x10000 + offset * 0x4000);
}

void* G2S_GetBG1CharPtr(void)
{
    int offset = (REG_DB_BG1CNT & REG_G2S_DB_BG1CNT_CHARBASE_MASK) >> REG_G2S_DB_BG1CNT_CHARBASE_SHIFT;

    return (void*)(HW_DB_BG_VRAM + offset * 0x4000);
}

void* G2_GetBG2CharPtr(void)
{
    int bg_mode = (REG_DISPCNT & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_BG2CNT;

    if (bg_mode < GX_BGMODE_5 || !(bg & REG_G2_BG2CNT_COLORMODE_MASK)) {
        u32 block_offset
                = (REG_DISPCNT & REG_GX_DISPCNT_BGCHAROFFSET_MASK) >> REG_GX_DISPCNT_BGCHAROFFSET_SHIFT;
        u32 offset = (bg & REG_G2_BG2CNT_CHARBASE_MASK) >> REG_G2_BG2CNT_CHARBASE_SHIFT;

        return (void*)(HW_BG_VRAM + block_offset * 0x10000 + offset * 0x4000);
    }
    return 0;
}

void* G2S_GetBG2CharPtr(void)
{
    int bg_mode = (REG_DISPCNT_SUB & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_DB_BG2CNT;

    if (bg_mode < GX_BGMODE_5 || !(bg & REG_G2S_DB_BG2CNT_COLORMODE_MASK)) {
        u32 offset = (bg & REG_G2S_DB_BG2CNT_CHARBASE_MASK) >> REG_G2S_DB_BG2CNT_CHARBASE_SHIFT;

        return (void*)(HW_DB_BG_VRAM + offset * 0x4000);
    }
    return 0;
}

void* G2_GetBG3CharPtr(void)
{
    int bg_mode = (REG_DISPCNT & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_BG3CNT;

    if (bg_mode < GX_BGMODE_3 || (bg_mode < GX_BGMODE_6 && !(bg & REG_G2_BG3CNT_COLORMODE_MASK))) {
        u32 block_offset
                = (REG_DISPCNT & REG_GX_DISPCNT_BGCHAROFFSET_MASK) >> REG_GX_DISPCNT_BGCHAROFFSET_SHIFT;
        u32 offset = (bg & REG_G2_BG3CNT_CHARBASE_MASK) >> REG_G2_BG3CNT_CHARBASE_SHIFT;

        return (void*)(HW_BG_VRAM + block_offset * 0x10000 + offset * 0x4000);
    }
    return 0;
}

void* G2S_GetBG3CharPtr(void)
{
    int bg_mode = (REG_DISPCNT_SUB & REG_GX_DISPCNT_BGMODE_MASK) >> REG_GX_DISPCNT_BGMODE_SHIFT;
    u32 bg = REG_DB_BG3CNT;

    if (bg_mode < GX_BGMODE_3 || (bg_mode < GX_BGMODE_6 && !(bg & REG_G2S_DB_BG3CNT_COLORMODE_MASK))) {
        u32 offset = (bg & REG_G2S_DB_BG3CNT_CHARBASE_MASK) >> REG_G2S_DB_BG3CNT_CHARBASE_SHIFT;

        return (void*)(HW_DB_BG_VRAM + offset * 0x4000);
    }
    return 0;
}
