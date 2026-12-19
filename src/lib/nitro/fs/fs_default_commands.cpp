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

typedef char FSDirEntry_size_must_be_0x94[sizeof(FSDirEntry) == 0x94 ? 1 : -1];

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

int FSi_TranslateCommand(FSFile* p_file, int command);
char sFsArchiveSeparator[] = ":/";

void FSi_ReadTable(FSiSyncReadParam* p, void* dst, u32 len);
void FSi_SeekDirDirect(FSFile* p_dir, u32 id);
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
static inline int FSi_IsArchiveSync(FSArchive* p_arc)
{
    if (p_arc->flag & FS_ARCHIVE_FLAG_IS_SYNC)
        return 1;
    return 0;
}

void FSi_ReadTable(FSiSyncReadParam* p, void* dst, u32 len)
{
    FSArchive* p_arc = p->arc;
    p_arc->flag |= FS_ARCHIVE_FLAG_IS_SYNC;
    switch (p_arc->table_func(p_arc, dst, p->pos, len)) {
        case FS_RESULT_SUCCESS:
        case FS_RESULT_FAILURE:
            p_arc->flag &= ~FS_ARCHIVE_FLAG_IS_SYNC;
            break;
        case FS_RESULT_PROC_ASYNC: {
            OSIntrMode saved = OS_DisableInterrupts();
            while (FSi_IsArchiveSync(p_arc)) {
                OS_SleepThread(&p_arc->sync_q);
            }
            OS_RestoreInterrupts(saved);
            break;
        }
    }
    p->pos += len;
}

void FSi_SeekDirDirect(FSFile* p_dir, u32 id)
{
    p_dir->stat |= FS_FILE_STATUS_SYNC;
    p_dir->arg.seekdir.pos.arc = p_dir->arc;
    p_dir->arg.seekdir.pos.pos = 0;
    p_dir->arg.seekdir.pos.index = 0;
    p_dir->arg.seekdir.pos.own_id = id;
    FSi_TranslateCommand(p_dir, FS_COMMAND_SEEKDIR);
}

int FSi_StrNICmp(const u8* str1, const u8* str2, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        u32 c = str1[i] - 'A';
        u32 d = str2[i] - 'A';
        if (c <= 'Z' - 'A')
            c += 'a' - 'A';
        if (d <= 'Z' - 'A')
            d += 'a' - 'A';
        if (c != d)
            return c - d;
    }
    return 0;
}

void FSi_ReadFileCommand(FSFile* p_file)
{
    FSArchive* p_arc = p_file->arc;
    u32 len = p_file->arg.readfile.len;
    u32 pos = p_file->prop.file.pos;
    void* dst = p_file->arg.readfile.dst;
    p_file->prop.file.pos += len;
    p_arc->read_func(p_arc, dst, pos, len);
}

void FSi_WriteFileCommand(FSFile* p_file)
{
    FSArchive* p_arc = p_file->arc;
    u32 len = p_file->arg.writefile.len;
    u32 pos = p_file->prop.file.pos;
    const void* src = p_file->arg.writefile.src;
    p_file->prop.file.pos += len;
    p_arc->write_func(p_arc, src, pos, len);
}

int FSi_SeekDirCommand(FSFile* p_dir)
{
    FSArchive* p_arc = p_dir->arc;
    FSDirPos* arg = &p_dir->arg.seekdir.pos;
    FSArchiveFNT fnt_entry;
    FSiSyncReadParam param;

    param.arc = p_arc;
    param.pos = p_arc->fnt + arg->own_id * sizeof(fnt_entry);
    FSi_ReadTable(&param, &fnt_entry, sizeof(fnt_entry));

    FSi_CopyDirPos(&p_dir->prop.dir.pos, arg);
    if (arg->index == 0 && arg->pos == 0) {
        p_dir->prop.dir.pos.index = fnt_entry.index;
        p_dir->prop.dir.pos.pos = p_arc->fnt + fnt_entry.start;
    }
    p_dir->prop.dir.parent = fnt_entry.parent & FS_DIR_ID_MASK;
    return FS_RESULT_SUCCESS;
}

typedef struct FSiDirEntryHead {
    u8 len;
    u8 pad;
    u16 id;
} FSiDirEntryHead;

