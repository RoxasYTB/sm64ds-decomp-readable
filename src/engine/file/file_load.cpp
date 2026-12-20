#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_overlays.h"
#include "nitro/fs/fs_internal_views.h"
#include "engine/file/archive_table.h"
#include "msl/msl_string.h"
#include "engine/heap/memory_api.h"
#include "engine/heap/heap_core.h"
#include "engine/file/file_load.h"
#include "engine/file/file_system.h"
#include "engine/link/wireless_session.h"
#define OS_LANGUAGE_FRENCH  2
#define OS_LANGUAGE_GERMAN  3
#define OS_LANGUAGE_ITALIAN 4
#define OS_LANGUAGE_SPANISH 5
#define ARCHIVE_ALIGN       16
#define LZ77_TAG_SIZE       4
#define MIN_FILE_LENGTH     8
#define FILE_ALLOC_ALIGN    4
#define FILE_BLOCK_ALIGN    0x20

signed char g_auto_mounted_archive = -1;

#define NUM_OVERLAY_SLOTS   12
#define OVERLAY_SLOT_FREE   0xffffffff
#define OVERLAY_POISON_INSN 0xe6000010

extern "C" {
struct OverlaySlot {
    int id, start, size;
};

extern void decompress_lz16(void* src, void* dst);
extern int NNS_FndOpenArchiveFileByIndex(FSFile* file, struct ArchiveHandle* archive, unsigned int index);
extern unsigned char* NNS_FndGetArchiveFileByIndex(struct ArchiveHandle* archive, unsigned int i);
extern int NNS_FndUnmountArchive(struct ArchiveHandle* archive);
extern int NNS_FndMountArchive(struct ArchiveHandle* archive, char* name, char* narc);
extern s32 get_owner_language(void);
extern int s_lz77_tag[];

FSFileID make_rom_file_id(int arg);
int load_file_at_with_limit(unsigned int handle, void* dest, int size);

int g_asset_handle_count;
FSArchive* g_last_path_archive;
unsigned short* g_asset_handle_table;
unsigned int g_last_used_file_id;
const char* g_failed_file_call_name;
struct OverlaySlot g_loaded_overlays[NUM_OVERLAY_SLOTS] = { 0 };

int alloc_asset_handle_table(int n)
{
    unsigned int sz = n * 2;
    unsigned short* p = (unsigned short*)Memory::allocate(sz);
    g_asset_handle_table = p;
    MI_CpuClear8(p, sz);
    g_asset_handle_count = n;
    return 1;
}

void set_asset_handle_file_id(unsigned int i, int sound_file_id)
{
    g_asset_handle_table[i] = sound_file_id;
}

unsigned int get_asset_file_id(unsigned int i)
{
    return i < ARCHIVED_FILE_ID_FIRST ? g_asset_handle_table[i] : i;
}

int convert_path_to_file_id(const char* path)
{
    FSFileID file_id;
    myFS_ConvertPathToFileID(&file_id, path);
    g_last_path_archive = file_id.arc;
    return file_id.file_id;
}

enum {
    ARCHIVE_HEAD_SIZE = 0x60
};
struct ArchiveHandle* mount_archive_from_path(char* name, char* path, void* heap)
{
    FSFile file;
    struct ArchiveHandle* result = 0;
    struct ArchiveHandle* pointer;
    char* archive_data;
    int diff, aligned;

    FS_InitFile(&file);
    myFS_OpenFile(&file, path);
    diff = FS_GetLength(&file);
    aligned = (diff + ARCHIVE_ALIGN - 1) & ~(ARCHIVE_ALIGN - 1);
    pointer = (struct ArchiveHandle*)((mHeap::Heap_t*)heap)
                      ->do_allocate(aligned + ARCHIVE_HEAD_SIZE, -ARCHIVE_ALIGN);
    archive_data = (char*)pointer + ARCHIVE_HEAD_SIZE;
    DC_FlushRange(archive_data, aligned);
    if (myFS_ReadFile(&file, archive_data, diff) == diff
        && NNS_FndMountArchive(pointer, name, archive_data)) {
        result = pointer;
    } else {
        ((mHeap::Heap_t*)heap)->do_deallocate(pointer);
    }
    FS_CloseFile(&file);
    return result;
}

void unmount_archive(struct ArchiveHandle* archive, void* heap)
{
    NNS_FndUnmountArchive(archive);
    ((mHeap::Heap_t*)heap)->do_deallocate(archive);
}

int load_archive(int idx)
{
    ArchiveListEntry* e = &g_archive_table[idx];
    if (e->archive == 0) {
        e->heap = Memory::default_heap_ptr;
        e->archive = mount_archive_from_path(e->name, e->path, e->heap);
    }
    return e->archive != 0;
}

void unload_archive(int i)
{
    ArchiveListEntry* p = &g_archive_table[i];
    struct ArchiveHandle* a = p->archive;
    if (a == 0)
        return;
    unmount_archive(a, p->heap);
    p->archive = 0;
    p->heap = 0;
}

void load_text_narcs(void)
{
    s32 archive_id;
    s32 lang;

    if (!load_archive(ARCHIVE_C2D))
        return;

    archive_id = ARCHIVE_CEE;
    lang = get_owner_language();
    switch (lang) {
        case OS_LANGUAGE_FRENCH:
            archive_id = ARCHIVE_CEF;
            break;
        case OS_LANGUAGE_GERMAN:
            archive_id = ARCHIVE_CEG;
            break;
        case OS_LANGUAGE_ITALIAN:
            archive_id = ARCHIVE_CEI;
            break;
        case OS_LANGUAGE_SPANISH:
            archive_id = ARCHIVE_CES;
            break;
        default:
            break;
    }
    load_archive(archive_id);
}

void unload_archives(void)
{
    unsigned int i;
    ArchiveListEntry* p = g_archive_table;
    for (i = 0; i < ARCHIVE_TABLE_COUNT; i++) {
        if (p->archive != 0) {
            unmount_archive(p->archive, p->heap);
            p->archive = 0;
        }
        p++;
    }
}

void unload_auto_mounted_archive(void)
{
    if (g_auto_mounted_archive < 0) {
        return;
    }
    unload_archive(g_auto_mounted_archive);
    g_auto_mounted_archive = -1;
}

unsigned char* get_archived_file_data(unsigned int val)
{
    unsigned int i;
    ArchiveListEntry* e;
    if (val < ARCHIVED_FILE_ID_FIRST)
        return 0;
    e = g_archive_table;
    for (i = 0; i < ARCHIVE_TABLE_COUNT; i++) {
        if (e->first_file_id <= val && val < e->end_file_id) {
            if (e->archive == 0) {
                if (load_archive(i))
                    g_auto_mounted_archive = i;
                if (e->archive == 0) {
                    OS_Terminate();
                    return 0;
                }
            }
            return NNS_FndGetArchiveFileByIndex(e->archive, val - e->first_file_id);
        }
        e++;
    }
    OS_Terminate();
    return 0;
}

int open_game_file(FSFile* file, unsigned int id)
{
    int result = 0;

    FS_InitFile(file);

    if (id < ARCHIVED_FILE_ID_FIRST) {
        FSFileID arg;
        arg = make_rom_file_id(id);
        result = myFS_OpenFileFast(file, arg);
    } else {
        unsigned int i = 0;
        ArchiveListEntry* e = g_archive_table;
        do {
            if (e->first_file_id <= id && id < e->end_file_id) {
                if (e->archive == 0) {
                    if (load_archive(i) != 0)
                        g_auto_mounted_archive = i;
                    if (e->archive == 0) {
                        OS_Terminate();
                        return 0;
                    }
                }
                result = NNS_FndOpenArchiveFileByIndex(file, e->archive, id - e->first_file_id);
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

FSFileID make_rom_file_id(int arg)
{
    FSFileID t;
    t.file_id = arg;
    t.arc = g_last_path_archive;
    return t;
}

int is_lz77_tagged(const void* a)
{
    return memcmp(a, s_lz77_tag, LZ77_TAG_SIZE) == 0;
}

int read_open_file(FSFile* self, void* buffer, unsigned int n)
{
    int r;
    unsigned int length = FS_GetLength(self);
    if (length > n)
        length = n;
    DC_FlushRange(buffer, length);
    r = myFS_ReadFile(self, buffer, length);
    FS_CloseFile(self);
    unload_auto_mounted_archive();
    if (length != r)
        return 0;
    is_lz77_tagged(buffer);
    DC_StoreRange(buffer, length);
    return length;
}

int read_file_by_id(FSFileID sound_file_id, void* dst, int size)
{
    FSFile file;
    FS_InitFile(&file);
    if (myFS_OpenFileFast(&file, sound_file_id) == 0) {
        OS_Terminate();
        return 0;
    }
    return read_open_file(&file, dst, size);
}

void read_file_by_path(const char* path, void* dst, int size)
{
    FSFileID sound_file_id;
    myFS_ConvertPathToFileID(&sound_file_id, path);
    read_file_by_id(sound_file_id, dst, size);
}

void* read_open_file_to_new_block(FSFile* file, int flush)
{
    void* result = 0;
    unsigned int length = FS_GetLength(file);
    if (length > MIN_FILE_LENGTH) {
        u32* buffer = (u32*)Memory::allocate(length, -FILE_ALLOC_ALIGN);
        DC_FlushRange(buffer, length);
        int read_len = myFS_ReadFile(file, buffer, length);
        if (read_len != length)
            return result;
        if (is_lz77_tagged(buffer) != 0) {
            length = get_lz_decompressed_size(buffer + 1);
            result = Memory::allocate(length);
            decompress_lz16(buffer + 1, result);
        } else {
            result = Memory::allocate(length);
            MI_CpuCopy8(buffer, result, length);
        }
        Memory::deallocate(buffer);
    } else {
        OS_Terminate();
    }
    FS_CloseFile(file);
    unload_auto_mounted_archive();
    if (flush != 0)
        DC_StoreRange(result, length);
    return result;
}

void* load_file_by_id(FSFileID sound_file_id, int flush)
{
    FSFile file;
    void* result = 0;
    FS_InitFile(&file);
    if (myFS_OpenFileFast(&file, sound_file_id) == 0)
        OS_Terminate();
    else
        result = read_open_file_to_new_block(&file, flush);
    return result;
}

void* load_file_by_path(const char* path)
{
    FSFileID sound_file_id;
    myFS_ConvertPathToFileID(&sound_file_id, path);
    return load_file_by_id(sound_file_id, 1);
}

int load_file_at(int handle, void* dest)
{
    return load_file_at_with_limit(handle, dest, -1);
}

int load_file_at_with_limit(unsigned int handle, void* dest, int size)
{
    FSFile file;
    unsigned int r = get_asset_file_id(handle);
    open_game_file(&file, r);
    return read_open_file(&file, dest, size);
}

void* load_file_to_new_block(unsigned int id, int flush)
{
    FSFile obj;
    FSFile file;
    unsigned char* p = get_archived_file_data(id);
    if (p != 0) {
        unsigned int size;
        void* mem;
        if (is_lz77_tagged(p)) {
            unsigned char* q = p + LZ77_TAG_SIZE;
            size = get_lz_decompressed_size(q);
            mem = Memory::allocate(size);
            decompress_lz16(q, mem);
        } else {
            open_game_file(&obj, id);
            size = FS_GetLength(&obj);
            FS_CloseFile(&obj);
            mem = Memory::allocate(size, FILE_BLOCK_ALIGN);
            MI_CpuCopy8(p, mem, size);
        }
        unload_auto_mounted_archive();
        if (flush != 0)
            DC_StoreRange(mem, size);
        return mem;
    }
    open_game_file(&file, get_asset_file_id(id));
    return read_open_file_to_new_block(&file, flush);
}

void* load_file_unflushed(int handle)
{
    return load_file_to_new_block(handle, 0);
}

void* load_file(int handle)
{
    return load_file_to_new_block(handle, 1);
}

void deallocate(void* pointer)
{
    if (pointer)
        Memory::deallocate(pointer);
}

u32 load_compressed_file_at(int fileID, void* target)
{
    void* src;
    u32 size;

    src = load_file_unflushed(fileID);
    if (!src)
        return 0;

    size = get_lz_decompressed_size(src);
    decompress_lz16(src, target);
    deallocate(src);
    return size;
}

void load_overlay(int id)
{
    u32 start;
    struct OverlaySlot* free_slot;
    u32 i;
    u32 total;
    FSFileID pair;
    FSOverlayInfo details;
    struct OverlaySlot* r;
    u32 end;
    myFS_LoadOverlayInfo(&details, MI_PROCESSOR_ARM9, id);
    if (link_has_file_read_failed() != 0) {
        return;
    }
    pair = FS_GetOverlayFileID(&details);
    free_slot = 0;
    total = details.header.ram_size + details.header.bss_size;
    start = (u32)details.header.ram_address;
    end = start + total;
    for (r = g_loaded_overlays, i = 0; i < NUM_OVERLAY_SLOTS; r++, i++) {
        if (r->id == OVERLAY_SLOT_FREE) {
            if (free_slot == 0) {
                free_slot = r;
            }
        } else if (((r->start + r->size) > start) && (end > r->start)) {
            OS_Terminate();
        }
    }

    if (free_slot != 0) {
        free_slot->id = id;
        free_slot->start = start;
        free_slot->size = total;
    }
    FS_LoadOverlay(MI_PROCESSOR_ARM9, id);
    link_has_file_read_failed();
}

void PoisonOverlayMemory(FSOverlayInfo* details)
{
    u32 ramSize;
    u32 bssSize;
    void* pointer;
    u32 length;
    volatile u32 fill_val;

    ramSize = details->header.ram_size;
    bssSize = details->header.bss_size;
    pointer = details->header.ram_address;
    length = ramSize + bssSize;

    IC_InvalidateRange(pointer, length);
    DC_InvalidateRange(pointer, length);

    fill_val = OVERLAY_POISON_INSN;
    MI_CpuFill32(pointer, fill_val, length);
}

void unload_overlay(int id)
{
    FSOverlayInfo details;
    struct OverlaySlot* found_slot = 0;
    unsigned int i;
    struct OverlaySlot* r = g_loaded_overlays;
    for (i = 0; i < NUM_OVERLAY_SLOTS; i++, r++) {
        if (r->id == id) {
            r->id = -1;
            r->start = 0;
            found_slot = r;
            r->size = 0;
        }
    }
    if (found_slot == 0)
        OS_Terminate();
    FS_UnloadOverlay(MI_PROCESSOR_ARM9, id);
    myFS_LoadOverlayInfo(&details, 0, id);
    if (link_has_file_read_failed() != 0)
        return;
    PoisonOverlayMemory(&details);
}

void unload_overlay_if_loaded(int overlay_id)
{
    FSOverlayInfo details;
    struct OverlaySlot* found_slot = 0;
    unsigned int i;
    for (i = 0; i < NUM_OVERLAY_SLOTS; i++) {
        struct OverlaySlot* e = &g_loaded_overlays[i];
        if (e->id == overlay_id) {
            e->id = -1;
            e->start = 0;
            found_slot = e;
            e->size = 0;
        }
    }
    if (found_slot == 0)
        return;
    FS_UnloadOverlay(MI_PROCESSOR_ARM9, overlay_id);
    myFS_LoadOverlayInfo(&details, 0, overlay_id);
    if (link_has_file_read_failed() != 0)
        return;
    PoisonOverlayMemory(&details);
}

void reset_overlay_slots(void)
{
    unsigned int i;
    struct OverlaySlot* p = g_loaded_overlays;
    for (i = 0; i < NUM_OVERLAY_SLOTS; i++, p++) {
        p->id = -1;
        p->start = 0;
        p->size = 0;
    }
}
}
