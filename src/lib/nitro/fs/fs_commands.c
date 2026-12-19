#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/fs/fs_internal_views.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"

extern int (*const g_fs_default_commands[])(FSFile* file);

void FSi_CutFromList(FSFile* elem);

void FSi_ReleaseCommand(FSFile* file, int result)
{
    FSi_CutFromList(file);
    file->stat
            &= ~(FS_FILE_STATUS_CANCEL | FS_FILE_STATUS_BUSY | FS_FILE_STATUS_SYNC | FS_FILE_STATUS_ASYNC);
    file->error = result;
    OS_WakeupThread(&file->queue);
}

int FSi_TranslateCommand(FSFile* file, int command)
{
    FSArchive* arc_ptr;
    u32 stat;
    int result;
    int bit;
    OSIntrMode saved_irq;
    int sync;
    int busy;

    stat = file->stat;
    sync = 1;
    arc_ptr = file->arc;
    bit = 1 << command;
    if ((stat & FS_FILE_STATUS_SYNC) == 0)
        sync = 0;

    if (sync) {
        arc_ptr->flag |= FS_ARCHIVE_FLAG_IS_SYNC;
    } else {
        arc_ptr->flag |= FS_ARCHIVE_FLAG_IS_ASYNC;
    }

    if (arc_ptr->proc_flag & bit) {
        result = arc_ptr->proc(file, command);
        switch (result) {
            case FS_RESULT_SUCCESS:
            case FS_RESULT_FAILURE:
            case FS_RESULT_UNSUPPORTED:
                file->error = result;
                break;
            case FS_RESULT_PROC_UNKNOWN:
                arc_ptr->proc_flag &= ~bit;
                result = FS_RESULT_PROC_DEFAULT;
                break;
        }
    } else {
        result = FS_RESULT_PROC_DEFAULT;
    }

    if (result == FS_RESULT_PROC_DEFAULT)
        result = g_fs_default_commands[command](file);

    if (result == FS_RESULT_PROC_ASYNC) {
        int sync_mode = (file->stat & FS_FILE_STATUS_SYNC) ? 1 : 0;
        if (sync_mode != 0) {
            u16* queue;
            saved_irq = OS_DisableInterrupts();
            queue = &arc_ptr->sync_q;
            while ((busy = (arc_ptr->flag & FS_ARCHIVE_FLAG_IS_SYNC) ? 1 : 0) != 0)
                OS_SleepThread(queue);
            result = file->error;
            OS_RestoreInterrupts(saved_irq);
        }
    } else {
        int sync_mode = (file->stat & FS_FILE_STATUS_SYNC) ? 1 : 0;
        if (sync_mode == 0) {
            arc_ptr->flag &= ~FS_ARCHIVE_FLAG_IS_ASYNC;
            FSi_ReleaseCommand(file, result);
        } else {
            arc_ptr->flag &= ~FS_ARCHIVE_FLAG_IS_SYNC;
            file->error = result;
        }
    }

    return result;
}
