#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"

#define BITS_PER_BYTE 8

#define FS_TABLE_ALIGN 32

extern "C" {
#define ALIGN_BYTE(n, a) (((u32)(n) + (a) - 1) & ~((a) - 1))

extern u8 s_archive_list[];
extern FSDirPos s_current_dir_pos;

int FSi_TranslateCommand(FSFile* p_file, int command);
void FSi_ReleaseCommand(FSFile* p_file, int ret);
void FSi_AppendToList(FSFile* elem, FSFile* list);

u32 FSi_GetPackedName(const char* name, int name_len);
int FSi_ReadMemCallback(FSArchive* p_arc, void* dst, u32 pos, u32 size);
int FSi_WriteMemCallback(FSArchive* p_arc, const void* src, u32 pos, u32 size);
int FSi_ReadMemoryCore(FSArchive* p_arc, void* dst, u32 pos, u32 size);
FSFile* FSi_NextCommand(FSArchive* p_arc);
void FSi_ExecuteAsyncCommand(FSFile* p_file);
int FSi_ExecuteSyncCommand(FSFile* p_file);
int FSi_SendCommand(FSFile* p_file, int command);

static inline int FS_IsArchiveLoaded(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_LOADED) ? 1 : 0;
}

static inline int FS_IsArchiveTableLoaded(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_TABLE_LOAD) ? 1 : 0;
}

static inline int FS_IsArchiveSuspended(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_SUSPEND) ? 1 : 0;
}

static inline int FSi_IsArchiveRunning(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_RUNNING) != 0;
}

static inline int FSi_IsArchiveSuspending(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_SUSPENDING) != 0;
}

static inline int FSi_IsArchiveCanceling(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_CANCELING) != 0;
}

static inline int FS_IsCanceling(volatile const FSFile* p_file)
{
    return (p_file->stat & FS_FILE_STATUS_CANCEL) ? 1 : 0;
}

static inline int FS_IsFileSyncMode(volatile const FSFile* p_file)
{
    return (p_file->stat & FS_FILE_STATUS_SYNC) ? 1 : 0;
}

static inline int FSi_IsArchiveAsync(volatile const FSArchive* p_arc)
{
    return (p_arc->flag & FS_ARCHIVE_FLAG_IS_ASYNC) != 0;
}

static inline int FS_IsSucceeded(volatile const FSFile* p_file)
{
    return (p_file->error == FS_RESULT_SUCCESS) ? 1 : 0;
}

static inline u32 FS_GetArchiveOffset(const FSArchive* p_arc, u32 pos)
{
    return p_arc->base + pos;
}

u32 FSi_GetPackedName(const char* name, int name_len)
{
    u32 ret = 0;
    if (name_len <= FS_ARCHIVE_NAME_LEN_MAX) {
        int i = 0;
        if (name_len > 0) {
            int shift = 0;
            do {
                u32 c = (u8)name[i];
                u32 lc;
                if (c == 0)
                    break;
                lc = c - 'A';
                if (lc <= 'Z' - 'A')
                    lc = lc + 'a';
                else
                    lc = lc + 'A';
                i++;
                ret |= lc << shift;
                shift += BITS_PER_BYTE;
            } while (i < name_len);
        }
    }
    return ret;
}

int FSi_ReadMemCallback(FSArchive* p_arc, void* dst, u32 pos, u32 size)
{
    MI_CpuCopy8((const void*)FS_GetArchiveOffset(p_arc, pos), dst, size);
    return FS_RESULT_SUCCESS;
}

int FSi_WriteMemCallback(FSArchive* p_arc, const void* src, u32 pos, u32 size)
{
    MI_CpuCopy8(src, (void*)FS_GetArchiveOffset(p_arc, pos), size);
    return FS_RESULT_SUCCESS;
}

int FSi_ReadMemoryCore(FSArchive* p_arc, void* dst, u32 pos, u32 size)
{
    MI_CpuCopy8((const void*)pos, dst, size);
    return FS_RESULT_SUCCESS;
}

FSArchive* FS_FindArchive(const char* name, int name_len)
{
    u32 pack = FSi_GetPackedName(name, name_len);
    OSIntrMode bak_psr = OS_DisableInterrupts();
    FSArchive* p_arc = *(FSArchive**)s_archive_list;
    while (p_arc != 0 && p_arc->name.pack != pack) {
        p_arc = p_arc->next;
    }
    OS_RestoreInterrupts(bak_psr);
    return p_arc;
}

