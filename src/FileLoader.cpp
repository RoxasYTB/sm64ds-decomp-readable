//cpp
/* Game file management: the loaded-overlay slots, the LZ-tagged file
 * loaders, and the thirteen-NARC archive table machinery. One contiguous
 * run, gapless in config/arm9/delinks.txt between
 * SharedFilePtr and InitFileSystem. mwccarm emits deferred bodies in reverse
 * source order, so the definitions run ROM-descending: the asset-handle
 * table allocator first, the overlay-slot reset last. */
#include "types.h"
#include "nitro/os/cache.h"
#include "nitro/os/system.h"
#include "nitro/mi/memory.h"
#include "nitro/fs/file.h"
#include "nitro/fs/overlay.h"
#include "private/fs_views.h"
#include "private/arm9_archive_table.h"
#include "msl/string.h"
#include "Memory.h"
#include "Heap.h"

#define OS_LANGUAGE_FRENCH  2 /* NitroSDK OS_LANGUAGE_* order */
#define OS_LANGUAGE_GERMAN  3
#define OS_LANGUAGE_ITALIAN 4
#define OS_LANGUAGE_SPANISH 5
#define ARCHIVE_ALIGN       16   /* archive blocks are padded to and aligned on 16 bytes (a negative alignment takes them from the heap end) */
#define LZ77_TAG_SIZE       4    /* the tag precedes the LZ header */
#define MIN_FILE_LENGTH     8    /* ReadOpenFileToNewBlock ignores files of this length or less */
#define FILE_ALLOC_ALIGN    4    /* the block is 4-byte aligned; the negative sign takes it from the heap end */
#define FILE_BLOCK_ALIGN    0x20 /* the allocation alignment of a file copied to a new block */

/* Archive a path lookup mounted for itself. -1 means none. The three zero
   bytes after it are ALIGNALL(4) before the next .data input. */
signed char gAutoMountedArchive = -1;

#define NUM_OVERLAY_SLOTS   12
#define OVERLAY_SLOT_FREE   0xffffffff /* an OverlaySlot id of -1 */
#define OVERLAY_POISON_INSN 0xe6000010 /* an ARM undefined instruction */

