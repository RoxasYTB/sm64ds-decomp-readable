#ifndef DAOBJTH_FALL_BLOCK_C_H
#define DAOBJTH_FALL_BLOCK_C_H

#include "base_types.h"
#include "game/actors/platform/falling_block.h"

struct daObjTh_Fall_Block_c : daObjFallBlock_c {
    virtual ~daObjTh_Fall_Block_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjTh_Fall_Block_c_size_must_be_0x34c[
    sizeof(daObjTh_Fall_Block_c) == 0x34c ? 1 : -1];

#endif
