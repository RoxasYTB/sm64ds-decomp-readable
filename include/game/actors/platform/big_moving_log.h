#ifndef DAOBJEMMLOG_C_H
#define DAOBJEMMLOG_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjEmmLog_c : dBgActor_c {
    s16 mBobPhase;
    s32 mBasePosY;
    s32 mBobAmplitude;

    virtual ~daObjEmmLog_c() {}

    s32 InitResources();
    s32 CleanupResources();
    s32 Behavior();
    s32 Render();
};

typedef char daObjEmmLog_c_size_must_be_0x328[sizeof(daObjEmmLog_c) == 0x328 ? 1 : -1];

#endif
