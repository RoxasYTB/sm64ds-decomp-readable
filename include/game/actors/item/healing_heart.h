#ifndef DAOBJHEART_C_H
#define DAOBJHEART_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

struct daObjHeart_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    dCcAc_c mdCcAc_c;

    s32 mAnimSpeed;
    u8 mHealTimer;
    u8 mWasTouched;

    virtual ~daObjHeart_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelMatrix();
};

typedef char daObjHeart_c_size_must_be_0x174[sizeof(daObjHeart_c) == 0x174 ? 1 : -1];

#endif
