#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_mesh.h"

namespace Memory {
void *Allocate(u32 size);
void *Allocate(u32 size, int align);
void Deallocate(void *ptr);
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
extern unsigned int gLastUsedFileID;

unsigned int GetAssetFileID(unsigned int);
unsigned char *GetArchivedFileData(unsigned int val);
int IsLZ77Tagged(const void *a);
unsigned int GetLZDecompressedSize(const void *p);
void DecompressLZ16(void *src, void *dst);
int OpenGameFile(void *buf, unsigned int x);
void UnloadAutoMountedArchive(void);
int myFS_ReadFile(void *a, void *b, int c);
}

unsigned int TrimModelFile(void *file);

SharedFilePtr::SharedFilePtr(unsigned int id) {
    InitHandle(id);
}

SharedFilePtr::~SharedFilePtr() {
    gLastUsedFileID = fileID;
}

void SharedFilePtr::InitHandle(unsigned int id) {
    filePtr = 0;
    numRefs = 0;
    fileID = GetAssetFileID(id);
}

void *SharedFilePtr::Load() {
    gLastUsedFileID = fileID;
    unsigned char *p = GetArchivedFileData(fileID);
    if (p != 0) {
        unsigned int size;
        void *mem;
        if (IsLZ77Tagged(p)) {
            unsigned char *q = p + LZ77_TAG_SIZE;
            size = GetLZDecompressedSize(q);
            mem = Memory::Allocate(size);
            DecompressLZ16(q, mem);
        } else {
            FSFile obj;
            OpenGameFile(&obj, fileID);
            size = FS_GetLength(&obj);
            FS_CloseFile(&obj);
            mem = Memory::Allocate(size, FILE_ALLOC_ALIGN);
            MI_CpuCopy8(p, mem, size);
        }
        UnloadAutoMountedArchive();
        DC_StoreRange(mem, size);
        filePtr = mem;
        return filePtr;
    }

    FSFile obj2;
    void *cp;
    unsigned int csize;
    unsigned char *raw;
    int fsize;

    OpenGameFile(&obj2, fileID);
    fsize = FS_GetLength(&obj2);
    if (fsize <= LZ77_MIN_FILE)
        OS_Terminate();
    raw = (unsigned char *)Memory::Allocate(fsize, FILE_ALLOC_ALIGN);
    DC_FlushRange(raw, fsize);
    int r = myFS_ReadFile(&obj2, raw, fsize);
    if (r != fsize)
        return 0;
    FS_CloseFile(&obj2);
    UnloadAutoMountedArchive();
    if (IsLZ77Tagged(raw) != 0) {
        unsigned int t;
        cp = raw + LZ77_TAG_SIZE;
        t = GetLZDecompressedSize(cp);
        csize = fsize - LZ77_TAG_SIZE;
        fsize = t;
        void *compressed = Memory::Allocate(csize);
        MI_CpuCopy8(cp, compressed, csize);
        Memory::Deallocate(raw);
        raw = (unsigned char *)Memory::Allocate(fsize);
        DecompressLZ16(compressed, raw);
        Memory::Deallocate(compressed);
    }
    DC_StoreRange(raw, fsize);
    filePtr = raw;
    return filePtr;
}

void SharedFilePtr::FreeFile() {
    gLastUsedFileID = fileID;
    Memory::Deallocate(filePtr);
    filePtr = 0;
}

void *SharedFilePtr::LoadFile() {
    gLastUsedFileID = fileID;

    if (numRefs == 0) {
        if (!Load())
            return 0;
    }

    if (numRefs >= SHARED_REF_MAX) {
        return 0;
    }

    numRefs += 1;
    return filePtr;
}

void SharedFilePtr::Release() {
    gLastUsedFileID = fileID;

    if (numRefs == 0)
        return;

    numRefs -= 1;

    if (numRefs != 0)
        return;

    FreeFile();
}

ClsnFile::ClsnFile(unsigned int id) : SharedFilePtr(id) {}

ClsnFile::~ClsnFile() {}

KCL_File *dBgW_Kc::LoadFile(SharedFilePtr &ptr) {
    u8 refs;
    KCL_File *file;

    ptr.LoadFile();
    refs = ptr.numRefs;
    file = (KCL_File *)ptr.filePtr;
    if (refs == 1 && file != 0) {
        UpdateFileOffsets(*file);
    }
    return file;
}

ModelFile::ModelFile(unsigned int id) : SharedFilePtr(id) {}

ModelFile::~ModelFile() {}

void SharedFilePtr::ReallocateModelFile() {
    TrimModelFile(filePtr);
}

BMD_File *dExtSimpleModel_c::LoadFile(SharedFilePtr &ptr) {
    BMD_File *filePtr;
    ptr.LoadFile();
    filePtr = (BMD_File *)ptr.filePtr;
    if (ptr.numRefs == 1 && filePtr != 0) {
        UpdateFileOffsets(*filePtr);
        AddToCommonModelDataArr(*filePtr);
        ptr.ReallocateModelFile();
    }
    return filePtr;
}

ModelFileA::ModelFileA(unsigned int id) : ModelFile(id) {}

ModelFileA::~ModelFileA() {}

int SharedFilePtr::SetModelFileOf(dExtModel_c *model, int arg) {
    int result = 0;
    if (model) {
        BMD_File *file = dExtSimpleModel_c::LoadFile(*this);
        if (file) {
            result = model->SetFile(file, arg, -1);
            if (!result) {
                Release();
            }
        }
    }
    return result;
}

AnimFile::AnimFile(unsigned int id) : SharedFilePtr(id) {}

AnimFile::~AnimFile() {}

BCA_File *dExtFrameCtrl_c::LoadFile(SharedFilePtr &ptr) {
    u8 refs;
    BCA_File *file;

    ptr.LoadFile();
    refs = ptr.numRefs;
    file = (BCA_File *)ptr.filePtr;
    if (refs == 1 && file != 0) {
        UpdateFileOffsets(*file);
    }
    return file;
}

TexSeqFile::TexSeqFile(unsigned int id) : SharedFilePtr(id) {}

TexSeqFile::~TexSeqFile() {}

BTP_File *dExtAnmTexPat_c::LoadFile(SharedFilePtr &ptr) {
    BTP_File *filePtr;
    ptr.LoadFile();
    filePtr = (BTP_File *)ptr.filePtr;
    if (ptr.numRefs == 1 && filePtr != 0) {
        UpdateFileOffsets(*filePtr);
    }
    return filePtr;
}

ModelFileB::ModelFileB(unsigned int id) : ModelFile(id) {}

ModelFileB::~ModelFileB() {}

void *SharedFilePtr::LoadBmdRebased() {
    BMD_File *loaded;
    LoadFile();
    loaded = (BMD_File *)filePtr;
    if (numRefs == 1 && loaded != 0) {
        dExtSimpleModel_c::UpdateFileOffsets(*loaded);
    }
    return loaded;
}
