#ifndef DAOBJFL_RING_C_H
#define DAOBJFL_RING_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjFl_Ring_c : dBgActor_c {
    u8 mState;
    u8 mSpawnGuard;
    u8 mTriggered;  

    u8 pad_321[0x1];
    u16 mCooldown;
    u16 mSpawnCount;
    u8 pad_326[0x2];

    virtual ~daObjFl_Ring_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(dBgW *, daObjFl_Ring_c *, dActor_c *);
};

typedef char daObjFl_Ring_c_size_must_be_0x328[sizeof(daObjFl_Ring_c) == 0x328 ? 1 : -1];

#endif