int FSi_ReadDirCommand(FSFile* p_dir)
{
    FSDirEntry* p_entry = p_dir->arg.readdir.p_entry;
    FSiDirEntryHead head;
    FSiSyncReadParam param;
    u8 len;
    int is_dir, name_len;

    param.arc = p_dir->arc;
    param.pos = p_dir->prop.dir.pos.pos;
    FSi_ReadTable(&param, &head.len, sizeof(head.len));
    len = head.len;
    name_len = len & FS_NAME_LEN_MASK;
    is_dir = (len >> 7) & 1;
    p_entry->name_len = name_len;
    p_entry->is_directory = is_dir;
    if (p_entry->name_len == 0) {
        return FS_RESULT_FAILURE;
    }
    if (p_dir->arg.readdir.skip_string) {
        param.pos = param.pos + p_entry->name_len;
    } else {
        FSi_ReadTable(&param, p_entry->name, p_entry->name_len);
        p_entry->name[p_entry->name_len] = '\0';
    }
    if (p_entry->is_directory) {
        FSi_ReadTable(&param, &head.id, sizeof(head.id));
        p_entry->dir_id.arc = p_dir->arc;
        p_entry->dir_id.own_id = head.id & FS_DIR_ID_MASK;
        p_entry->dir_id.index = 0;
        p_entry->dir_id.pos = 0;
    } else {
        p_entry->file_id.arc = p_dir->arc;
        p_entry->file_id.file_id = p_dir->prop.dir.pos.index;
        ++p_dir->prop.dir.pos.index;
    }
    p_dir->prop.dir.pos.pos = param.pos;
    return FS_RESULT_SUCCESS;
}

static inline int FSi_IsNameChar(int c)
{
    int f = 0;
    if (c != '\0' && c != '/' && c != '\\')
        f = 1;
    return f;
}

int FSi_FindPathCommand(FSFile* p_dir)
{
    int find_dir = p_dir->arg.findpath.find_directory;
    const u8* path = (const u8*)p_dir->arg.findpath.path;
    u8 c;

    int want_dir;
    int len;

    FSDirEntry entry;

    FSi_TranslateCommand(p_dir, FS_COMMAND_SEEKDIR);

    for (c = *path; c != '\0'; path += (*path != '\0') ? 1 : 0, c = *path) {
        len = 0;
        while (FSi_IsNameChar(want_dir = path[len]))
            len = len + 1;

        if (want_dir != 0 || find_dir != 0)
            want_dir = 1;

        if (len == 0)
            return FS_RESULT_FAILURE;

        if (c == '.') {
            if (len == 1) {
                path = path + 1;
                continue;
            }
            if ((len == 2) & (path[1] == '.')) {
                if (p_dir->prop.dir.pos.own_id != 0) {
                    FSi_SeekDirDirect(p_dir, p_dir->prop.dir.parent);
                }
                path = path + 2;
                continue;
            }
        }

        if (len > FS_NAME_LEN_MASK)
            return FS_RESULT_FAILURE;

        p_dir->arg.readdir.p_entry = &entry;
        p_dir->arg.readdir.skip_string = 0;

        for (;;) {
            if (FSi_TranslateCommand(p_dir, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                return FS_RESULT_FAILURE;
            if (want_dir != entry.is_directory)
                continue;
            if (len != entry.name_len)
                continue;
            if (FSi_StrNICmp(path, entry.name, len) != 0)
                continue;
            break;
        }

        if (want_dir != 0) {
            FSi_CopyDirPos(&p_dir->arg.seekdir.pos, &entry.dir_id);
            path = path + len;
            FSi_TranslateCommand(p_dir, FS_COMMAND_SEEKDIR);
            continue;
        }

        if (find_dir != 0)
            return FS_RESULT_FAILURE;
        FSi_CopyFileID(p_dir->arg.findpath.result.file, &entry.file_id);
        return FS_RESULT_SUCCESS;
    }

    if (find_dir == 0)
        return FS_RESULT_FAILURE;
    FSi_CopyDirPos(p_dir->arg.findpath.result.dir, &p_dir->prop.dir.pos);
    return FS_RESULT_SUCCESS;
}

int FSi_GetPathCommand(FSFile* p_file)
{
    FSArchive* p_arc;
    FSDirEntry entry;
    FSFile tmp;

    FSGetPathInfo* m;
    int dir_id;
    int file_id;
    u32 i;
    u32 cnt;
    int is_dir;

    p_arc = p_file->arc;
    m = &p_file->arg.getpath;
    FS_InitFile(&tmp);
    tmp.arc = p_file->arc;

    is_dir = (p_file->stat & FS_FILE_STATUS_IS_DIR) ? 1 : 0;
    if (is_dir != 0) {
        dir_id = p_file->prop.dir.pos.own_id;
        file_id = FS_INVALID_ID;
    } else {
        file_id = p_file->prop.file.own_id;
        if (m->total_len != 0) {
            dir_id = m->dir_id;
        } else {
            dir_id = FS_INVALID_ID;
            i = 0;
            cnt = 0;
            do {
                FSi_SeekDirDirect(&tmp, i);
                if (i == 0)
                    cnt = tmp.prop.dir.parent;
                tmp.arg.readdir.p_entry = &entry;
                tmp.arg.readdir.skip_string = 1;
                if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                    for (;;) {
                        if (entry.is_directory == 0 && entry.file_id.file_id == file_id) {
                            dir_id = tmp.prop.dir.pos.own_id;
                            break;
                        }
                        if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                            break;
                    }
                }
                if (dir_id != FS_INVALID_ID)
                    break;
                i++;
            } while (i < cnt);
        }
    }

    if (dir_id == FS_INVALID_ID) {
        m->total_len = 0;
        return FS_RESULT_FAILURE;
    }

    if (m->total_len == 0) {
        cnt = 0;
        if (p_arc->name.pack <= FS_PACK_1_CHAR_MAX)
            cnt += 1;
        else if (p_arc->name.pack <= FS_PACK_2_CHARS_MAX)
            cnt += 2;
        else
            cnt += 3;
        cnt += 2;
        if (file_id != FS_INVALID_ID)
            cnt += entry.name_len;

        i = dir_id;
        if (dir_id != 0) {
            FSi_SeekDirDirect(&tmp, dir_id);
            do {
                FSi_SeekDirDirect(&tmp, tmp.prop.dir.parent);
                tmp.arg.readdir.p_entry = &entry;
                tmp.arg.readdir.skip_string = 1;
                if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                    for (;;) {
                        if (entry.is_directory != 0 && entry.dir_id.own_id == i) {
                            cnt += entry.name_len + 1;
                            break;
                        }
                        if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                            break;
                    }
                }
                i = tmp.prop.dir.pos.own_id;
            } while (i != 0);
        }
        m->total_len = (u16)(cnt + 1);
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
            if (p_arc->name.pack <= FS_PACK_1_CHAR_MAX)
                nb = 1;
            else if (p_arc->name.pack <= FS_PACK_2_CHARS_MAX)
                nb = 2;
            else
                nb = 3;

            MI_CpuCopy8(p_arc->name.ptr, buf, nb);
            pos += nb;
            MI_CpuCopy8(sFsArchiveSeparator, buf + pos, FS_ARCHIVE_SEPARATOR_LEN);
        }

        FSi_SeekDirDirect(&tmp, dir_id);
        if (file_id != FS_INVALID_ID) {
            tmp.arg.readdir.p_entry = &entry;
            tmp.arg.readdir.skip_string = 0;
            if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                for (;;) {
                    if (entry.is_directory == 0 && entry.file_id.file_id == file_id)
                        break;
                    if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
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
                FSi_SeekDirDirect(&tmp, tmp.prop.dir.parent);
                tmp.arg.readdir.p_entry = &entry;
                tmp.arg.readdir.skip_string = 0;
                *(buf + count - 1) = '/';
                count--;
                if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
                    for (;;) {
                        if (entry.is_directory != 0 && entry.dir_id.own_id == dir_id) {
                            int n = entry.name_len;
                            MI_CpuCopy8(entry.name, (buf + count) - n, n);
                            count -= n;
                            break;
                        }
                        if (FSi_TranslateCommand(&tmp, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                            break;
                    }
                }
                dir_id = tmp.prop.dir.pos.own_id;
            } while (dir_id != 0);
        }
        return FS_RESULT_SUCCESS;
    }
}

