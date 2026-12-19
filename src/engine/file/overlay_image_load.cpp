#include "engine/file/file_system.h"
#include "nitro/isd/isd_debugger.h"

static inline u32 FS_GetFileImageTop(volatile const FSFile* file_ptr)
{
    return file_ptr->prop.file.top;
}

int myFS_LoadOverlayImage(FSOverlayInfo* ovi)
{
    FSFile file_ptr[1];
    FS_InitFile(file_ptr);

    if (!myFS_OpenFileFast(file_ptr, FS_GetOverlayFileID(ovi))) {
        return 0;
    }

    FS_ClearOverlayImage(ovi);
    myFS_ReadFile(file_ptr, FS_GetOverlayAddress(ovi), FS_GetLength(file_ptr));
    _ISDbgLib_RegistOverlayInfo(
            (ovi->target == MI_PROCESSOR_ARM9) ? OVERLAYPROC_ARM9 : OVERLAYPROC_ARM7,
            (u32)FS_GetOverlayAddress(ovi),
            FS_GetFileImageTop(file_ptr),
            FS_GetOverlayImageSize(ovi)
    );
    FS_CloseFile(file_ptr);
    return 1;
}
