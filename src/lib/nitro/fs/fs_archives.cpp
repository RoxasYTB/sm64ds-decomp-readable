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

int FSi_TranslateCommand(FSFile* file, int command);
void FSi_ReleaseCommand(FSFile* file, int result);
void FSi_AppendToList(FSFile* elem, FSFile* list);

u32 FSi_GetPackedName(const char* name, int name_length);
int FSi_ReadMemCallback(FSArchive* arc_ptr, void* dst, u32 pos, u32 size);
int FSi_WriteMemCallback(FSArchive* arc_ptr, const void* src, u32 pos, u32 size);
int FSi_ReadMemoryCore(FSArchive* arc_ptr, void* dst, u32 pos, u32 size);
FSFile* FSi_NextCommand(FSArchive* arc_ptr);
void FSi_ExecuteAsyncCommand(FSFile* file);
int FSi_ExecuteSyncCommand(FSFile* file);
int FSi_SendCommand(FSFile* file, int command);

static inline int FS_IsArchiveLoaded(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_LOADED) ? 1 : 0;
}

static inline int FS_IsArchiveTableLoaded(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_TABLE_LOAD) ? 1 : 0;
}

static inline int FS_IsArchiveSuspended(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_SUSPEND) ? 1 : 0;
}

static inline int FSi_IsArchiveRunning(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_RUNNING) != 0;
}

static inline int FSi_IsArchiveSuspending(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_SUSPENDING) != 0;
}

static inline int FSi_IsArchiveCanceling(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_CANCELING) != 0;
}

static inline int FS_IsCanceling(volatile const FSFile* file)
{
    return (file->stat & FS_FILE_STATUS_CANCEL) ? 1 : 0;
}

static inline int FS_IsFileSyncMode(volatile const FSFile* file)
{
    return (file->stat & FS_FILE_STATUS_SYNC) ? 1 : 0;
}

static inline int FSi_IsArchiveAsync(volatile const FSArchive* arc_ptr)
{
    return (arc_ptr->flag & FS_ARCHIVE_FLAG_IS_ASYNC) != 0;
}

static inline int FS_IsSucceeded(volatile const FSFile* file)
{
    return (file->error == FS_RESULT_SUCCESS) ? 1 : 0;
}

static inline u32 FS_GetArchiveOffset(const FSArchive* arc_ptr, u32 pos)
{
    return arc_ptr->base + pos;
}

u32 FSi_GetPackedName(const char* name, int name_length)
{
    u32 result = 0;
    if (name_length <= FS_ARCHIVE_NAME_LEN_MAX) {
        int ix = 0;
        if (name_length > 0) {
            int shift = 0;
            do {
                u32 c = (u8)name[ix];
                u32 lc;
                if (c == 0)
                    break;
                lc = c - 'A';
                if (lc <= 'Z' - 'A')
                    lc = lc + 'a';
                else
                    lc = lc + 'A';
                ix++;
                result |= lc << shift;
                shift += BITS_PER_BYTE;
            } while (ix < name_length);
        }
    }
    return result;
}

int FSi_ReadMemCallback(FSArchive* arc_ptr, void* dst, u32 pos, u32 size)
{
    MI_CpuCopy8((const void*)FS_GetArchiveOffset(arc_ptr, pos), dst, size);
    return FS_RESULT_SUCCESS;
}

int FSi_WriteMemCallback(FSArchive* arc_ptr, const void* src, u32 pos, u32 size)
{
    MI_CpuCopy8(src, (void*)FS_GetArchiveOffset(arc_ptr, pos), size);
    return FS_RESULT_SUCCESS;
}

int FSi_ReadMemoryCore(FSArchive* arc_ptr, void* dst, u32 pos, u32 size)
{
    MI_CpuCopy8((const void*)pos, dst, size);
    return FS_RESULT_SUCCESS;
}

FSArchive* FS_FindArchive(const char* name, int name_length)
{
    u32 pack = FSi_GetPackedName(name, name_length);
    OSIntrMode saved_psr = OS_DisableInterrupts();
    FSArchive* arc_ptr = *(FSArchive**)s_archive_list;
    while (arc_ptr != 0 && arc_ptr->name.pack != pack) {
        arc_ptr = arc_ptr->next;
    }
    OS_RestoreInterrupts(saved_psr);
    return arc_ptr;
}

