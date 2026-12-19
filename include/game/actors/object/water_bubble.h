#ifndef DAOBJABUKU_C_H
#define DAOBJABUKU_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjAbuku_c : dActor_c {
    dCcAc_c mdCcAc_c;

    s32 mDriftSpeed;
    s16 mSwayAngle;
    s16 mLifeTimer;
    s32 mParticle;

    void Pop();
    int IsNearWaterSurface();

    virtual s32 InitResources();
    virtual s32 Behavior();

    virtual ~daObjAbuku_c() {}
};

typedef char daObjAbuku_c_size_must_be_0x114[sizeof(daObjAbuku_c) == 0x114 ? 1 : -1];

#endif
