#ifndef ARM9_ARCHIVE_TABLE_H
#define ARM9_ARCHIVE_TABLE_H

#include "engine/file/archive_ids.h"

struct S82;

typedef struct ArchiveTableEntry {
    struct S82 *archive;
    void *heap;
    unsigned short firstFileId;
    unsigned short endFileId;
    char *name;
    char *path;
} ArchiveTableEntry;

enum { ARCHIVE_TABLE_COUNT = 13 };

typedef char ArchiveTableEntry_size_must_be_0x14[sizeof(ArchiveTableEntry) == 0x14 ? 1 : -1];

extern ArchiveTableEntry gArchiveTable[];

extern signed char gAutoMountedArchive;

#endif
