#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/fs/fs_rom_archive.h"
#include "nitro/fs/fs_internal_views.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define FS_COMMAND_INVALID 12

extern FSDirPos s_current_dir_pos;

BOOL FSi_SendCommand(FSFile* file_ptr, int command);
BOOL FSi_ExecuteSyncCommand(FSFile* file_ptr);

static inline BOOL FS_IsBusy(volatile const FSFile* file_ptr)
{
    return (file_ptr->stat & FS_FILE_STATUS_BUSY) ? TRUE : FALSE;
}

static inline BOOL FS_IsSucceeded(volatile const FSFile* file_ptr)
{
    return (file_ptr->error == FS_RESULT_SUCCESS) ? TRUE : FALSE;
}

static inline BOOL FS_IsArchiveLoaded(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_LOADED) ? TRUE : FALSE;
}

static inline BOOL FSi_IsSlash(u32 c)
{
    return (c == '/') || (c == '\\');
}

static inline u8 MI_ReadByte(const void* address)
{
    return *(u8*)address;
}

static BOOL s_fs_initialized = FALSE;

void FS_Init(u32 default_dma_no)
{
    if (!s_fs_initialized) {
        s_fs_initialized = TRUE;
        FSi_InitRom(default_dma_no);
    }
}

void FS_InitFile(FSFile* file_ptr)
{
    file_ptr->link.next = file_ptr->link.prev = NULL;
    file_ptr->queue = 0;
    file_ptr->arc = NULL;
    file_ptr->command = FS_COMMAND_INVALID;
    file_ptr->stat = 0;
}

static BOOL FSi_FindPath(FSFile* dir_ptr, const char* path, FSFileID* file_id_ptr, FSDirPos* dir_pos)
{
    FSDirPos pos;

    if (FSi_IsSlash(MI_ReadByte(path))) {
        pos.own_id = 0;
        pos.arc = s_current_dir_pos.arc;
        pos.pos = 0;
        pos.index = 0;
        ++path;
    } else {
        int ix;

        pos = s_current_dir_pos;
        for (ix = 0; ix <= FS_ARCHIVE_NAME_LEN_MAX; ++ix) {
            u32 c = MI_ReadByte(path + ix);
            if (!c || FSi_IsSlash(c))
                break;
            else if (c == ':') {
                FSArchive* const arc_ptr = FS_FindArchive(path, ix);
                if (!arc_ptr) {
                    return FALSE;
                } else if (!FS_IsArchiveLoaded(arc_ptr)) {
                    return FALSE;
                }

                pos.arc = arc_ptr;
                pos.pos = 0;
                pos.index = 0;
                pos.own_id = 0;
                path += ix + 1;

                if (FSi_IsSlash(MI_ReadByte(path)))
                    ++path;
                break;
            }
        }
    }

    dir_ptr->arc = pos.arc;
    dir_ptr->arg.findpath.path = path;
    dir_ptr->arg.findpath.pos = pos;

    if (dir_pos) {
        dir_ptr->arg.findpath.find_directory = TRUE;
        dir_ptr->arg.findpath.result.dir = dir_pos;
    } else {
        dir_ptr->arg.findpath.find_directory = FALSE;
        dir_ptr->arg.findpath.result.file = file_id_ptr;
    }

    return FSi_SendCommand(dir_ptr, FS_COMMAND_FINDPATH);
}

static s32 FSi_ReadFileCore(FSFile* file_ptr, void* dst, s32 len, BOOL async)
{
    const s32 pos = file_ptr->prop.file.pos;
    const s32 rest = (s32)file_ptr->prop.file.bottom - pos;
    const u32 org = len;

    if (len > rest)
        len = rest;
    if (len < 0)
        len = 0;

    file_ptr->arg.readfile.dst = dst;
    file_ptr->arg.readfile.len_org = org;
    file_ptr->arg.readfile.len = (len);

    if (!async)
        file_ptr->stat |= FS_FILE_STATUS_SYNC;

    FSi_SendCommand(file_ptr, FS_COMMAND_READFILE);

    if (!async) {
        if (FS_WaitAsync(file_ptr))
            len = (s32)file_ptr->prop.file.pos - pos;
        else
            len = -1;
    }
    return len;
}

BOOL FS_ConvertPathToFileID(FSFileID* file_id_ptr, const char* path)
{
    FSFile dir;
    FS_InitFile(&dir);

    if (!FSi_FindPath(&dir, path, file_id_ptr, NULL))
        return FALSE;

    return TRUE;
}

