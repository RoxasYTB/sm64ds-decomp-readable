#ifndef ARM9_ARCHIVE_TABLE_H
#define ARM9_ARCHIVE_TABLE_H

#include "engine/file/archive_ids.h"

struct S82;

typedef struct ArchiveTableEntry {
    struct S82* archive;
    void* heap;
    unsigned short first_file_id;
    unsigned short end_file_id;
    char* name;
    char* path;
} ArchiveTableEntry;

enum {
    ARCHIVE_TABLE_COUNT = 13
};

typedef char ArchiveTableEntrySizeMustBe0x14[sizeof(ArchiveTableEntry) == 0x14 ? 1 : -1];

extern ArchiveTableEntry g_archive_table[];

extern signed char g_auto_mounted_archive;

#endif
