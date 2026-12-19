#ifndef DAOBJWAKAME_C_H
#define DAOBJWAKAME_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

struct daObjWakame_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelTransform();

    virtual ~daObjWakame_c() {}
};

typedef char daObjWakame_c_size_must_be_0x138[sizeof(daObjWakame_c) == 0x138 ? 1 : -1];

#endif
