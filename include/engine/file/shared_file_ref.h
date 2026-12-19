#ifndef SHAREDFILEPTR_H
#define SHAREDFILEPTR_H

#include "base_types.h"

struct dExtModel_c;

struct SharedFileRef {
    u16 fileID;
    u8 num_refs;
    void* file_ptr;

    SharedFileRef(unsigned int fileID);
    ~SharedFileRef();

    void reallocate_model_file();
    void release();
    void* load_file();

    void* load();
    void init_handle(unsigned int);
    void free_file();
    int set_model_file_of(dExtModel_c*, int);
    void* load_bmd_rebased();
};

typedef char SharedFilePtrSizeMustBe0x8[sizeof(SharedFileRef) == 0x8 ? 1 : -1];

struct CollisionFileRef : SharedFileRef {
    CollisionFileRef(unsigned int);
    ~CollisionFileRef();
};

struct ModelFileRef : SharedFileRef {
    ModelFileRef(unsigned int);
    ~ModelFileRef();
};

struct ModelFileRefA : ModelFileRef {
    ModelFileRefA(unsigned int);
    ~ModelFileRefA();
};

struct AnimationFileRef : SharedFileRef {
    AnimationFileRef(unsigned int);
    ~AnimationFileRef();
};

struct TexPatternFileRef : SharedFileRef {
    TexPatternFileRef(unsigned int);
    ~TexPatternFileRef();
};

struct ModelFileRefB : ModelFileRef {
    ModelFileRefB(unsigned int);
    ~ModelFileRefB();
};

typedef char ClsnFileSizeMustBe0x8[sizeof(CollisionFileRef) == 0x8 ? 1 : -1];
typedef char ModelFileSizeMustBe0x8[sizeof(ModelFileRef) == 0x8 ? 1 : -1];
typedef char ModelFileASizeMustBe0x8[sizeof(ModelFileRefA) == 0x8 ? 1 : -1];
typedef char AnimFileSizeMustBe0x8[sizeof(AnimationFileRef) == 0x8 ? 1 : -1];
typedef char TexSeqFileSizeMustBe0x8[sizeof(TexPatternFileRef) == 0x8 ? 1 : -1];
typedef char ModelFileBSizeMustBe0x8[sizeof(ModelFileRefB) == 0x8 ? 1 : -1];

#endif
