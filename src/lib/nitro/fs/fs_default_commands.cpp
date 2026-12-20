#include "base_types.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"
#include "nitro/os/os_threads.h"

extern "C" {
#define FS_INVALID_ID 0x10000

typedef struct FSDirPosWords {
    u32 w[3];
} FSDirPosWords;

static inline void FSi_CopyDirPos(FSDirPos* dst, const FSDirPos* src)
{
    *(FSDirPosWords*)dst = *(const FSDirPosWords*)src;
}

typedef struct FSFileIDWords {
    u32 w[2];
} FSFileIDWords;

static inline void FSi_CopyFileID(FSFileID* dst, const FSFileID* src)
{
    *(FSFileIDWords*)dst = *(const FSFileIDWords*)src;
}

typedef struct FSDirEntry {
    union {
        FSFileID file_id;
        FSDirPos dir_id;
    };
    u32 is_directory;
    u32 name_len;
    u8 name[128];
} FSDirEntry;

typedef char FSDirEntrySizeMustBe0x94[sizeof(FSDirEntry) == 0x94 ? 1 : -1];

typedef struct FSArchiveFAT {
    u32 top;
    u32 bottom;
} FSArchiveFAT;

typedef struct FSArchiveFNT {
    u32 start;
    u16 index;
    u16 parent;
} FSArchiveFNT;

typedef struct FSiSyncReadParam {
    FSArchive* arc;
    u32 pos;
} FSiSyncReadParam;

int FSi_TranslateCommand(FSFile* file_ptr, int command);
char sFsArchiveSeparator[] = ":/";

void FSi_ReadTable(FSiSyncReadParam* p, void* dst, u32 len);
void FSi_SeekDirDirect(FSFile* dir_ptr, u32 id);
int FSi_StrNICmp(const u8* str1, const u8* str2, int len);
}

#include "nitro/os/os_cpu_mode.h"
#include "nitro/mi/mi_memory_ops.h"

#define FS_ARCHIVE_SEPARATOR_LEN 2

#define FS_DIR_ID_MASK     0xfff
#define FS_NAME_LEN_MASK   0x7f
#define FS_PACK_1_CHAR_MAX 0xff
#define FS_PACK_2_CHARS_MAX 0xff00

