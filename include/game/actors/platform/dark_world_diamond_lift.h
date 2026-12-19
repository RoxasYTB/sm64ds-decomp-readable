#ifndef DAOBJKM1_UKISHIMA_C_H
#define DAOBJKM1_UKISHIMA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjKm1_Ukishima_c : dBgActor_c {
    u8 mTurnTimer;

    virtual ~daObjKm1_Ukishima_c() {}

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
};

typedef char daObjKm1_Ukishima_c_size_must_be_0x320[sizeof(daObjKm1_Ukishima_c) == 0x320 ? 1 : -1];

#endif
