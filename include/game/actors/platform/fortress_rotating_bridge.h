#ifndef DAOBJBK_ROTEBAR_C_H
#define DAOBJBK_ROTEBAR_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjBk_Rotebar_c : dBgActor_c {
    u8 mPauseTimer;
    s32 mTurnSound;

    virtual ~daObjBk_Rotebar_c() {}

    s32 InitResources();
    s32 Behavior();
    s32 Render();
    s32 CleanupResources();
};

typedef char daObjBk_Rotebar_c_size_must_be_0x324[sizeof(daObjBk_Rotebar_c) == 0x324 ? 1 : -1];

#endif
