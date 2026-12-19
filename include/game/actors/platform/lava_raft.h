#ifndef DAOBJFL_BLOCK_C_H
#define DAOBJFL_BLOCK_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjFl_Block_c : dBgActor_c {
    u8 pad_31e[0x2];
    s32 mMaxPosY;
    u8 mHadClsn;  

    virtual ~daObjFl_Block_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char daObjFl_Block_c_size_must_be_0x328[sizeof(daObjFl_Block_c) == 0x328 ? 1 : -1];

#endif
