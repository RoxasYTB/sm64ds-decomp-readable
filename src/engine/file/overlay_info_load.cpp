#include "nitro/card/card_rom_read.h"
#include "nitro/fs/fs_overlays.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/fs/fs_rom_archive.h"
#include "engine/file/file_system.h"

#define OVERLAY_HEADER_SIZE 0x20

int my_fs_load_overlay_info_from_card(
        FSOverlayInfo* info,
        int flag,
        int index,
        FSArchive* archive,
        u32 ovt9_offset,
        u32 ovt9_size,
        u32 ovt7_offset,
        u32 ovt7_size
)
{
    FSFile file;
    u32 off;
    u32 base;
    u32 size;
    if (flag == 0) {
        size = ovt9_size;
        base = ovt9_offset;
    } else {
        size = ovt7_size;
        base = ovt7_offset;
    }
    off = index << 5;
    if (off >= size)
        return 0;
    FS_InitFile(&file);
    myFS_OpenFileDirect(&file, archive, base + off, base + size, -1);
    myFS_ReadFile(&file, &info->header, OVERLAY_HEADER_SIZE);
    FS_CloseFile(&file);
    info->target = flag;
    return 1;
}

int myFS_LoadOverlayInfo(FSOverlayInfo* info, int flag, int index)
{
    struct CARDRomRegion* base = (flag == 0) ? &g_fs_overlay_table9 : &g_fs_overlay_table7;
    u32 ptr = base->offset;
    if (ptr != 0) {
        u32 off = index << 5;
        if (off >= base->length)
            return 0;
        MI_CpuCopy8((void*)(ptr + off), &info->header, OVERLAY_HEADER_SIZE);
        info->target = flag;
        return 1;
    }
    {
        const CARDRomRegion* const p_ovt9 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM9);
        const CARDRomRegion* const p_ovt7 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM7);
        return my_fs_load_overlay_info_from_card(
                info,
                flag,
                index,
                &g_fs_rom_archive,
                p_ovt9->offset,
                p_ovt9->length,
                p_ovt7->offset,
                p_ovt7->length
        );
    }
}
