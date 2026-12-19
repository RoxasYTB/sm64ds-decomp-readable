#include "base_types.h"
#include "nitro/card/card_rom_read.h"
#include "nitro/os/os_spin_locks.h"
#include "nitro/fs/fs_internal_views.h"
#include "nitro/fs/fs_rom_archive.h"
#include "nitro/fs/fs_archives.h"

#define FS_ROM_NAME_LEN 3
#define CARD_ROM_REGION_UNSET 0xffffffff

char sFsRomArchiveName[] = "rom";

u32 fsi_default_dma_no;
s32 fsi_card_lock_id;
CARDRomRegion fsi_ovt9;
CARDRomRegion fsi_ovt7;
FSArchive fsi_arc_rom;

void CARD_Init(void);

void FSi_OnRomReadDone(void* p_arc);
int FSi_ReadRomCallback(FSArchive* p_arc, void* dst, u32 src, u32 len);
int FSi_WriteDummyCallback(FSArchive* p_arc, const void* src, u32 dst, u32 len);
int FSi_RomArchiveProc(FSFile* p_arc, int cmd);
u32 FS_TryLoadTable(void* p_mem, u32 size);

static inline void
CARD_ReadRomAsync(u32 dma, const void* src, void* dst, u32 len, MIDmaCallback callback, void* arg)
{
    CARDi_ReadRom(dma, src, dst, len, callback, arg, 1);
}

void FSi_OnRomReadDone(void* p_arc)
{
    FS_NotifyArchiveAsyncEnd((FSArchive*)p_arc, FS_RESULT_SUCCESS);
}

int FSi_ReadRomCallback(FSArchive* p_arc, void* dst, u32 src, u32 len)
{
    CARD_ReadRomAsync(fsi_default_dma_no, (const void*)src, dst, len, FSi_OnRomReadDone, p_arc);
    return FS_RESULT_PROC_ASYNC;
}

int FSi_WriteDummyCallback(FSArchive* p_arc, const void* src, u32 dst, u32 len)
{
    return FS_RESULT_FAILURE;
}

int FSi_RomArchiveProc(FSFile* p_arc, int cmd)
{
    switch (cmd) {
        case FS_COMMAND_ACTIVATE:
            CARD_LockRom((u16)fsi_card_lock_id);
            return FS_RESULT_SUCCESS;
        case FS_COMMAND_IDLE:
            CARD_UnlockRom((u16)fsi_card_lock_id);
            return FS_RESULT_SUCCESS;
        case FS_COMMAND_WRITEFILE:
            return FS_RESULT_UNSUPPORTED;
        default:
            return FS_RESULT_PROC_UNKNOWN;
    }
}

void FSi_InitRom(u32 default_dma_no)
{
    fsi_default_dma_no = default_dma_no;
    fsi_card_lock_id = OS_GetLockID();
    fsi_ovt9.offset = 0;
    fsi_ovt9.length = 0;
    fsi_ovt7.offset = 0;
    fsi_ovt7.length = 0;

    CARD_Init();

    {
        const CARDRomRegion* const fnt = CARD_GetRomRegionFNT();
        const CARDRomRegion* const fat = CARD_GetRomRegionFAT();

        FS_InitArchive(&fsi_arc_rom);
        FS_RegisterArchiveName(&fsi_arc_rom, sFsRomArchiveName, FS_ROM_NAME_LEN);

        if (fnt->offset == CARD_ROM_REGION_UNSET || fnt->offset == 0 || fat->offset == CARD_ROM_REGION_UNSET
            || fat->offset == 0) {
            return;
        }
        FS_SetArchiveProc(
                &fsi_arc_rom,
                FSi_RomArchiveProc,
                FS_ARCHIVE_PROC_WRITEFILE | FS_ARCHIVE_PROC_ACTIVATE | FS_ARCHIVE_PROC_IDLE
        );
        FS_LoadArchive(
                &fsi_arc_rom,
                0,
                fat->offset,
                fat->length,
                fnt->offset,
                fnt->length,
                FSi_ReadRomCallback,
                FSi_WriteDummyCallback
        );
    }
}

u32 FS_TryLoadTable(void* p_mem, u32 size)
{
    return FS_LoadArchiveTables(&fsi_arc_rom, p_mem, size);
}