FSFile* FSi_NextCommand(FSArchive* p_arc)
{
    OSIntrMode bak_psr = OS_DisableInterrupts();
    if (FSi_IsArchiveCanceling(p_arc)) {
        FSFile *p, *q;
        p_arc->flag &= ~FS_ARCHIVE_FLAG_CANCELING;
        for (p = p_arc->list.next; p; p = q) {
            q = p->link.next;
            if (FS_IsCanceling(p)) {
                if (p_arc->list.next == p)
                    p_arc->list.next = q;
                FSi_ReleaseCommand(p, FS_RESULT_CANCELED);
                if (!q)
                    q = p_arc->list.next;
            }
        }
    }
    if (!FS_IsArchiveSuspended(p_arc)) {
        FSFile* p_file = p_arc->list.next;
        if (p_file != 0) {
            const int is_start = !FSi_IsArchiveRunning(p_arc);
            if (is_start)
                p_arc->flag |= FS_ARCHIVE_FLAG_RUNNING;
            OS_RestoreInterrupts(bak_psr);
            if (is_start) {
                if (p_arc->proc_flag & FS_ARCHIVE_PROC_ACTIVATE)
                    (*p_arc->proc)(p_file, FS_COMMAND_ACTIVATE);
            }
            if (FS_IsFileSyncMode(p_file)) {
                OS_WakeupThread(&p_file->queue);
                return 0;
            }
            return p_file;
        }
    }
    if (FSi_IsArchiveRunning(p_arc)) {
        p_arc->flag &= ~FS_ARCHIVE_FLAG_RUNNING;
        if (p_arc->proc_flag & FS_ARCHIVE_PROC_IDLE) {
            FSFile tmp;
            FS_InitFile(&tmp);
            tmp.arc = p_arc;
            (*p_arc->proc)(&tmp, FS_COMMAND_IDLE);
        }
    }
    if (FSi_IsArchiveSuspending(p_arc)) {
        p_arc->flag &= ~FS_ARCHIVE_FLAG_SUSPENDING;
        p_arc->flag |= FS_ARCHIVE_FLAG_SUSPEND;
        OS_WakeupThread(&p_arc->stat_q);
    }
    OS_RestoreInterrupts(bak_psr);
    return 0;
}

void FSi_ExecuteAsyncCommand(FSFile* p_file)
{
    FSArchive* const p_arc = p_file->arc;
    while (p_file) {
        OSIntrMode bak_psr = OS_DisableInterrupts();
        if (FS_IsFileSyncMode(p_file)) {
            OS_WakeupThread(&p_file->queue);
            break;
        }
        p_file->stat |= FS_FILE_STATUS_ASYNC;
        OS_RestoreInterrupts(bak_psr);
        if (FSi_TranslateCommand(p_file, p_file->command) == FS_RESULT_PROC_ASYNC)
            break;
        p_file = FSi_NextCommand(p_arc);
    }
}

int FSi_ExecuteSyncCommand(FSFile* p_file)
{
    FSFile* p_target;
    int ret = FSi_TranslateCommand(p_file, p_file->command);
    FSi_ReleaseCommand(p_file, ret);
    p_target = FSi_NextCommand(p_file->arc);
    if (p_target != 0)
        FSi_ExecuteAsyncCommand(p_target);
    return FS_IsSucceeded(p_file);
}

int FSi_SendCommand(FSFile* p_file, int command)
{
    FSArchive* p_arc = p_file->arc;
    const int bit = 1 << command;
    p_file->command = command;
    p_file->error = FS_RESULT_BUSY;
    p_file->stat |= FS_FILE_STATUS_BUSY;
    {
        OSIntrMode bak_psr = OS_DisableInterrupts();
        if (p_arc->flag & FS_ARCHIVE_FLAG_UNLOADING) {
            FSi_ReleaseCommand(p_file, FS_RESULT_CANCELED);
            OS_RestoreInterrupts(bak_psr);
            return 0;
        }
        if ((bit & FS_ARCHIVE_PROC_SYNC) != 0)
            p_file->stat |= FS_FILE_STATUS_SYNC;
        FSi_AppendToList(p_file, (FSFile*)&p_arc->list);
        if (!FSi_IsArchiveRunning(p_arc)) {
            p_arc->flag |= FS_ARCHIVE_FLAG_RUNNING;
            OS_RestoreInterrupts(bak_psr);
            if (p_arc->proc_flag & FS_ARCHIVE_PROC_ACTIVATE)
                (*p_arc->proc)(p_file, FS_COMMAND_ACTIVATE);
            if (!FS_IsFileSyncMode(p_file)) {
                FSi_ExecuteAsyncCommand(p_file);
                return 1;
            }
        } else if (!FS_IsFileSyncMode(p_file)) {
            OS_RestoreInterrupts(bak_psr);
            return 1;
        } else {
            do {
                OS_SleepThread(&p_file->queue);
            } while (p_file != p_arc->list.next);
            OS_RestoreInterrupts(bak_psr);
        }
    }
    return FSi_ExecuteSyncCommand(p_file);
}

