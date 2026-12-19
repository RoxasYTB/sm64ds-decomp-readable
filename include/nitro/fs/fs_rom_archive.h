#ifndef PRIVATE_FS_ROM_H
#define PRIVATE_FS_ROM_H

#include "base_types.h"
#include "nitro/card/card_rom_read.h"
#include "nitro/fs/fs_internal_views.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u32 fsi_default_dma_no;
extern s32 fsi_card_lock_id;
extern CARDRomRegion fsi_ovt9;
extern CARDRomRegion fsi_ovt7;
extern FSArchive fsi_arc_rom;

void FSi_InitRom(u32 default_dma_no);

#ifdef __cplusplus
}
#endif

#endif