FSFile* FSi_NextCommand(FSArchive* arc_ptr)
{
    OSIntrMode saved_psr = OS_DisableInterrupts();
    if (FSi_IsArchiveCanceling(arc_ptr)) {
        FSFile *p, *q;
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_CANCELING;
        for (p = arc_ptr->list.next; p; p = q) {
            q = p->link.next;
            if (FS_IsCanceling(p)) {
                if (arc_ptr->list.next == p)
                    arc_ptr->list.next = q;
                FSi_ReleaseCommand(p, FS_RESULT_CANCELED);
                if (!q)
                    q = arc_ptr->list.next;
            }
        }
    }
    if (!FS_IsArchiveSuspended(arc_ptr)) {
        FSFile* file = arc_ptr->list.next;
        if (file != 0) {
            const int is_start = !FSi_IsArchiveRunning(arc_ptr);
            if (is_start)
                arc_ptr->flag |= FS_ARCHIVE_FLAG_RUNNING;
            OS_RestoreInterrupts(saved_psr);
            if (is_start) {
                if (arc_ptr->proc_flag & FS_ARCHIVE_PROC_ACTIVATE)
                    (*arc_ptr->proc)(file, FS_COMMAND_ACTIVATE);
            }
            if (FS_IsFileSyncMode(file)) {
                OS_WakeupThread(&file->queue);
                return 0;
            }
            return file;
        }
    }
    if (FSi_IsArchiveRunning(arc_ptr)) {
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_RUNNING;
        if (arc_ptr->proc_flag & FS_ARCHIVE_PROC_IDLE) {
            FSFile idle_file;
            FS_InitFile(&idle_file);
            idle_file.arc = arc_ptr;
            (*arc_ptr->proc)(&idle_file, FS_COMMAND_IDLE);
        }
    }
    if (FSi_IsArchiveSuspending(arc_ptr)) {
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_SUSPENDING;
        arc_ptr->flag |= FS_ARCHIVE_FLAG_SUSPEND;
        OS_WakeupThread(&arc_ptr->stat_q);
    }
    OS_RestoreInterrupts(saved_psr);
    return 0;
}

void FSi_ExecuteAsyncCommand(FSFile* file)
{
    FSArchive* const arc_ptr = file->arc;
    while (file) {
        OSIntrMode saved_psr = OS_DisableInterrupts();
        if (FS_IsFileSyncMode(file)) {
            OS_WakeupThread(&file->queue);
            break;
        }
        file->stat |= FS_FILE_STATUS_ASYNC;
        OS_RestoreInterrupts(saved_psr);
        if (FSi_TranslateCommand(file, file->command) == FS_RESULT_PROC_ASYNC)
            break;
        file = FSi_NextCommand(arc_ptr);
    }
}

int FSi_ExecuteSyncCommand(FSFile* file)
{
    FSFile* target;
    int result = FSi_TranslateCommand(file, file->command);
    FSi_ReleaseCommand(file, result);
    target = FSi_NextCommand(file->arc);
    if (target != 0)
        FSi_ExecuteAsyncCommand(target);
    return FS_IsSucceeded(file);
}

int FSi_SendCommand(FSFile* file, int command)
{
    FSArchive* arc_ptr = file->arc;
    const int bit = 1 << command;
    file->command = command;
    file->error = FS_RESULT_BUSY;
    file->stat |= FS_FILE_STATUS_BUSY;
    {
        OSIntrMode saved_psr = OS_DisableInterrupts();
        if (arc_ptr->flag & FS_ARCHIVE_FLAG_UNLOADING) {
            FSi_ReleaseCommand(file, FS_RESULT_CANCELED);
            OS_RestoreInterrupts(saved_psr);
            return 0;
        }
        if ((bit & FS_ARCHIVE_PROC_SYNC) != 0)
            file->stat |= FS_FILE_STATUS_SYNC;
        FSi_AppendToList(file, (FSFile*)&arc_ptr->list);
        if (!FSi_IsArchiveRunning(arc_ptr)) {
            arc_ptr->flag |= FS_ARCHIVE_FLAG_RUNNING;
            OS_RestoreInterrupts(saved_psr);
            if (arc_ptr->proc_flag & FS_ARCHIVE_PROC_ACTIVATE)
                (*arc_ptr->proc)(file, FS_COMMAND_ACTIVATE);
            if (!FS_IsFileSyncMode(file)) {
                FSi_ExecuteAsyncCommand(file);
                return 1;
            }
        } else if (!FS_IsFileSyncMode(file)) {
            OS_RestoreInterrupts(saved_psr);
            return 1;
        } else {
            do {
                OS_SleepThread(&file->queue);
            } while (file != arc_ptr->list.next);
            OS_RestoreInterrupts(saved_psr);
        }
    }
    return FSi_ExecuteSyncCommand(file);
}

