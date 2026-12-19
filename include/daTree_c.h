#ifndef DATREE_C_H
#define DATREE_C_H
#include "types.h"
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"

struct daTree_c : dActor_c {
    dExtSimpleModel_c mModel[5];

    virtual ~daTree_c() {}
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
};

typedef char daTree_c_size_must_be_0x264[sizeof(daTree_c) == 0x264 ? 1 : -1];

#endif
