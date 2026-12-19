#include "nitro/card/card_rom.h"
#include "nitro/fs/overlay.h"
#include "nitro/mi/memory.h"
#include "nitro/fs/file.h"
#include "private/fs_rom.h"

#define OVERLAY_HEADER_SIZE 0x20

extern int myFS_OpenFileDirect(FSFile *p_file, FSArchive *p_arc, u32 image_top, u32 image_bottom,
                               u32 file_index);
extern int myFS_ReadFile(FSFile *p_file, void *dst, int len);

int myFS_LoadOverlayInfoFromCard(FSOverlayInfo *info, int flag, int index, FSArchive *archive, u32 ovt9Offset,
                  u32 ovt9Size, u32 ovt7Offset, u32 ovt7Size) {
    FSFile file;
    u32 off;
    u32 base;
    u32 size;
    if (flag == 0) {
        size = ovt9Size;
        base = ovt9Offset;
    } else {
        size = ovt7Size;
        base = ovt7Offset;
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

int myFS_LoadOverlayInfo(FSOverlayInfo *info, int flag, int index) {
    struct CARDRomRegion *base = (flag == 0) ? &fsi_ovt9 : &fsi_ovt7;
    u32 ptr = base->offset;
    if (ptr != 0) {
        u32 off = index << 5;
        if (off >= base->length)
            return 0;
        MI_CpuCopy8((void *)(ptr + off), &info->header, OVERLAY_HEADER_SIZE);
        info->target = flag;
        return 1;
    }
    {
        const CARDRomRegion *const p_ovt9 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM9);
        const CARDRomRegion *const p_ovt7 = CARD_GetRomRegionOVT(MI_PROCESSOR_ARM7);
        return myFS_LoadOverlayInfoFromCard(info, flag, index, &fsi_arc_rom, p_ovt9->offset, p_ovt9->length,
                             p_ovt7->offset, p_ovt7->length);
    }
}
