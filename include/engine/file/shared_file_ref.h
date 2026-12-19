#ifndef SHAREDFILEPTR_H
#define SHAREDFILEPTR_H

#include "base_types.h"

struct dExtModel_c;

struct SharedFilePtr {
    u16 fileID;
    u8 numRefs;
    void *filePtr;

    SharedFilePtr(unsigned int fileID);
    ~SharedFilePtr();

    void ReallocateModelFile();
    void Release();
    void *LoadFile();

    void *Load();
    void InitHandle(unsigned int);
    void FreeFile();
    int SetModelFileOf(dExtModel_c *, int);
    void *LoadBmdRebased();
};

typedef char SharedFilePtr_size_must_be_0x8[sizeof(SharedFilePtr) == 0x8 ? 1 : -1];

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

typedef char ClsnFile_size_must_be_0x8[sizeof(ClsnFile) == 0x8 ? 1 : -1];
typedef char ModelFile_size_must_be_0x8[sizeof(ModelFile) == 0x8 ? 1 : -1];
typedef char ModelFileA_size_must_be_0x8[sizeof(ModelFileA) == 0x8 ? 1 : -1];
typedef char AnimFile_size_must_be_0x8[sizeof(AnimFile) == 0x8 ? 1 : -1];
typedef char TexSeqFile_size_must_be_0x8[sizeof(TexSeqFile) == 0x8 ? 1 : -1];
typedef char ModelFileB_size_must_be_0x8[sizeof(ModelFileB) == 0x8 ? 1 : -1];

#endif
