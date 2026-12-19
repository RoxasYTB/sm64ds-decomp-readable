#include "engine/task/background_job.h"
#include "engine/heap/memory_api.h"
#include "audio/sound_player.h"
#include "nitro/fs/fs_archives.h"
#include "nitro/mb/mb_api.h"

extern void StartLink(void);
extern "C" {
extern void InitFileSystem(void);
}

extern void InitSound(void);
extern "C" {
extern int GetSoundMode(void);
extern void SetSoundMode(int mode);
}

extern "C" u32 FS_TryLoadTable(void *p_mem, u32 size);
extern "C" {
extern void LoadOverlay(int id);
extern void InitializeAssetHandleTable(void);
extern void UnloadOverlay(int id);
}

extern "C" void LoadFont(unsigned char id);

extern int OVERLAY_0_ID;
extern int OVERLAY_1_ID;
extern char sRomArchiveName[];

extern "C" void RunBootJob(int unused) {
    int isChild = MB_IsMultiBootChild();
    void *ptr;
    if (isChild) {
        StartLink();
        InitFileSystem();
        InitSound();
        SetSoundMode(GetSoundMode());
    }
    ptr = 0;
    if (!isChild) {
        int size = FS_TryLoadTable(0, 0);
        ptr = Memory::Allocate(size);
        FS_TryLoadTable(ptr, size);
    }
    LoadOverlay((int)&OVERLAY_0_ID);
    InitializeAssetHandleTable();
    UnloadOverlay((int)&OVERLAY_0_ID);
    if (ptr != 0) {
        FS_UnloadArchiveTables(FS_FindArchive(sRomArchiveName, 3));
        Memory::Deallocate(ptr);
    }
    LoadOverlay((int)&OVERLAY_1_ID);
    if (isChild) {
        Sound::LoadGroupAndSetBank(0x2f, 0x36);
    } else {
        Sound::LoadInitialGroup(0);
    }
    if (!isChild) {
        LoadFont(0);
    }
}
