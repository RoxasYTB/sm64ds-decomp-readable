#ifndef PRIVATE_FS_VIEWS_H
#define PRIVATE_FS_VIEWS_H

struct FSArchive;
struct FSFile;
struct FSDirEntry;

typedef struct FSFile FSFile;

typedef int (*FS_ARCHIVE_READ_FUNC)(struct FSArchive *p_arc, void *dst, unsigned int pos,
                                    unsigned int size);
typedef int (*FS_ARCHIVE_WRITE_FUNC)(struct FSArchive *p_arc, const void *src, unsigned int pos,
                                     unsigned int size);
typedef int (*FS_ARCHIVE_PROC_FUNC)(struct FSFile *p_file, int command);

typedef struct FSFileLink {
    struct FSFile *prev;
    struct FSFile *next;
} FSFileLink;

typedef struct FSArchive {
    union {
        char ptr[4];
        unsigned int pack;
    } name;
    struct FSArchive *next;
    struct FSArchive *prev;
    unsigned short sync_q;
    unsigned short stat_q;
    unsigned int flag;
    FSFileLink list;
    unsigned int base;
    unsigned int fat;
    unsigned int fat_size;
    unsigned int fnt;
    unsigned int fnt_size;
    unsigned int fat_bak;
    unsigned int fnt_bak;
    void *load_mem;
    FS_ARCHIVE_READ_FUNC read_func;
    FS_ARCHIVE_WRITE_FUNC write_func;
    FS_ARCHIVE_READ_FUNC table_func;
    FS_ARCHIVE_PROC_FUNC proc;
    unsigned int proc_flag;
} FSArchive;

typedef char FSArchive_size_must_be_0x50[sizeof(FSArchive) == 0x50 ? 1 : -1];

typedef struct FSDirPos {
    FSArchive *arc;
    unsigned short own_id;
    unsigned short index;
    unsigned int pos;
} FSDirPos;

typedef struct FSFileID {
    FSArchive *arc;
    unsigned int file_id;
} FSFileID;

typedef struct FSReadFileInfo {
    void *dst;
    unsigned int len_org;
    unsigned int len;
} FSReadFileInfo;

typedef struct FSWriteFileInfo {
    const void *src;
    unsigned int len_org;
    unsigned int len;
} FSWriteFileInfo;

typedef struct FSSeekDirInfo {
    FSDirPos pos;
} FSSeekDirInfo;

typedef struct FSReadDirInfo {
    struct FSDirEntry *p_entry;
    int skip_string;
} FSReadDirInfo;

typedef struct FSFindPathInfo {
    FSDirPos pos;
    const char *path;
    int find_directory;
    union {
        FSFileID *file;
        FSDirPos *dir;
    } result;
} FSFindPathInfo;

typedef char FSFindPathInfo_size_must_be_0x18[sizeof(FSFindPathInfo) == 0x18 ? 1 : -1];

typedef struct FSGetPathInfo {
    unsigned char *buf;
    unsigned int buf_len;
    unsigned short total_len;
    unsigned short dir_id;
} FSGetPathInfo;

typedef struct FSOpenFileFastInfo {
    FSFileID id;
} FSOpenFileFastInfo;

typedef struct FSOpenFileDirectInfo {
    unsigned int top;
    unsigned int bottom;
    unsigned int index;
} FSOpenFileDirectInfo;

typedef struct FSFile {
    FSFileLink link;
    FSArchive *arc;
    unsigned int stat;
    int command;
    int error;
    unsigned short queue;
    union {
        struct {
            unsigned int own_id;
            unsigned int top;
            unsigned int bottom;
            unsigned int pos;
        } file;
        struct {
            FSDirPos pos;
            unsigned int parent;
        } dir;
    } prop;
    union {
        FSReadFileInfo readfile;
        FSWriteFileInfo writefile;
        FSSeekDirInfo seekdir;
        FSReadDirInfo readdir;
        FSFindPathInfo findpath;
        FSGetPathInfo getpath;
        FSOpenFileFastInfo openfilefast;
        FSOpenFileDirectInfo openfiledirect;
    } arg;
} FSFile;

typedef enum FSSeekFileMode { FS_SEEK_SET, FS_SEEK_CUR, FS_SEEK_END } FSSeekFileMode;

typedef char FSFile_size_must_be_0x44[sizeof(struct FSFile) == 0x44 ? 1 : -1];

#endif
