#ifndef SHAREDFILEPTR_H
#define SHAREDFILEPTR_H

#include "base_types.h"

struct dExtModel_c;

struct SharedFilePtr {
    u16 fileID;
    u8 num_refs;
    void *file_ptr;

    SharedFilePtr(unsigned int fileID);
    ~SharedFilePtr();

    void reallocate_model_file();
    void Release();
    void *load_file();

    void *Load();
    void init_handle(unsigned int);
    void free_file();
    int set_model_file_of(dExtModel_c *, int);
    void *load_bmd_rebased();
};

typedef char SharedFilePtrSizeMustBe0x8[sizeof(SharedFilePtr) == 0x8 ? 1 : -1];

struct ClsnFile : SharedFilePtr {
    ClsnFile(unsigned int);
    ~ClsnFile();
};

struct ModelFile : SharedFilePtr {
    ModelFile(unsigned int);
    ~ModelFile();
};

struct ModelFileA : ModelFile {
    ModelFileA(unsigned int);
    ~ModelFileA();
};

struct AnimFile : SharedFilePtr {
    AnimFile(unsigned int);
    ~AnimFile();
};

struct TexSeqFile : SharedFilePtr {
    TexSeqFile(unsigned int);
    ~TexSeqFile();
};

struct ModelFileB : ModelFile {
    ModelFileB(unsigned int);
    ~ModelFileB();
};

typedef char ClsnFileSizeMustBe0x8[sizeof(ClsnFile) == 0x8 ? 1 : -1];
typedef char ModelFileSizeMustBe0x8[sizeof(ModelFile) == 0x8 ? 1 : -1];
typedef char ModelFileASizeMustBe0x8[sizeof(ModelFileA) == 0x8 ? 1 : -1];
typedef char AnimFileSizeMustBe0x8[sizeof(AnimFile) == 0x8 ? 1 : -1];
typedef char TexSeqFileSizeMustBe0x8[sizeof(TexSeqFile) == 0x8 ? 1 : -1];
typedef char ModelFileBSizeMustBe0x8[sizeof(ModelFileB) == 0x8 ? 1 : -1];

#endif
