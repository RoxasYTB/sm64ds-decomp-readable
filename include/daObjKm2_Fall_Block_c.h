#ifndef DAOBJKM2_FALL_BLOCK_C_H
#define DAOBJKM2_FALL_BLOCK_C_H

#include "types.h"
#include "daObjFallBlock_c.h"

struct daObjKm2_Fall_Block_c : daObjFallBlock_c {
    virtual ~daObjKm2_Fall_Block_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjKm2_Fall_Block_c_size_must_be_0x34c[
    sizeof(daObjKm2_Fall_Block_c) == 0x34c ? 1 : -1];

#endif