void FS_NotifyArchiveAsyncEnd(FSArchive* arc_ptr, int result)
{
    if (FSi_IsArchiveAsync(arc_ptr)) {
        FSFile* file = arc_ptr->list.next;
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_IS_ASYNC;
        FSi_ReleaseCommand(file, result);
        file = FSi_NextCommand(arc_ptr);
        if (file)
            FSi_ExecuteAsyncCommand(file);
    } else {
        FSFile* file = arc_ptr->list.next;
        OSIntrMode saved_psr = OS_DisableInterrupts();
        file->error = result;
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_IS_SYNC;
        OS_WakeupThread(&arc_ptr->sync_q);
        OS_RestoreInterrupts(saved_psr);
    }
}

void FS_InitArchive(FSArchive* arc_ptr)
{
    MI_CpuClear8(arc_ptr, sizeof(FSArchive));
    arc_ptr->sync_q = 0;
    arc_ptr->stat_q = 0;
}

int FS_RegisterArchiveName(FSArchive* arc_ptr, const char* name, int name_length)
{
    int result = 0;
    OSIntrMode saved_psr = OS_DisableInterrupts();
    if (!FS_FindArchive(name, name_length)) {
        FSArchive* tail = *(FSArchive**)s_archive_list;
        if (!tail) {
            *(FSArchive**)s_archive_list = arc_ptr;
            s_current_dir_pos.arc = arc_ptr;
            s_current_dir_pos.pos = 0;
            s_current_dir_pos.index = 0;
            s_current_dir_pos.own_id = 0;
        } else {
            while (tail->next)
                tail = tail->next;
            tail->next = arc_ptr;
            arc_ptr->prev = tail;
        }
        arc_ptr->name.pack = FSi_GetPackedName(name, name_length);
        result = 1;
    }
    OS_RestoreInterrupts(saved_psr);
    return result;
}

void FS_ReleaseArchiveName(FSArchive* arc_ptr)
{
    if (arc_ptr->name.pack) {
        OSIntrMode saved_psr = OS_DisableInterrupts();
        if (arc_ptr->next)
            arc_ptr->next->prev = arc_ptr->prev;
        if (arc_ptr->prev)
            arc_ptr->prev->next = arc_ptr->next;
        arc_ptr->name.pack = 0;
        arc_ptr->next = arc_ptr->prev = 0;
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_REGISTER;
        if (s_current_dir_pos.arc == arc_ptr) {
            s_current_dir_pos.arc = *(FSArchive**)s_archive_list;
            s_current_dir_pos.pos = 0;
            s_current_dir_pos.index = 0;
            s_current_dir_pos.own_id = 0;
        }
        OS_RestoreInterrupts(saved_psr);
    }
}

int FS_LoadArchive(
        FSArchive* arc_ptr,
        u32 base,
        u32 fat,
        u32 fat_size,
        u32 fnt,
        u32 fnt_size,
        FS_ARCHIVE_READ_FUNC read_func,
        FS_ARCHIVE_WRITE_FUNC write_func
)
{
    arc_ptr->base = base;
    arc_ptr->fat_size = fat_size;
    arc_ptr->fat = arc_ptr->fat_bak = fat;
    arc_ptr->fnt_size = fnt_size;
    arc_ptr->fnt = arc_ptr->fnt_bak = fnt;
    arc_ptr->read_func = read_func ? read_func : FSi_ReadMemCallback;
    arc_ptr->write_func = write_func ? write_func : FSi_WriteMemCallback;
    arc_ptr->table_func = arc_ptr->read_func;
    arc_ptr->load_mem = 0;
    arc_ptr->flag |= FS_ARCHIVE_FLAG_LOADED;
    return 1;
}

int FS_UnloadArchive(FSArchive* arc_ptr)
{
    OSIntrMode saved_psr = OS_DisableInterrupts();
    if (FS_IsArchiveLoaded(arc_ptr)) {
        if (FS_IsArchiveTableLoaded(arc_ptr)) {
        }
        {
            FSFile *p, *q;
            FS_SuspendArchive(arc_ptr);
            arc_ptr->flag |= FS_ARCHIVE_FLAG_UNLOADING;
            for (p = arc_ptr->list.next; p; p = q) {
                q = p->link.next;
                FSi_ReleaseCommand(p, FS_RESULT_CANCELED);
            }
            arc_ptr->list.next = 0;
        }
        arc_ptr->base = 0;
        arc_ptr->fat = 0;
        arc_ptr->fat_size = 0;
        arc_ptr->fnt = 0;
        arc_ptr->fnt_size = 0;
        arc_ptr->fat_bak = arc_ptr->fnt_bak = 0;
        arc_ptr->flag &= ~(FS_ARCHIVE_FLAG_CANCELING | FS_ARCHIVE_FLAG_LOADED | FS_ARCHIVE_FLAG_UNLOADING);
    }
    OS_RestoreInterrupts(saved_psr);
    return 1;
}