void FS_NotifyArchiveAsyncEnd(FSArchive* p_arc, int ret)
{
    if (FSi_IsArchiveAsync(p_arc)) {
        FSFile* p_file = p_arc->list.next;
        p_arc->flag &= ~FS_ARCHIVE_FLAG_IS_ASYNC;
        FSi_ReleaseCommand(p_file, ret);
        p_file = FSi_NextCommand(p_arc);
        if (p_file)
            FSi_ExecuteAsyncCommand(p_file);
    } else {
        FSFile* p_file = p_arc->list.next;
        OSIntrMode bak_psr = OS_DisableInterrupts();
        p_file->error = ret;
        p_arc->flag &= ~FS_ARCHIVE_FLAG_IS_SYNC;
        OS_WakeupThread(&p_arc->sync_q);
        OS_RestoreInterrupts(bak_psr);
    }
}

void FS_InitArchive(FSArchive* p_arc)
{
    MI_CpuClear8(p_arc, sizeof(FSArchive));
    p_arc->sync_q = 0;
    p_arc->stat_q = 0;
}

int FS_RegisterArchiveName(FSArchive* p_arc, const char* name, int name_len)
{
    int ret = 0;
    OSIntrMode bak_psr = OS_DisableInterrupts();
    if (!FS_FindArchive(name, name_len)) {
        FSArchive* p_tail = *(FSArchive**)s_archive_list;
        if (!p_tail) {
            *(FSArchive**)s_archive_list = p_arc;
            s_current_dir_pos.arc = p_arc;
            s_current_dir_pos.pos = 0;
            s_current_dir_pos.index = 0;
            s_current_dir_pos.own_id = 0;
        } else {
            while (p_tail->next)
                p_tail = p_tail->next;
            p_tail->next = p_arc;
            p_arc->prev = p_tail;
        }
        p_arc->name.pack = FSi_GetPackedName(name, name_len);
        ret = 1;
    }
    OS_RestoreInterrupts(bak_psr);
    return ret;
}

void FS_ReleaseArchiveName(FSArchive* p_arc)
{
    if (p_arc->name.pack) {
        OSIntrMode bak_psr = OS_DisableInterrupts();
        if (p_arc->next)
            p_arc->next->prev = p_arc->prev;
        if (p_arc->prev)
            p_arc->prev->next = p_arc->next;
        p_arc->name.pack = 0;
        p_arc->next = p_arc->prev = 0;
        p_arc->flag &= ~FS_ARCHIVE_FLAG_REGISTER;
        if (s_current_dir_pos.arc == p_arc) {
            s_current_dir_pos.arc = *(FSArchive**)s_archive_list;
            s_current_dir_pos.pos = 0;
            s_current_dir_pos.index = 0;
            s_current_dir_pos.own_id = 0;
        }
        OS_RestoreInterrupts(bak_psr);
    }
}

int FS_LoadArchive(
        FSArchive* p_arc,
        u32 base,
        u32 fat,
        u32 fat_size,
        u32 fnt,
        u32 fnt_size,
        FS_ARCHIVE_READ_FUNC read_func,
        FS_ARCHIVE_WRITE_FUNC write_func
)
{
    p_arc->base = base;
    p_arc->fat_size = fat_size;
    p_arc->fat = p_arc->fat_bak = fat;
    p_arc->fnt_size = fnt_size;
    p_arc->fnt = p_arc->fnt_bak = fnt;
    p_arc->read_func = read_func ? read_func : FSi_ReadMemCallback;
    p_arc->write_func = write_func ? write_func : FSi_WriteMemCallback;
    p_arc->table_func = p_arc->read_func;
    p_arc->load_mem = 0;
    p_arc->flag |= FS_ARCHIVE_FLAG_LOADED;
    return 1;
}

