#ifndef DAOBJFL_UKIKI_C_H
#define DAOBJFL_UKIKI_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjFl_UkiKi_c : dBgActor_c {
    u8 pad_31e[0x2];

    s32 mOriginalPosY;

    s16 mPhaseAngle;

    virtual ~daObjFl_UkiKi_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char daObjFl_UkiKi_c_size_must_be_0x328[sizeof(daObjFl_UkiKi_c) == 0x328 ? 1 : -1];

#endif

#endif
