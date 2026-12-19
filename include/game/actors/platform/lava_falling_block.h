#ifndef DAOBJFL_FALL_BLOCK_C_H
#define DAOBJFL_FALL_BLOCK_C_H

#include "base_types.h"
#include "game/actors/platform/falling_block.h"

#ifdef __cplusplus

struct daObjFl_Fall_Block_c : daObjFallBlock_c {
    virtual ~daObjFl_Fall_Block_c() {}
    int CleanupResources();
    int InitResources();
};

typedef char daObjFl_Fall_Block_c_size_must_be_0x34c[sizeof(daObjFl_Fall_Block_c) == 0x34c ? 1 : -1];

#endif

#endif