int FS_UnloadArchive(FSArchive* p_arc)
{
    OSIntrMode bak_psr = OS_DisableInterrupts();
    if (FS_IsArchiveLoaded(p_arc)) {
        if (FS_IsArchiveTableLoaded(p_arc)) {
        }
        {
            FSFile *p, *q;
            FS_SuspendArchive(p_arc);
            p_arc->flag |= FS_ARCHIVE_FLAG_UNLOADING;
            for (p = p_arc->list.next; p; p = q) {
                q = p->link.next;
                FSi_ReleaseCommand(p, FS_RESULT_CANCELED);
            }
            p_arc->list.next = 0;
        }
        p_arc->base = 0;
        p_arc->fat = 0;
        p_arc->fat_size = 0;
        p_arc->fnt = 0;
        p_arc->fnt_size = 0;
        p_arc->fat_bak = p_arc->fnt_bak = 0;
        p_arc->flag &= ~(FS_ARCHIVE_FLAG_CANCELING | FS_ARCHIVE_FLAG_LOADED | FS_ARCHIVE_FLAG_UNLOADING);
    }
    OS_RestoreInterrupts(bak_psr);
    return 1;
}

u32 FS_LoadArchiveTables(FSArchive* p_arc, void* p_mem, u32 max_size_value)
{
    u32 total_size = ALIGN_BYTE(p_arc->fat_size + p_arc->fnt_size + FS_TABLE_ALIGN, FS_TABLE_ALIGN);
    if (total_size <= max_size_value) {
        u8* p_cache = (u8*)ALIGN_BYTE(p_mem, FS_TABLE_ALIGN);
        FSFile tmp;
        FS_InitFile(&tmp);
        FS_OpenFileDirect(&tmp, p_arc, p_arc->fat, p_arc->fat + p_arc->fat_size, ~0);
        FS_ReadFile(&tmp, p_cache, p_arc->fat_size);
        FS_CloseFile(&tmp);
        p_arc->fat = (u32)p_cache;
        p_cache += p_arc->fat_size;
        FS_OpenFileDirect(&tmp, p_arc, p_arc->fnt, p_arc->fnt + p_arc->fnt_size, ~0);
        FS_ReadFile(&tmp, p_cache, p_arc->fnt_size);
        FS_CloseFile(&tmp);
        p_arc->fnt = (u32)p_cache;
        p_arc->load_mem = p_mem;
        p_arc->table_func = FSi_ReadMemoryCore;
        p_arc->flag |= FS_ARCHIVE_FLAG_TABLE_LOAD;
    }
    return total_size;
}

void* FS_UnloadArchiveTables(FSArchive* p_arc)
{
    void* ret = 0;
    if (FS_IsArchiveLoaded(p_arc)) {
        int bak_stat = FS_SuspendArchive(p_arc);
        if (FS_IsArchiveTableLoaded(p_arc)) {
            p_arc->flag &= ~FS_ARCHIVE_FLAG_TABLE_LOAD;
            ret = p_arc->load_mem;
            p_arc->load_mem = 0;
            p_arc->fat = p_arc->fat_bak;
            p_arc->fnt = p_arc->fnt_bak;
            p_arc->table_func = p_arc->read_func;
        }
        if (bak_stat)
            FS_ResumeArchive(p_arc);
    }
    return ret;
}

int FS_SuspendArchive(FSArchive* p_arc)
{
    OSIntrMode bak_psr = OS_DisableInterrupts();
    const int bak_stat = !FS_IsArchiveSuspended(p_arc);
    if (bak_stat) {
        if (FSi_IsArchiveRunning(p_arc)) {
            p_arc->flag |= FS_ARCHIVE_FLAG_SUSPENDING;
            do {
                OS_SleepThread(&p_arc->stat_q);
            } while (FSi_IsArchiveSuspending(p_arc));
        } else {
            p_arc->flag |= FS_ARCHIVE_FLAG_SUSPEND;
        }
    }
    OS_RestoreInterrupts(bak_psr);
    return bak_stat;
}

int FS_ResumeArchive(FSArchive* p_arc)
{
    FSFile* p_target = 0;
    OSIntrMode bak_psr = OS_DisableInterrupts();
    const int bak_stat = !FS_IsArchiveSuspended(p_arc);
    if (!bak_stat) {
        p_arc->flag &= ~FS_ARCHIVE_FLAG_SUSPEND;
        p_target = FSi_NextCommand(p_arc);
    }
    OS_RestoreInterrupts(bak_psr);
    if (p_target)
        FSi_ExecuteAsyncCommand(p_target);
    return bak_stat;
}

void FS_SetArchiveProc(FSArchive* p_arc, FS_ARCHIVE_PROC_FUNC proc, u32 flags)
{
    if (!flags)
        proc = 0;
    else if (!proc)
        flags = 0;
    p_arc->proc = proc;
    p_arc->proc_flag = flags;
}
}

u8 s_archive_list[0x10];
