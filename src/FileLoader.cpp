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

#define OS_LANGUAGE_FRENCH  2
#define OS_LANGUAGE_GERMAN  3
#define OS_LANGUAGE_ITALIAN 4
#define OS_LANGUAGE_SPANISH 5
#define ARCHIVE_ALIGN       16
#define LZ77_TAG_SIZE       4
#define MIN_FILE_LENGTH     8
#define FILE_ALLOC_ALIGN    4
#define FILE_BLOCK_ALIGN    0x20

signed char gAutoMountedArchive = -1;

#define NUM_OVERLAY_SLOTS   12
#define OVERLAY_SLOT_FREE   0xffffffff
#define OVERLAY_POISON_INSN 0xe6000010

extern "C" {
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

FSFileID MakeRomFileID(int arg);
int LoadFileAtWithLimit(unsigned int handle, void *dest, int size);

int gAssetHandleCount;
FSArchive *gLastPathArchive;
unsigned short *gAssetHandleTable;
unsigned int gLastUsedFileID;
void *gFailedFileCallName;
struct OverlaySlot gLoadedOverlays[NUM_OVERLAY_SLOTS] = {0};

int AllocAssetHandleTable(int n) {
    unsigned int sz = n * 2;
    unsigned short *p = (unsigned short *)Memory::Allocate(sz);
    gAssetHandleTable = p;
    MI_CpuClear8(p, sz);
    gAssetHandleCount = n;
    return 1;
}

void SetAssetHandleFileID(unsigned int i, int fileId) {
    gAssetHandleTable[i] = fileId;
}

unsigned int GetAssetFileID(unsigned int i) {
    return i < ARCHIVED_FILE_ID_FIRST ? gAssetHandleTable[i] : i;
}

int ConvertPathToFileID(const char *path) {
    FSFileID file_id;
    myFS_ConvertPathToFileID(&file_id, path);
    gLastPathArchive = file_id.arc;
    return file_id.file_id;
}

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

void UnmountArchive(struct S82 *archive, void *heap) {
    NNS_FndUnmountArchive(archive);
    ((mHeap::Heap_t *)heap)->_Deallocate(archive);
}

int LoadArchive(int idx) {
    ArchiveTableEntry *e = &gArchiveTable[idx];
    if (e->archive == 0) {
        e->heap = Memory::defaultHeapPtr;
        e->archive = MountArchiveFromPath(e->name, e->path, e->heap);
    }
    return e->archive != 0;
}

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

void UnloadAutoMountedArchive(void) {
    if (gAutoMountedArchive < 0) {
        return;
    }
    UnloadArchive(gAutoMountedArchive);
    gAutoMountedArchive = -1;
}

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

FSFileID MakeRomFileID(int arg) {
    FSFileID t;
    t.file_id = arg;
    t.arc = gLastPathArchive;
    return t;
}

int IsLZ77Tagged(const void *a) {
    return memcmp(a, sLZ77Tag, LZ77_TAG_SIZE) == 0;
}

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

int ReadFileByID(FSFileID fileId, void *dst, int size) {
    FSFile file;
    FS_InitFile(&file);
    if (myFS_OpenFileFast(&file, fileId) == 0) {
        OS_Terminate();
        return 0;
    }
    return ReadOpenFile(&file, dst, size);
}

void ReadFileByPath(const char *path, void *dst, int size) {
    FSFileID fileId;
    myFS_ConvertPathToFileID(&fileId, path);
    ReadFileByID(fileId, dst, size);
}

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

void *LoadFileByPath(const char *path) {
    FSFileID fileId;
    myFS_ConvertPathToFileID(&fileId, path);
    return LoadFileByID(fileId, 1);
}

int LoadFileAt(int handle, void *dest) {
    return LoadFileAtWithLimit(handle, dest, -1);
}

int LoadFileAtWithLimit(unsigned int handle, void *dest, int size) {
    FSFile file;
    unsigned int r = GetAssetFileID(handle);
    OpenGameFile(&file, r);
    return ReadOpenFile(&file, dest, size);
}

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