BOOL FS_OpenFileDirect(
        FSFile* file_ptr, FSArchive* arc_ptr, u32 image_top, u32 image_bottom, u32 file_index_value
)
{
    file_ptr->arc = arc_ptr;
    file_ptr->arg.openfiledirect.index = file_index_value;
    file_ptr->arg.openfiledirect.top = image_top;
    file_ptr->arg.openfiledirect.bottom = image_bottom;

    if (!FSi_SendCommand(file_ptr, FS_COMMAND_OPENFILEDIRECT))
        return FALSE;

    file_ptr->stat |= FS_FILE_STATUS_IS_FILE;
    file_ptr->stat &= ~FS_FILE_STATUS_IS_DIR;

    return TRUE;
}

BOOL FS_OpenFileFast(FSFile* file_ptr, FSFileID file_id)
{
    if (!file_id.arc)
        return FALSE;

    file_ptr->arc = file_id.arc;
    file_ptr->arg.openfilefast.id = file_id;

    if (!FSi_SendCommand(file_ptr, FS_COMMAND_OPENFILEFAST))
        return FALSE;

    file_ptr->stat |= FS_FILE_STATUS_IS_FILE;
    file_ptr->stat &= ~FS_FILE_STATUS_IS_DIR;

    return TRUE;
}

BOOL FS_OpenFile(FSFile* file_ptr, const char* path)
{
    FSFileID id;
    return (FS_ConvertPathToFileID(&id, path) && FS_OpenFileFast(file_ptr, id));
}

BOOL FS_CloseFile(FSFile* file_ptr)
{
    if (!FSi_SendCommand(file_ptr, FS_COMMAND_CLOSEFILE))
        return FALSE;

    file_ptr->arc = NULL;
    file_ptr->command = FS_COMMAND_INVALID;
    file_ptr->stat &= ~(FS_FILE_STATUS_IS_FILE | FS_FILE_STATUS_IS_DIR);

    return TRUE;
}

BOOL FS_GetPathName(FSFile* file_ptr, char* buf, u32 len)
{
    if (file_ptr->command != FS_COMMAND_GETPATH) {
        file_ptr->arg.getpath.total_len = 0;
        file_ptr->arg.getpath.dir_id = 0;
    }

    file_ptr->arg.getpath.buf = (u8*)buf;
    file_ptr->arg.getpath.buf_len = len;

    return FSi_SendCommand(file_ptr, FS_COMMAND_GETPATH);
}

BOOL FS_WaitAsync(FSFile* file_ptr)
{
    BOOL is_owner = FALSE;
    OSIntrMode saved_psr = OS_DisableInterrupts();

    if (FS_IsBusy(file_ptr)) {
        is_owner = (file_ptr->arc->list.next != file_ptr) ? TRUE : FALSE;
        if (is_owner)
            file_ptr->stat |= FS_FILE_STATUS_SYNC;
        do {
            OS_SleepThread(&file_ptr->queue);
        } while (FS_IsBusy(file_ptr));
    }
    OS_RestoreInterrupts(saved_psr);

    if (is_owner) {
        return FSi_ExecuteSyncCommand(file_ptr);
    }

    return FS_IsSucceeded(file_ptr);
}

s32 FS_ReadFileAsync(FSFile* file_ptr, void* dst, s32 len)
{
    return FSi_ReadFileCore(file_ptr, dst, len, TRUE);
}

s32 FS_ReadFile(FSFile* file_ptr, void* dst, s32 len)
{
    return FSi_ReadFileCore(file_ptr, dst, len, FALSE);
}

BOOL FS_SeekFile(FSFile* file_ptr, s32 byte_offset, FSSeekFileMode origin)
{
    switch (origin) {
        case FS_SEEK_SET:
            byte_offset += file_ptr->prop.file.top;
            break;
        case FS_SEEK_CUR:
            byte_offset += file_ptr->prop.file.pos;
            break;
        case FS_SEEK_END:
            byte_offset += file_ptr->prop.file.bottom;
            break;
        default:
            return FALSE;
    }

    if (byte_offset < file_ptr->prop.file.top)
        byte_offset = file_ptr->prop.file.top;

    if (byte_offset > (s32)file_ptr->prop.file.bottom)
        byte_offset = file_ptr->prop.file.bottom;

    file_ptr->prop.file.pos = byte_offset;

    return TRUE;
}
