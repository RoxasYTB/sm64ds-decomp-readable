#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_mesh.h"

namespace Memory {
void* allocate(u32 size);
void* allocate(u32 size, int align);
void deallocate(void* ptr);
}

#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/fs/fs_file_handle.h"

#define FILE_ALLOC_ALIGN  0x20
#define LZ77_TAG_SIZE     4
#define LZ77_MIN_FILE     8
#define SHARED_REF_MAX    255

extern "C" {
extern unsigned int g_last_used_file_id;

unsigned int get_asset_file_id(unsigned int);
unsigned char* get_archived_file_data(unsigned int val);
int is_lz77_tagged(const void* a);
unsigned int get_lz_decompressed_size(const void* p);
void decompress_lz16(void* src, void* dst);
int open_game_file(void* buf, unsigned int x);
void unload_auto_mounted_archive(void);
int myFS_ReadFile(void* a, void* b, int c);
}

unsigned int trim_model_file(void* file);

SharedFileRef::SharedFileRef(unsigned int id)
{
    init_handle(id);
}

SharedFileRef::~SharedFileRef()
{
    g_last_used_file_id = fileID;
}

void SharedFileRef::init_handle(unsigned int id)
{
    file_ptr = 0;
    num_refs = 0;
    fileID = get_asset_file_id(id);
}

void* SharedFileRef::load()
{
    g_last_used_file_id = fileID;
    unsigned char* p = get_archived_file_data(fileID);
    if (p != 0) {
        unsigned int size;
        void* mem;
        if (is_lz77_tagged(p)) {
            unsigned char* q = p + LZ77_TAG_SIZE;
            size = get_lz_decompressed_size(q);
            mem = Memory::allocate(size);
            decompress_lz16(q, mem);
        } else {
            FSFile obj;
            open_game_file(&obj, fileID);
            size = FS_GetLength(&obj);
            FS_CloseFile(&obj);
            mem = Memory::allocate(size, FILE_ALLOC_ALIGN);
            MI_CpuCopy8(p, mem, size);
        }
        unload_auto_mounted_archive();
        DC_StoreRange(mem, size);
        file_ptr = mem;
        return file_ptr;
    }

    FSFile game_file;
    void* cp;
    unsigned int csize;
    unsigned char* raw;
    int fsize;

    open_game_file(&game_file, fileID);
    fsize = FS_GetLength(&game_file);
    if (fsize <= LZ77_MIN_FILE)
        OS_Terminate();
    raw = (unsigned char*)Memory::allocate(fsize, FILE_ALLOC_ALIGN);
    DC_FlushRange(raw, fsize);
    int r = myFS_ReadFile(&game_file, raw, fsize);
    if (r != fsize)
        return 0;
    FS_CloseFile(&game_file);
    unload_auto_mounted_archive();
    if (is_lz77_tagged(raw) != 0) {
        unsigned int t;
        cp = raw + LZ77_TAG_SIZE;
        t = get_lz_decompressed_size(cp);
        csize = fsize - LZ77_TAG_SIZE;
        fsize = t;
        void* compressed = Memory::allocate(csize);
        MI_CpuCopy8(cp, compressed, csize);
        Memory::deallocate(raw);
        raw = (unsigned char*)Memory::allocate(fsize);
        decompress_lz16(compressed, raw);
        Memory::deallocate(compressed);
    }
    DC_StoreRange(raw, fsize);
    file_ptr = raw;
    return file_ptr;
}

void SharedFileRef::free_file()
{
    g_last_used_file_id = fileID;
    Memory::deallocate(file_ptr);
    file_ptr = 0;
}

void* SharedFileRef::load_file()
{
    g_last_used_file_id = fileID;

    if (num_refs == 0) {
        if (!load())
            return 0;
    }

    if (num_refs >= SHARED_REF_MAX) {
        return 0;
    }

    num_refs += 1;
    return file_ptr;
}

void SharedFileRef::release()
{
    g_last_used_file_id = fileID;

    if (num_refs == 0)
        return;

    num_refs -= 1;

    if (num_refs != 0)
        return;

    free_file();
}

CollisionFileRef::CollisionFileRef(unsigned int id)
    : SharedFileRef(id)
{ }

CollisionFileRef::~CollisionFileRef()
{ }

KCLFile* dBgW_Kc::load_file(SharedFileRef& ptr)
{
    u8 refs;
    KCLFile* file;

    ptr.load_file();
    refs = ptr.num_refs;
    file = (KCLFile*)ptr.file_ptr;
    if (refs == 1 && file != 0) {
        update_file_offsets(*file);
    }
    return file;
}

ModelFileRef::ModelFileRef(unsigned int id)
    : SharedFileRef(id)
{ }

ModelFileRef::~ModelFileRef()
{ }

void SharedFileRef::reallocate_model_file()
{
    trim_model_file(file_ptr);
}

BMDFile* dExtSimpleModel_c::load_file(SharedFileRef& ptr)
{
    BMDFile* file_ptr;
    ptr.load_file();
    file_ptr = (BMDFile*)ptr.file_ptr;
    if (ptr.num_refs == 1 && file_ptr != 0) {
        update_file_offsets(*file_ptr);
        add_to_common_model_data_arr(*file_ptr);
        ptr.reallocate_model_file();
    }
    return file_ptr;
}

ModelFileRefA::ModelFileRefA(unsigned int id)
    : ModelFileRef(id)
{ }

ModelFileRefA::~ModelFileRefA()
{ }

int SharedFileRef::set_model_file_of(dExtModel_c* model, int arg)
{
    int result = 0;
    if (model) {
        BMDFile* file = dExtSimpleModel_c::load_file(*this);
        if (file) {
            result = model->set_file(file, arg, -1);
            if (!result) {
                release();
            }
        }
    }
    return result;
}

AnimationFileRef::AnimationFileRef(unsigned int id)
    : SharedFileRef(id)
{ }

AnimationFileRef::~AnimationFileRef()
{ }

BCAFile* dExtFrameCtrl_c::load_file(SharedFileRef& ptr)
{
    u8 refs;
    BCAFile* file;

    ptr.load_file();
    refs = ptr.num_refs;
    file = (BCAFile*)ptr.file_ptr;
    if (refs == 1 && file != 0) {
        update_file_offsets(*file);
    }
    return file;
}

TexPatternFileRef::TexPatternFileRef(unsigned int id)
    : SharedFileRef(id)
{ }

TexPatternFileRef::~TexPatternFileRef()
{ }

BTPFile* dExtAnmTexPat_c::load_file(SharedFileRef& ptr)
{
    BTPFile* file_ptr;
    ptr.load_file();
    file_ptr = (BTPFile*)ptr.file_ptr;
    if (ptr.num_refs == 1 && file_ptr != 0) {
        update_file_offsets(*file_ptr);
    }
    return file_ptr;
}

ModelFileRefB::ModelFileRefB(unsigned int id)
    : ModelFileRef(id)
{ }

ModelFileRefB::~ModelFileRefB()
{ }

void* SharedFileRef::load_bmd_rebased()
{
    BMDFile* loaded;
    load_file();
    loaded = (BMDFile*)file_ptr;
    if (num_refs == 1 && loaded != 0) {
        dExtSimpleModel_c::update_file_offsets(*loaded);
    }
    return loaded;
}
