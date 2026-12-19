#ifndef PRIVATE_FS_ROM_H
#define PRIVATE_FS_ROM_H

#include "base_types.h"
#include "nitro/card/card_rom_read.h"
#include "nitro/fs/fs_internal_views.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u32 g_fs_default_dma_no;
extern s32 g_fs_card_lock_id;
extern CARDRomRegion g_fs_overlay_table9;
extern CARDRomRegion g_fs_overlay_table7;
extern FSArchive g_fs_rom_archive;

void FSi_InitRom(u32 default_dma_no);

#ifdef __cplusplus
}
#endif

#endif