u32 FS_LoadArchiveTables(FSArchive* arc_ptr, void* mem, u32 max_size_value)
{
    u32 total_size = ALIGN_BYTE(arc_ptr->fat_size + arc_ptr->fnt_size + FS_TABLE_ALIGN, FS_TABLE_ALIGN);
    if (total_size <= max_size_value) {
        u8* cache = (u8*)ALIGN_BYTE(mem, FS_TABLE_ALIGN);
        FSFile table_file;
        FS_InitFile(&table_file);
        FS_OpenFileDirect(&table_file, arc_ptr, arc_ptr->fat, arc_ptr->fat + arc_ptr->fat_size, ~0);
        FS_ReadFile(&table_file, cache, arc_ptr->fat_size);
        FS_CloseFile(&table_file);
        arc_ptr->fat = (u32)cache;
        cache += arc_ptr->fat_size;
        FS_OpenFileDirect(&table_file, arc_ptr, arc_ptr->fnt, arc_ptr->fnt + arc_ptr->fnt_size, ~0);
        FS_ReadFile(&table_file, cache, arc_ptr->fnt_size);
        FS_CloseFile(&table_file);
        arc_ptr->fnt = (u32)cache;
        arc_ptr->load_mem = mem;
        arc_ptr->table_func = FSi_ReadMemoryCore;
        arc_ptr->flag |= FS_ARCHIVE_FLAG_TABLE_LOAD;
    }
    return total_size;
}

void* FS_UnloadArchiveTables(FSArchive* arc_ptr)
{
    void* result = 0;
    if (FS_IsArchiveLoaded(arc_ptr)) {
        int bak_stat = FS_SuspendArchive(arc_ptr);
        if (FS_IsArchiveTableLoaded(arc_ptr)) {
            arc_ptr->flag &= ~FS_ARCHIVE_FLAG_TABLE_LOAD;
            result = arc_ptr->load_mem;
            arc_ptr->load_mem = 0;
            arc_ptr->fat = arc_ptr->fat_bak;
            arc_ptr->fnt = arc_ptr->fnt_bak;
            arc_ptr->table_func = arc_ptr->read_func;
        }
        if (bak_stat)
            FS_ResumeArchive(arc_ptr);
    }
    return result;
}

int FS_SuspendArchive(FSArchive* arc_ptr)
{
    OSIntrMode saved_psr = OS_DisableInterrupts();
    const int bak_stat = !FS_IsArchiveSuspended(arc_ptr);
    if (bak_stat) {
        if (FSi_IsArchiveRunning(arc_ptr)) {
            arc_ptr->flag |= FS_ARCHIVE_FLAG_SUSPENDING;
            do {
                OS_SleepThread(&arc_ptr->stat_q);
            } while (FSi_IsArchiveSuspending(arc_ptr));
        } else {
            arc_ptr->flag |= FS_ARCHIVE_FLAG_SUSPEND;
        }
    }
    OS_RestoreInterrupts(saved_psr);
    return bak_stat;
}

int FS_ResumeArchive(FSArchive* arc_ptr)
{
    FSFile* target = 0;
    OSIntrMode saved_psr = OS_DisableInterrupts();
    const int bak_stat = !FS_IsArchiveSuspended(arc_ptr);
    if (!bak_stat) {
        arc_ptr->flag &= ~FS_ARCHIVE_FLAG_SUSPEND;
        target = FSi_NextCommand(arc_ptr);
    }
    OS_RestoreInterrupts(saved_psr);
    if (target)
        FSi_ExecuteAsyncCommand(target);
    return bak_stat;
}

void FS_SetArchiveProc(FSArchive* arc_ptr, FS_ARCHIVE_PROC_FUNC proc, u32 flags)
{
    if (!flags)
        proc = 0;
    else if (!proc)
        flags = 0;
    arc_ptr->proc = proc;
    arc_ptr->proc_flag = flags;
}
}

u8 s_archive_list[0x10];
