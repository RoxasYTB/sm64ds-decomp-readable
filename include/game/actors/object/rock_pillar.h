#ifndef DAOBJKI_HASIRA_C_H
#define DAOBJKI_HASIRA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daPly_c;

struct daObjKi_Hasira_c : dBgActor_c {
    u8 mState;
    u8 mTurnTimer;
    s16 mFallSpeed;
    s16 mFallAccel;
    daPly_c *mTarget;

    virtual ~daObjKi_Hasira_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelMatrix();
};

typedef char daObjKi_Hasira_c_size_must_be_0x328[sizeof(daObjKi_Hasira_c) == 0x328 ? 1 : -1];

#endif
