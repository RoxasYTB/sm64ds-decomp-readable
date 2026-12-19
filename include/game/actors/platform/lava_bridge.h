#ifndef DAOBJFL_LONDON_C_H
#define DAOBJFL_LONDON_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjFl_London_c : dBgActor_c {
    virtual ~daObjFl_London_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelMatrix();

    u8 mCooldown;
    u8 mFlag;
};

typedef char daObjFl_London_c_size_must_be_0x320[sizeof(daObjFl_London_c) == 0x320 ? 1 : -1];

#endif