extern "C" {
static inline int FSi_IsArchiveSync(FSArchive* arc_ptr)
{
    if (arc_ptr->flag & FS_ARCHIVE_FLAG_IS_SYNC)
        return 1;
    return 0;
}

void FSi_ReadTable(FSiSyncReadParam* p, void* dst, u32 len)
{
    FSArchive* arc_ptr = p->arc;
    arc_ptr->flag |= FS_ARCHIVE_FLAG_IS_SYNC;
    switch (arc_ptr->table_func(arc_ptr, dst, p->pos, len)) {
        case FS_RESULT_SUCCESS:
        case FS_RESULT_FAILURE:
            arc_ptr->flag &= ~FS_ARCHIVE_FLAG_IS_SYNC;
            break;
        case FS_RESULT_PROC_ASYNC: {
            OSIntrMode saved = OS_DisableInterrupts();
            while (FSi_IsArchiveSync(arc_ptr)) {
                OS_SleepThread(&arc_ptr->sync_q);
            }
            OS_RestoreInterrupts(saved);
            break;
        }
    }
    p->pos += len;
}

void FSi_SeekDirDirect(FSFile* dir_ptr, u32 id)
{
    dir_ptr->stat |= FS_FILE_STATUS_SYNC;
    dir_ptr->arg.seekdir.pos.arc = dir_ptr->arc;
    dir_ptr->arg.seekdir.pos.pos = 0;
    dir_ptr->arg.seekdir.pos.index = 0;
    dir_ptr->arg.seekdir.pos.own_id = id;
    FSi_TranslateCommand(dir_ptr, FS_COMMAND_SEEKDIR);
}

int FSi_StrNICmp(const u8* str1, const u8* str2, int len)
{
    int ix;
    for (ix = 0; ix < len; ix++) {
        u32 upper_c = str1[ix] - 'A';
        u32 upper_d = str2[ix] - 'A';
        if (upper_c <= 'Z' - 'A')
            upper_c += 'a' - 'A';
        if (upper_d <= 'Z' - 'A')
            upper_d += 'a' - 'A';
        if (upper_c != upper_d)
            return upper_c - upper_d;
    }
    return 0;
}

void FSi_ReadFileCommand(FSFile* file_ptr)
{
    FSArchive* arc_ptr = file_ptr->arc;
    u32 len = file_ptr->arg.readfile.len;
    u32 pos = file_ptr->prop.file.pos;
    void* dst = file_ptr->arg.readfile.dst;
    file_ptr->prop.file.pos += len;
    arc_ptr->read_func(arc_ptr, dst, pos, len);
}

void FSi_WriteFileCommand(FSFile* file_ptr)
{
    FSArchive* arc_ptr = file_ptr->arc;
    u32 len = file_ptr->arg.writefile.len;
    u32 pos = file_ptr->prop.file.pos;
    const void* src = file_ptr->arg.writefile.src;
    file_ptr->prop.file.pos += len;
    arc_ptr->write_func(arc_ptr, src, pos, len);
}

int FSi_SeekDirCommand(FSFile* dir_ptr)
{
    FSArchive* arc_ptr = dir_ptr->arc;
    FSDirPos* arg = &dir_ptr->arg.seekdir.pos;
    FSArchiveFNT fnt_entry;
    FSiSyncReadParam parameter;

    parameter.arc = arc_ptr;
    parameter.pos = arc_ptr->fnt + arg->own_id * sizeof(fnt_entry);
    FSi_ReadTable(&parameter, &fnt_entry, sizeof(fnt_entry));

    FSi_CopyDirPos(&dir_ptr->prop.dir.pos, arg);
    if (arg->index == 0 && arg->pos == 0) {
        dir_ptr->prop.dir.pos.index = fnt_entry.index;
        dir_ptr->prop.dir.pos.pos = arc_ptr->fnt + fnt_entry.start;
    }
    dir_ptr->prop.dir.parent = fnt_entry.parent & FS_DIR_ID_MASK;
    return FS_RESULT_SUCCESS;
}

typedef struct FSiDirEntryHead {
    u8 len;
    u8 pad;
    u16 id;
} FSiDirEntryHead;

int FSi_ReadDirCommand(FSFile* dir_ptr)
{
    FSDirEntry* p_entry = dir_ptr->arg.readdir.p_entry;
    FSiDirEntryHead first;
    FSiSyncReadParam parameter;
    u8 len;
    int is_dir, name_len;

    parameter.arc = dir_ptr->arc;
    parameter.pos = dir_ptr->prop.dir.pos.pos;
    FSi_ReadTable(&parameter, &first.len, sizeof(first.len));
    len = first.len;
    name_len = len & FS_NAME_LEN_MASK;
    is_dir = (len >> 7) & 1;
    p_entry->name_len = name_len;
    p_entry->is_directory = is_dir;
    if (p_entry->name_len == 0) {
        return FS_RESULT_FAILURE;
    }
    if (dir_ptr->arg.readdir.skip_string) {
        parameter.pos = parameter.pos + p_entry->name_len;
    } else {
        FSi_ReadTable(&parameter, p_entry->name, p_entry->name_len);
        p_entry->name[p_entry->name_len] = '\0';
    }
    if (p_entry->is_directory) {
        FSi_ReadTable(&parameter, &first.id, sizeof(first.id));
        p_entry->dir_id.arc = dir_ptr->arc;
        p_entry->dir_id.own_id = first.id & FS_DIR_ID_MASK;
        p_entry->dir_id.index = 0;
        p_entry->dir_id.pos = 0;
    } else {
        p_entry->file_id.arc = dir_ptr->arc;
        p_entry->file_id.file_id = dir_ptr->prop.dir.pos.index;
        ++dir_ptr->prop.dir.pos.index;
    }
    dir_ptr->prop.dir.pos.pos = parameter.pos;
    return FS_RESULT_SUCCESS;
}

static inline int FSi_IsNameChar(int upper_c)
{
    int f = 0;
    if (upper_c != '\0' && upper_c != '/' && upper_c != '\\')
        f = 1;
    return f;
}

int FSi_FindPathCommand(FSFile* dir_ptr)
{
    int find_dir = dir_ptr->arg.findpath.find_directory;
    const u8* path = (const u8*)dir_ptr->arg.findpath.path;
    u8 upper_c;

    int name_char;
    int len;

    FSDirEntry entry;

    FSi_TranslateCommand(dir_ptr, FS_COMMAND_SEEKDIR);

    for (upper_c = *path; upper_c != '\0'; path += (*path != '\0') ? 1 : 0, upper_c = *path) {
        len = 0;
        while (FSi_IsNameChar(name_char = path[len]))
            len = len + 1;

        if (name_char != 0 || find_dir != 0)
            name_char = 1;

        if (len == 0)
            return FS_RESULT_FAILURE;

        if (upper_c == '.') {
            if (len == 1) {
                path = path + 1;
                continue;
            }
            if ((len == 2) & (path[1] == '.')) {
                if (dir_ptr->prop.dir.pos.own_id != 0) {
                    FSi_SeekDirDirect(dir_ptr, dir_ptr->prop.dir.parent);
                }
                path = path + 2;
                continue;
            }
        }

        if (len > FS_NAME_LEN_MASK)
            return FS_RESULT_FAILURE;

        dir_ptr->arg.readdir.p_entry = &entry;
        dir_ptr->arg.readdir.skip_string = 0;

        for (;;) {
            if (FSi_TranslateCommand(dir_ptr, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                return FS_RESULT_FAILURE;
            if (name_char != entry.is_directory)
                continue;
            if (len != entry.name_len)
                continue;
            if (FSi_StrNICmp(path, entry.name, len) != 0)
                continue;
            break;
        }

        if (name_char != 0) {
            FSi_CopyDirPos(&dir_ptr->arg.seekdir.pos, &entry.dir_id);
            path = path + len;
            FSi_TranslateCommand(dir_ptr, FS_COMMAND_SEEKDIR);
            continue;
        }

        if (find_dir != 0)
            return FS_RESULT_FAILURE;
        FSi_CopyFileID(dir_ptr->arg.findpath.result.file, &entry.file_id);
        return FS_RESULT_SUCCESS;
    }

    if (find_dir == 0)
        return FS_RESULT_FAILURE;
    FSi_CopyDirPos(dir_ptr->arg.findpath.result.dir, &dir_ptr->prop.dir.pos);
    return FS_RESULT_SUCCESS;
}

int FSi_GetPathCommand(FSFile* file_ptr)
{
    FSArchive* arc_ptr;
    FSDirEntry entry;
    FSFile dir_file;

    FSGetPathInfo* m;
    int dir_id;
    int file_id;
    u32 ix;
    u32 cnt_value;
    int is_dir;

    arc_ptr = file_ptr->arc;
    m = &file_ptr->arg.getpath;
    FS_InitFile(&dir_file);
    dir_file.arc = file_ptr->arc;

    is_dir = (file_ptr->stat & FS_FILE_STATUS_IS_DIR) ? 1 : 0;
    if (is_dir != 0) {
        dir_id = file_ptr->prop.dir.pos.own_id;
        file_id = FS_INVALID_ID;
    } else {
        file_id = file_ptr->prop.file.own_id;
        if (m->total_len != 0) {
            dir_id = m->dir_id;
        } else {
            dir_id = FS_INVALID_ID;
            ix = 0;
            cnt_value = 0;
            do {
                FSi_SeekDirDirect(&dir_file, ix);
                if (ix == 0)
                    cnt_value = dir_file.prop.dir.parent;
                dir_file.arg.readdir.p_entry = &entry;
                dir_file.arg.readdir.skip_string = 1;
                if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                    for (;;) {
                        if (entry.is_directory == 0 && entry.file_id.file_id == file_id) {
                            dir_id = dir_file.prop.dir.pos.own_id;
                            break;
                        }
                        if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                            break;
                    }
                }
                if (dir_id != FS_INVALID_ID)
                    break;
                ix++;
            } while (ix < cnt_value);
        }
    }

    if (dir_id == FS_INVALID_ID) {
        m->total_len = 0;
        return FS_RESULT_FAILURE;
    }

    if (m->total_len == 0) {
        cnt_value = 0;
        if (arc_ptr->name.pack <= FS_PACK_1_CHAR_MAX)
            cnt_value += 1;
        else if (arc_ptr->name.pack <= FS_PACK_2_CHARS_MAX)
            cnt_value += 2;
        else
            cnt_value += 3;
        cnt_value += 2;
        if (file_id != FS_INVALID_ID)
            cnt_value += entry.name_len;

        ix = dir_id;
        if (dir_id != 0) {
            FSi_SeekDirDirect(&dir_file, dir_id);
            do {
                FSi_SeekDirDirect(&dir_file, dir_file.prop.dir.parent);
                dir_file.arg.readdir.p_entry = &entry;
                dir_file.arg.readdir.skip_string = 1;
                if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                    for (;;) {
                        if (entry.is_directory != 0 && entry.dir_id.own_id == ix) {
                            cnt_value += entry.name_len + 1;
                            break;
                        }
                        if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                            break;
                    }
                }
                ix = dir_file.prop.dir.pos.own_id;
            } while (ix != 0);
        }
        m->total_len = (u16)(cnt_value + 1);
        m->dir_id = (u16)dir_id;
    }

    {
        u8* buf = m->buf;
        int count;

        if (buf == 0)
            return FS_RESULT_SUCCESS;
        count = m->total_len;
        if (m->buf_len < (u32)count)
            return FS_RESULT_FAILURE;

        {
            int pos;
            int nb;

            pos = 0;
            if (arc_ptr->name.pack <= FS_PACK_1_CHAR_MAX)
                nb = 1;
            else if (arc_ptr->name.pack <= FS_PACK_2_CHARS_MAX)
                nb = 2;
            else
                nb = 3;

            MI_CpuCopy8(arc_ptr->name.ptr, buf, nb);
            pos += nb;
            MI_CpuCopy8(sFsArchiveSeparator, buf + pos, FS_ARCHIVE_SEPARATOR_LEN);
        }

        FSi_SeekDirDirect(&dir_file, dir_id);
        if (file_id != FS_INVALID_ID) {
            dir_file.arg.readdir.p_entry = &entry;
            dir_file.arg.readdir.skip_string = 0;
            if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                for (;;) {
                    if (entry.is_directory == 0 && entry.file_id.file_id == file_id)
                        break;
                    if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                        break;
                }
            }
            {
                int n = entry.name_len + 1;
                MI_CpuCopy8(entry.name, (buf + count) - n, n);
                count -= n;
            }
        } else {
            *(buf + count - 1) = '\0';
            count -= 1;
        }

        if (dir_id != 0) {
            do {
                FSi_SeekDirDirect(&dir_file, dir_file.prop.dir.parent);
                dir_file.arg.readdir.p_entry = &entry;
                dir_file.arg.readdir.skip_string = 0;
                *(buf + count - 1) = '/';
                count--;
                if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                    for (;;) {
                        if (entry.is_directory != 0 && entry.dir_id.own_id == dir_id) {
                            int n = entry.name_len;
                            MI_CpuCopy8(entry.name, (buf + count) - n, n);
                            count -= n;
                            break;
                        }
                        if (FSi_TranslateCommand(&dir_file, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                            break;
                    }
                }
                dir_id = dir_file.prop.dir.pos.own_id;
            } while (dir_id != 0);
        }
        return FS_RESULT_SUCCESS;
    }
}

int FSi_OpenFileFastCommand(FSFile* file_ptr)
{
    FSArchive* arc_ptr = file_ptr->arc;
    u32 index = file_ptr->arg.openfilefast.id.file_id;
    FSArchiveFAT fat;
    FSiSyncReadParam parameter;
    if (index * sizeof(fat) >= arc_ptr->fat_size)
        return FS_RESULT_FAILURE;
    parameter.arc = arc_ptr;
    parameter.pos = arc_ptr->fat + index * sizeof(fat);
    FSi_ReadTable(&parameter, &fat, sizeof(fat));
    file_ptr->arg.openfiledirect.top = fat.top;
    file_ptr->arg.openfiledirect.bottom = fat.bottom;
    file_ptr->arg.openfiledirect.index = index;
    return FSi_TranslateCommand(file_ptr, FS_COMMAND_OPENFILEDIRECT);
}

int FSi_OpenFileDirectCommand(FSFile* file_ptr)
{
    file_ptr->prop.file.top = file_ptr->arg.openfiledirect.top;
    file_ptr->prop.file.pos = file_ptr->arg.openfiledirect.top;
    file_ptr->prop.file.bottom = file_ptr->arg.openfiledirect.bottom;
    file_ptr->prop.file.own_id = file_ptr->arg.openfiledirect.index;
    return FS_RESULT_SUCCESS;
}

int FSi_CloseFileCommand(FSFile* file_ptr)
{
    return FS_RESULT_SUCCESS;
}

extern int (*const g_fs_default_commands[9])(FSFile* file_ptr) = {
    (int (*)(FSFile*))FSi_ReadFileCommand,
    (int (*)(FSFile*))FSi_WriteFileCommand,
    FSi_SeekDirCommand,
    FSi_ReadDirCommand,
    FSi_FindPathCommand,
    FSi_GetPathCommand,
    FSi_OpenFileFastCommand,
    FSi_OpenFileDirectCommand,
    FSi_CloseFileCommand,
};
}
