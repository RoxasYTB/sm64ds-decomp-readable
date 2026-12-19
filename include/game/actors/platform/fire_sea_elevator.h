#ifndef DAOBJKM2_AGARU_C_H
#define DAOBJKM2_AGARU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjKm2_Agaru_c : dBgActor_c {
    s32 mRestY;
    u16 mWaitTimer;
    u8 mStoodOn;
    u8 mState;

    virtual ~daObjKm2_Agaru_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char daObjKm2_Agaru_c_size_must_be_0x328[sizeof(daObjKm2_Agaru_c) == 0x328 ? 1 : -1];

#endif
