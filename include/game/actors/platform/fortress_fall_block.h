#ifndef DAOBJBK_FALL_BLOCK_C_H
#define DAOBJBK_FALL_BLOCK_C_H

#include "base_types.h"
#include "game/actors/platform/falling_block.h"

struct daObjBk_Fall_Block_c : daObjFallBlock_c {
    virtual ~daObjBk_Fall_Block_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char
    daObjBk_Fall_Block_c_size_must_be_0x34c[sizeof(daObjBk_Fall_Block_c) == 0x34c ? 1 : -1];

#endif
