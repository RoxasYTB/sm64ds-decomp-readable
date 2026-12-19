#ifndef DAOBJFL_SEESAW_C_H
#define DAOBJFL_SEESAW_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjFl_Seesaw_c : dBgActor_c {
    s16 mSwingStep;
    u8 mSwingCooldown;
    u8 pad_321[0x3];

    virtual ~daObjFl_Seesaw_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelTransform();
};

typedef char daObjFl_Seesaw_c_size_must_be_0x324[sizeof(daObjFl_Seesaw_c) == 0x324 ? 1 : -1];

#endif
