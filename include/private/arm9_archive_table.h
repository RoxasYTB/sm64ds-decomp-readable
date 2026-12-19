#ifndef ARM9_ARCHIVE_TABLE_H
#define ARM9_ARCHIVE_TABLE_H

/* The game's thirteen NARC archives, gArchiveTable. File ids from 0x8000 up
 * live in them: an entry holds [firstFileId, endFileId), endFileId being
 * firstFileId plus the archive's file count. The first ids step by 0x400;
 * that is only the spacing of the ranges, not their size. The ROM's
 * initialised table of first ids, in order:
 *
 *   ar0 0x8000  en1 0x8400  vs1 0x8800  vs2 0x8c00  vs3 0x9000  vs4 0x9400
 *   c2d 0x9800  ar1 0x9c00  cee 0xa000  cef 0xa400  ceg 0xa800  cei 0xac00
 *   ces 0xb000
 *
 * each with its path "/ARCHIVE/<file>.narc" (arc0.narc for ar0). LoadArchive
 * reads the file at path into one allocation from the default heap
 * (Memory::defaultHeapPtr) and mounts it under name (MountArchiveFromPath);
 * UnloadArchive and UnloadArchives give it back (UnmountArchive). Ids below 0x8000 are plain FAT ids
 * (OpenGameFile). Plain C types: the consumers are C. */
/* gArchiveTable indices (LoadArchive). */
#define ARCHIVE_AR0 0
#define ARCHIVE_EN1 1
#define ARCHIVE_VS1 2
#define ARCHIVE_VS2 3
#define ARCHIVE_VS3 4
#define ARCHIVE_VS4 5
#define ARCHIVE_C2D 6
#define ARCHIVE_AR1 7
#define ARCHIVE_CEE 8  /* the English text */
#define ARCHIVE_CEF 9  /* French */
#define ARCHIVE_CEG 10 /* German */
#define ARCHIVE_CEI 11 /* Italian */
#define ARCHIVE_CES 12 /* Spanish */
#define ARCHIVED_FILE_ID_FIRST 0x8000 /* below: a FAT id */

struct S82;

typedef struct ArchiveTableEntry {
    /* 0x00 -- the mounted archive, 0 while unloaded: a 0x60-byte head (the
     * FSArchive, then the NARC, FATB and FIMG pointers; SoundEngine.cpp's
     * struct S82) and the file image after it */
    struct S82 *archive;
    void *heap;                 /* 0x04 -- the heap archive came from */
    unsigned short firstFileId; /* 0x08 */
    unsigned short endFileId;   /* 0x0a -- one past the last */
    char *name;                 /* 0x0c -- the archive name, "ar0" */
    char *path;                 /* 0x10 -- "/ARCHIVE/arc0.narc" */
} ArchiveTableEntry;

enum { ARCHIVE_TABLE_COUNT = 13 };

typedef char ArchiveTableEntry_size_must_be_0x14[sizeof(ArchiveTableEntry) == 0x14 ? 1 : -1];

extern ArchiveTableEntry gArchiveTable[];

/* The archive a file lookup had to mount itself (OpenGameFile,
 * GetArchivedFileData), -1 for none; UnloadAutoMountedArchive unloads it. */
extern signed char gAutoMountedArchive;

#endif