extern "C" {

/* The 12 loaded-overlay slots LoadOverlay fills: the overlay id (-1 for a
   free slot) and the RAM range it occupies. */
struct OverlaySlot {
    int id, start, size;
};

extern int Link_HasFileReadFailed(void);
extern int myFS_OpenFileFast(FSFile *p_file, FSFileID id);
extern int myFS_OpenFile(FSFile *p_file, const char *path);
extern int myFS_ReadFile(FSFile *p_file, void *dst, int len);
extern int myFS_ConvertPathToFileID(FSFileID *p_file_id, const char *path);
extern unsigned GetLZDecompressedSize(const void *p);
extern void DecompressLZ16(void *src, void *dst);
extern int NNS_FndOpenArchiveFileByIndex(FSFile *file, struct S82 *archive, unsigned int index);
extern unsigned char *NNS_FndGetArchiveFileByIndex(struct S82 *archive, unsigned int i);
extern int NNS_FndUnmountArchive(struct S82 *archive);
extern int NNS_FndMountArchive(struct S82 *archive, char *name, char *narc);
extern s32 GetOwnerLanguage(void);
extern int sLZ77Tag[];

/* Bodies run ROM-descending for the reverse-emission order, so the two
   upward calls in the run see their callees declared ahead of use. */
FSFileID MakeRomFileID(int arg);
int LoadFileAtWithLimit(unsigned int handle, void *dest, int size);

/* The asset handle table count, the ROM archive ConvertPathToFileID last resolved
   a path in, the asset handle table itself, the last file id any load
   touched (the crash screen prints it), one word read by myFS_ReadFile's
   caller, and the 12 loaded-overlay slots. */
int gAssetHandleCount;
FSArchive *gLastPathArchive;
unsigned short *gAssetHandleTable;
unsigned int gLastUsedFileID;
void *gFailedFileCallName;
struct OverlaySlot gLoadedOverlays[NUM_OVERLAY_SLOTS] = {0};

/* Allocate a zeroed asset handle table of n u16 file ids. Coined name. */
int AllocAssetHandleTable(int n) {
    unsigned int sz = n * 2;
    unsigned short *p = (unsigned short *)Memory::Allocate(sz);
    gAssetHandleTable = p;
    MI_CpuClear8(p, sz);
    gAssetHandleCount = n;
    return 1;
}

/* Record asset handle i's FAT file id (InitializeAssetHandleTable). Coined
   name. The id is taken as an int: the one caller passes its int file id
   unnarrowed, and an unsigned short parameter would add a narrowing pair at
   that call site that the ROM does not have. */
void SetAssetHandleFileID(unsigned int i, int fileId) {
    gAssetHandleTable[i] = fileId;
}

/* The file id for asset handle i (below 0x8000); an id of 0x8000 or more
   (an archived file) passes through unchanged. */
unsigned int GetAssetFileID(unsigned int i) {
    return i < ARCHIVED_FILE_ID_FIRST ? gAssetHandleTable[i] : i;
}

/* Resolve a ROM path to its FAT file id, keeping the archive the FSFileID
   names for MakeRomFileID. myFS_ConvertPathToFileID crashes on a path that
   does not resolve. */
int ConvertPathToFileID(const char *path) {
    FSFileID file_id;
    myFS_ConvertPathToFileID(&file_id, path);
    gLastPathArchive = file_id.arc;
    return file_id.file_id;
}

/* LoadArchive's loader: read the .narc at path whole into one heap block,
   after the head (the FSArchive and the NARC, FATB and FIMG pointers), and
   mount it there under name (NNS_FndMountArchive). Returns the block, or 0
   (freeing it) if the read or the mount fails. */
enum { ARCHIVE_HEAD_SIZE = 0x60 };
struct S82 *MountArchiveFromPath(char *name, char *path, void *heap) {
    FSFile file;
    struct S82 *result = 0;
    struct S82 *ptr;
    char *p60;
    int diff, aligned;

    FS_InitFile(&file);
    myFS_OpenFile(&file, path);
    diff = FS_GetLength(&file);
    aligned = (diff + ARCHIVE_ALIGN - 1) & ~(ARCHIVE_ALIGN - 1);
    ptr = (struct S82 *)((mHeap::Heap_t *)heap)->_Allocate(aligned + ARCHIVE_HEAD_SIZE, -ARCHIVE_ALIGN);
    p60 = (char *)ptr + ARCHIVE_HEAD_SIZE;
    DC_FlushRange(p60, aligned);
    if (myFS_ReadFile(&file, p60, diff) == diff && NNS_FndMountArchive(ptr, name, p60)) {
        result = ptr;
    } else {
        ((mHeap::Heap_t *)heap)->_Deallocate(ptr);
    }
    FS_CloseFile(&file);
    return result;
}

/* Unmount the archive and give its block back to heap. */
void UnmountArchive(struct S82 *archive, void *heap) {
    NNS_FndUnmountArchive(archive);
    ((mHeap::Heap_t *)heap)->_Deallocate(archive);
}

/* Mount archive idx from its .narc on first use; nonzero once it is mounted. */
int LoadArchive(int idx) {
    ArchiveTableEntry *e = &gArchiveTable[idx];
    if (e->archive == 0) {
        e->heap = Memory::defaultHeapPtr;
        e->archive = MountArchiveFromPath(e->name, e->path, e->heap);
    }
    return e->archive != 0;
}

/* Give archive i back to the heap it came from, if it is mounted. */
void UnloadArchive(int i) {
    ArchiveTableEntry *p = &gArchiveTable[i];
    struct S82 *a = p->archive;
    if (a == 0)
        return;
    UnmountArchive(a, p->heap);
    p->archive = 0;
    p->heap = 0;
}

void LoadTextNarcs(void) {
    s32 archiveID;
    s32 lang;

    if (!LoadArchive(ARCHIVE_C2D))
        return;

    archiveID = ARCHIVE_CEE;
    lang = GetOwnerLanguage();
    switch (lang) {
    case OS_LANGUAGE_FRENCH:
        archiveID = ARCHIVE_CEF;
        break;
    case OS_LANGUAGE_GERMAN:
        archiveID = ARCHIVE_CEG;
        break;
    case OS_LANGUAGE_ITALIAN:
        archiveID = ARCHIVE_CEI;
        break;
    case OS_LANGUAGE_SPANISH:
        archiveID = ARCHIVE_CES;
        break;
    default:
        break;
    }
    LoadArchive(archiveID);
}

/* Unload every mounted archive. Unlike UnloadArchive it leaves heap set. */
void UnloadArchives(void) {
    unsigned int i;
    ArchiveTableEntry *p = gArchiveTable;
    for (i = 0; i < ARCHIVE_TABLE_COUNT; i++) {
        if (p->archive != 0) {
            UnmountArchive(p->archive, p->heap);
            p->archive = 0;
        }
        p++;
    }
}

/* Unload the archive a file lookup mounted for itself, if there is one
   (gAutoMountedArchive holds its index), then set the index to -1 (none). */
void UnloadAutoMountedArchive(void) {
    if (gAutoMountedArchive < 0) {
        return;
    }
    UnloadArchive(gAutoMountedArchive);
    gAutoMountedArchive = -1;
}

/* The address of archived file val's bytes inside its mounted archive
   (NNS_FndGetArchiveFileByIndex), mounting the archive first if needed. 0 for a FAT id
   (below 0x8000), which has no in-memory copy. */
unsigned char *GetArchivedFileData(unsigned int val) {
    unsigned int i;
    ArchiveTableEntry *e;
    if (val < ARCHIVED_FILE_ID_FIRST)
        return 0;
    e = gArchiveTable;
    for (i = 0; i < ARCHIVE_TABLE_COUNT; i++) {
        if (e->firstFileId <= val && val < e->endFileId) {
            if (e->archive == 0) {
                if (LoadArchive(i))
                    gAutoMountedArchive = i;
                if (e->archive == 0) {
                    OS_Terminate();
                    return 0;
                }
            }
            return NNS_FndGetArchiveFileByIndex(e->archive, val - e->firstFileId);
        }
        e++;
    }
    OS_Terminate();
    return 0;
}

/* Open game file id into the FSFile at file. Ids below 0x8000 are FAT ids
   in the ROM archive (MakeRomFileID builds the FSFileID); higher ids are
   opened inside the archive whose range holds them, mounting it first if
   needed (and recording it in gAutoMountedArchive). Any failure is fatal. */
int OpenGameFile(FSFile *file, unsigned int id) {
    int result = 0;

    FS_InitFile(file);

    if (id < ARCHIVED_FILE_ID_FIRST) {
        FSFileID arg;
        arg = MakeRomFileID(id);
        result = myFS_OpenFileFast(file, arg);
    } else {
        unsigned int i = 0;
        ArchiveTableEntry *e = gArchiveTable;
        do {
            if (e->firstFileId <= id && id < e->endFileId) {
                if (e->archive == 0) {
                    if (LoadArchive(i) != 0)
                        gAutoMountedArchive = i;
                    if (e->archive == 0) {
                        OS_Terminate();
                        return 0;
                    }
                }
                result = NNS_FndOpenArchiveFileByIndex(file, e->archive, id - e->firstFileId);
                break;
            }
            i++;
            e++;
        } while (i < ARCHIVE_TABLE_COUNT);
    }

    if (result == 0)
        OS_Terminate();
    return result;
}

/* Build the FSFileID for FAT file id arg in the ROM archive. The struct
   comes back by value: the copy out of the return slot is the one place in
   the run where mwccarm keeps a fieldwise struct copy it would otherwise
   optimise away, which is how the ROM's shape pins the spelling. */
FSFileID MakeRomFileID(int arg) {
    FSFileID t;
    t.file_id = arg;
    t.arc = gLastPathArchive;
    return t;
}

/* Whether the file bytes at a open with the "LZ77" tag (memcmp of the
   first 4 bytes). The loaders then read the LZ header at
   a + 4 (GetLZDecompressedSize) and decompress from there. The file address is an
   int here, as most of the callers declare it. */
int IsLZ77Tagged(const void *a) {
    return memcmp(a, sLZ77Tag, LZ77_TAG_SIZE) == 0;
}

/* Read up to n bytes of the open file into buf (cache-maintained around the
   read), close it and unload any archive the open mounted. The length read,
   or 0 if the read came up short. The LZ77-tag test on the result is made
   and dropped: this path never decompresses. */
int ReadOpenFile(FSFile *self, void *buf, unsigned int n) {
    int r;
    unsigned int len = FS_GetLength(self);
    if (len > n)
        len = n;
    DC_FlushRange(buf, len);
    r = myFS_ReadFile(self, buf, len);
    FS_CloseFile(self);
    UnloadAutoMountedArchive();
    if (len != r)
        return 0;
    IsLZ77Tagged(buf);
    DC_StoreRange(buf, len);
    return len;
}

/* Open the file fileId names (ReadFileByPath passes it by value), crash if
   it will not open, and read up to size bytes of it into dst
   (ReadOpenFile). */
int ReadFileByID(FSFileID fileId, void *dst, int size) {
    FSFile file;
    FS_InitFile(&file);
    if (myFS_OpenFileFast(&file, fileId) == 0) {
        OS_Terminate();
        return 0;
    }
    return ReadOpenFile(&file, dst, size);
}

/* Read up to size bytes of the ROM file at path into dst (ReadFileByID).
   LoadBuildTimeString reads "/BUILDTIME" this way. */
void ReadFileByPath(const char *path, void *dst, int size) {
    FSFileID fileId;
    myFS_ConvertPathToFileID(&fileId, path);
    ReadFileByID(fileId, dst, size);
}

/* Read the whole open file (more than 8 bytes, or crash) into a new heap
   block: an LZ77-tagged file is decompressed into a block of its unpacked
   size, anything else copied. Closes the file, unloads any archive the open
   mounted, and with flush set flushes the result from the data cache. */
void *ReadOpenFileToNewBlock(FSFile *file, int flush) {
    void *result = 0;
    unsigned int len = FS_GetLength(file);
    if (len > MIN_FILE_LENGTH) {
        u32 *buf = (u32 *)Memory::Allocate(len, -FILE_ALLOC_ALIGN);
        DC_FlushRange(buf, len);
        int readLen = myFS_ReadFile(file, buf, len);
        if (readLen != len)
            return result;
        if (IsLZ77Tagged(buf) != 0) {
            /* the LZ header word follows the "LZ77" tag */
            len = GetLZDecompressedSize(buf + 1);
            result = Memory::Allocate(len);
            DecompressLZ16(buf + 1, result);
        } else {
            result = Memory::Allocate(len);
            MI_CpuCopy8(buf, result, len);
        }
        Memory::Deallocate(buf);
    } else {
        OS_Terminate();
    }
    FS_CloseFile(file);
    UnloadAutoMountedArchive();
    if (flush != 0)
        DC_StoreRange(result, len);
    return result;
}

/* Load the file an FSFileID names (see ReadOpenFileToNewBlock); flush nonzero
   flushes the result from the data cache. */
void *LoadFileByID(FSFileID fileId, int flush) {
    FSFile file;
    void *result = 0;
    FS_InitFile(&file);
    if (myFS_OpenFileFast(&file, fileId) == 0)
        OS_Terminate();
    else
        result = ReadOpenFileToNewBlock(&file, flush);
    return result;
}

/* Load the ROM file at path into a new heap block, decompressed if it is
   LZ77-tagged, and flush it from the data cache (Ov004_LoadFileByPath). */
void *LoadFileByPath(const char *path) {
    FSFileID fileId;
    myFS_ConvertPathToFileID(&fileId, path);
    return LoadFileByID(fileId, 1);
}

int LoadFileAt(int handle, void *dest) {
    return LoadFileAtWithLimit(handle, dest, -1);
}

/* Read up to size bytes of the asset handle's file into dest (ReadOpenFile). */
int LoadFileAtWithLimit(unsigned int handle, void *dest, int size) {
    FSFile file;
    unsigned int r = GetAssetFileID(handle);
    OpenGameFile(&file, r);
    return ReadOpenFile(&file, dest, size);
}

/* Load file id (an asset handle, or an archived file id) into a new heap
   block, as SharedFilePtr::Load does: a file resident in a mounted archive
   is decompressed or copied out of it, anything else read through
   ReadOpenFileToNewBlock. flush nonzero flushes the result from the data cache. */
void *LoadFileToNewBlock(unsigned int id, int flush) {
    FSFile obj;
    FSFile file;
    unsigned char *p = GetArchivedFileData(id);
    if (p != 0) {
        unsigned int size;
        void *mem;
        if (IsLZ77Tagged(p)) {
            unsigned char *q = p + LZ77_TAG_SIZE;
            size = GetLZDecompressedSize(q);
            mem = Memory::Allocate(size);
            DecompressLZ16(q, mem);
        } else {
            OpenGameFile(&obj, id);
            size = FS_GetLength(&obj);
            FS_CloseFile(&obj);
            mem = Memory::Allocate(size, FILE_BLOCK_ALIGN);
            MI_CpuCopy8(p, mem, size);
        }
        UnloadAutoMountedArchive();
        if (flush != 0)
            DC_StoreRange(mem, size);
        return mem;
    }
    OpenGameFile(&file, GetAssetFileID(id));
    return ReadOpenFileToNewBlock(&file, flush);
}

/* LoadFileToNewBlock without the cache flush. */
void *LoadFileUnflushed(int handle) {
    return LoadFileToNewBlock(handle, 0);
}

void *LoadFile(int handle) {
    return LoadFileToNewBlock(handle, 1);
}

void Deallocate(void *ptr) {
    if (ptr)
        Memory::Deallocate(ptr);
}

u32 LoadCompressedFileAt(int fileID, void *target) {
    void *src;
    u32 size;

    src = LoadFileUnflushed(fileID);
    if (!src)
        return 0;

    size = GetLZDecompressedSize(src);
    DecompressLZ16(src, target);
    Deallocate(src);
    return size;
}

void LoadOverlay(int id) {
    u32 start;
    struct OverlaySlot *slot;
    u32 i;
    u32 total;
    FSFileID pair;
    FSOverlayInfo info;
    struct OverlaySlot *r;
    u32 end;
    myFS_LoadOverlayInfo(&info, MI_PROCESSOR_ARM9, id);
    if (Link_HasFileReadFailed() != 0) {
        return;
    }
    pair = FS_GetOverlayFileID(&info);
    slot = 0;
    total = info.header.ram_size + info.header.bss_size;
    start = (u32)info.header.ram_address;
    end = start + total;
    for (r = gLoadedOverlays, i = 0; i < NUM_OVERLAY_SLOTS; r++, i++) {
        if (r->id == OVERLAY_SLOT_FREE) {
            if (slot == 0) {
                slot = r;
            }
        } else if (((r->start + r->size) > start) && (end > r->start)) {
            OS_Terminate();
        }
    }

    if (slot != 0) {
        slot->id = id;
        slot->start = start;
        slot->size = total;
    }
    FS_LoadOverlay(MI_PROCESSOR_ARM9, id);
    Link_HasFileReadFailed();
}

/* Poison an unloaded overlay's RAM (UnloadOverlay): invalidate both caches
   over its code and bss, then fill them with 0xe6000010, an ARM undefined
   instruction, so a stale call into it traps. */
void PoisonOverlayMemory(FSOverlayInfo *info) {
    u32 ramSize;
    u32 bssSize;
    void *ptr;
    u32 len;
    volatile u32 fillVal;

    ramSize = info->header.ram_size;
    bssSize = info->header.bss_size;
    ptr = info->header.ram_address;
    len = ramSize + bssSize;

    IC_InvalidateRange(ptr, len);
    DC_InvalidateRange(ptr, len);

    fillVal = OVERLAY_POISON_INSN;
    MI_CpuFill32(ptr, fillVal, len);
}

void UnloadOverlay(int id) {
    FSOverlayInfo info;
    struct OverlaySlot *found = 0;
    unsigned int i;
    struct OverlaySlot *r = gLoadedOverlays;
    for (i = 0; i < NUM_OVERLAY_SLOTS; i++, r++) {
        if (r->id == id) {
            r->id = -1;
            r->start = 0;
            found = r;
            r->size = 0;
        }
    }
    if (found == 0)
        OS_Terminate();
    FS_UnloadOverlay(MI_PROCESSOR_ARM9, id);
    myFS_LoadOverlayInfo(&info, 0, id);
    if (Link_HasFileReadFailed() != 0)
        return;
    PoisonOverlayMemory(&info);
}

/* UnloadOverlay for an overlay that may not be loaded: free its slot, and if
   it had one, unload ARM9 overlay `key` and, unless Link_HasFileReadFailed says
   otherwise, poison its RAM (PoisonOverlayMemory). Where UnloadOverlay crashes on
   an overlay with no slot, this returns. */
void UnloadOverlayIfLoaded(int key) {
    FSOverlayInfo info;
    struct OverlaySlot *found = 0;
    unsigned int i;
    for (i = 0; i < NUM_OVERLAY_SLOTS; i++) {
        struct OverlaySlot *e = &gLoadedOverlays[i];
        if (e->id == key) {
            e->id = -1;
            e->start = 0;
            found = e;
            e->size = 0;
        }
    }
    if (found == 0)
        return;
    FS_UnloadOverlay(MI_PROCESSOR_ARM9, key);
    myFS_LoadOverlayInfo(&info, 0, key);
    if (Link_HasFileReadFailed() != 0)
        return;
    PoisonOverlayMemory(&info);
}

/* Free every loaded-overlay slot. */
void ResetOverlaySlots(void) {
    unsigned int i;
    struct OverlaySlot *p = gLoadedOverlays;
    for (i = 0; i < NUM_OVERLAY_SLOTS; i++, p++) {
        p->id = -1;
        p->start = 0;
        p->size = 0;
    }
}
}
