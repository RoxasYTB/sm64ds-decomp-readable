#ifndef DAOBJCLOCK_C_H
#define DAOBJCLOCK_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

#ifdef __cplusplus

struct daObjClock_c : dActor_c {
    dExtSimpleModel_c mModel;
    u8 mHandIndex;
    u8 pad_125[0x3];

    virtual ~daObjClock_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelTransform();
};

typedef char daObjClock_c_size_must_be_0x128[sizeof(daObjClock_c) == 0x128 ? 1 : -1];

#endif

#endif