int FSi_OpenFileFastCommand(FSFile* p_file)
{
    FSArchive* p_arc = p_file->arc;
    u32 index = p_file->arg.openfilefast.id.file_id;
    FSArchiveFAT fat;
    FSiSyncReadParam param;
    if (index * sizeof(fat) >= p_arc->fat_size)
        return FS_RESULT_FAILURE;
    param.arc = p_arc;
    param.pos = p_arc->fat + index * sizeof(fat);
    FSi_ReadTable(&param, &fat, sizeof(fat));
    p_file->arg.openfiledirect.top = fat.top;
    p_file->arg.openfiledirect.bottom = fat.bottom;
    p_file->arg.openfiledirect.index = index;
    return FSi_TranslateCommand(p_file, FS_COMMAND_OPENFILEDIRECT);
}

int FSi_OpenFileDirectCommand(FSFile* p_file)
{
    p_file->prop.file.top = p_file->arg.openfiledirect.top;
    p_file->prop.file.pos = p_file->arg.openfiledirect.top;
    p_file->prop.file.bottom = p_file->arg.openfiledirect.bottom;
    p_file->prop.file.own_id = p_file->arg.openfiledirect.index;
    return FS_RESULT_SUCCESS;
}

int FSi_CloseFileCommand(FSFile* p_file)
{
    return FS_RESULT_SUCCESS;
}

extern int (*const fsi_default_command[9])(FSFile* p_file) = {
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
