#ifndef ARM9_ARCHIVE_TABLE_H
#define ARM9_ARCHIVE_TABLE_H

#include "engine/file/archive_ids.h"

struct ArchiveHandle;

typedef struct ArchiveListEntry {
    struct ArchiveHandle* archive;
    void* heap;
    unsigned short first_file_id;
    unsigned short end_file_id;
    char* name;
    char* path;
} ArchiveListEntry;

enum {
    ARCHIVE_TABLE_COUNT = 13
};

typedef char ArchiveTableEntrySizeMustBe0x14[sizeof(ArchiveListEntry) == 0x14 ? 1 : -1];

extern ArchiveListEntry g_archive_table[];

extern signed char g_auto_mounted_archive;

#endif
