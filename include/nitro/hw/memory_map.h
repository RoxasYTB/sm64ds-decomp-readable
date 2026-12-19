#ifndef NITRO_HW_MMAP_GLOBAL_H
#define NITRO_HW_MMAP_GLOBAL_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u32 SDK_AUTOLOAD_DTCM_START[];

#ifdef __cplusplus
}
#endif

#define HW_PLTT        0x05000000
#define HW_PLTT_SIZE   0x400
#define HW_BG_PLTT     0x05000000
#define HW_OBJ_PLTT    0x05000200
#define HW_DB_BG_PLTT  0x05000400
#define HW_DB_OBJ_PLTT 0x05000600

#define HW_OAM      0x07000000
#define HW_OAM_SIZE 0x400
#define HW_DB_OAM   0x07000400

#define HW_BG_VRAM     0x06000000
#define HW_DB_BG_VRAM  0x06200000
#define HW_OBJ_VRAM    0x06400000
#define HW_DB_OBJ_VRAM 0x06600000

#define HW_LCDC_VRAM      0x06800000
#define HW_LCDC_VRAM_SIZE 0xa4000

#define HW_MAIN_MEM  0x02000000

#define HW_MAIN_MEM_END      (HW_MAIN_MEM + 0x00400000)
#define HW_MAIN_MEM_DEBUGGER (HW_MAIN_MEM + 0x00700000)
#define HW_MAIN_MEM_SHARED   (HW_MAIN_MEM + 0x007ff000)

#define HW_ITCM      0x01ff8000
#define HW_ITCM_SIZE 0x8000
#define HW_ITCM_END  (HW_ITCM + HW_ITCM_SIZE)
#define HW_WRAM      0x037f8000

#define HW_REG_BASE  0x04000000
#define HW_IOREG     HW_REG_BASE
#define HW_ITCM_IMAGE 0x01000000
#define HW_MAIN_MEM_SUB 0x027c0000
#define HW_BIOS      0xffff0000
#define HW_CTRDG_ROM 0x08000000

#define HW_DTCM      ((u32)SDK_AUTOLOAD_DTCM_START)
#define HW_DTCM_SIZE 0x4000
#define HW_DTCM_END  (HW_DTCM + HW_DTCM_SIZE)

#endif
