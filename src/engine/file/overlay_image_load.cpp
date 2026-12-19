#include "engine/file/file_system.h"
#include "nitro/isd/isd_debugger.h"

static inline u32 FS_GetFileImageTop(volatile const FSFile *p_file) {
    return p_file->prop.file.top;
}

int myFS_LoadOverlayImage(FSOverlayInfo *p_ovi) {
    FSFile p_file[1];
    FS_InitFile(p_file);

    if (!myFS_OpenFileFast(p_file, FS_GetOverlayFileID(p_ovi))) {
        return 0;
    }

    FS_ClearOverlayImage(p_ovi);
    myFS_ReadFile(p_file, FS_GetOverlayAddress(p_ovi), FS_GetLength(p_file));
    _ISDbgLib_RegistOverlayInfo((p_ovi->target == MI_PROCESSOR_ARM9) ? OVERLAYPROC_ARM9
                                                                     : OVERLAYPROC_ARM7,
                                (u32)FS_GetOverlayAddress(p_ovi), FS_GetFileImageTop(p_file),
                                FS_GetOverlayImageSize(p_ovi));
    FS_CloseFile(p_file);
    return 1;
}
