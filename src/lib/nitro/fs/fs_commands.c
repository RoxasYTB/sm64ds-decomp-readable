#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/fs/fs_internal_views.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"

extern int (*const g_fs_default_commands[])(FSFile* p_file);

void FSi_CutFromList(FSFile* elem);

void FSi_ReleaseCommand(FSFile* p_file, int ret)
{
    FSi_CutFromList(p_file);
    p_file->stat
            &= ~(FS_FILE_STATUS_CANCEL | FS_FILE_STATUS_BUSY | FS_FILE_STATUS_SYNC | FS_FILE_STATUS_ASYNC);
    p_file->error = ret;
    OS_WakeupThread(&p_file->queue);
}

int FSi_TranslateCommand(FSFile* p_file, int command)
{
    FSArchive* p_arc;
    u32 stat;
    int ret;
    int bit;
    OSIntrMode irq;
    int sync;
    int busy;

    stat = p_file->stat;
    sync = 1;
    p_arc = p_file->arc;
    bit = 1 << command;
    if ((stat & FS_FILE_STATUS_SYNC) == 0)
        sync = 0;

    if (sync) {
        p_arc->flag |= FS_ARCHIVE_FLAG_IS_SYNC;
    } else {
        p_arc->flag |= FS_ARCHIVE_FLAG_IS_ASYNC;
    }

    if (p_arc->proc_flag & bit) {
        ret = p_arc->proc(p_file, command);
        switch (ret) {
            case FS_RESULT_SUCCESS:
            case FS_RESULT_FAILURE:
            case FS_RESULT_UNSUPPORTED:
                p_file->error = ret;
                break;
            case FS_RESULT_PROC_UNKNOWN:
                p_arc->proc_flag &= ~bit;
                ret = FS_RESULT_PROC_DEFAULT;
                break;
        }
    } else {
        ret = FS_RESULT_PROC_DEFAULT;
    }

    if (ret == FS_RESULT_PROC_DEFAULT)
        ret = g_fs_default_commands[command](p_file);

    if (ret == FS_RESULT_PROC_ASYNC) {
        int sync_mode = (p_file->stat & FS_FILE_STATUS_SYNC) ? 1 : 0;
        if (sync_mode != 0) {
            u16* queue;
            irq = OS_DisableInterrupts();
            queue = &p_arc->sync_q;
            while ((busy = (p_arc->flag & FS_ARCHIVE_FLAG_IS_SYNC) ? 1 : 0) != 0)
                OS_SleepThread(queue);
            ret = p_file->error;
            OS_RestoreInterrupts(irq);
        }
    } else {
        int sync_mode = (p_file->stat & FS_FILE_STATUS_SYNC) ? 1 : 0;
        if (sync_mode == 0) {
            p_arc->flag &= ~FS_ARCHIVE_FLAG_IS_ASYNC;
            FSi_ReleaseCommand(p_file, ret);
        } else {
            p_arc->flag &= ~FS_ARCHIVE_FLAG_IS_SYNC;
            p_file->error = ret;
        }
    }

    return ret;
}
