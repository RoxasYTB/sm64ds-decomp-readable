#ifndef DAFEATHER_C_H
#define DAFEATHER_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daFeather_c : dActor_c {
    dExtSimpleModel_c mModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMtx;
    u8 pad_36c[0xc];

    s32 mDriftSpeed;
    s16 mSwayAngle;
    u8 pad_37e[0x2];

    u32 mParticle;

    u8 mLifeTimer;

    virtual ~daFeather_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelAndShadow();
};

typedef char daFeather_c_size_must_be_0x388[sizeof(daFeather_c) == 0x388 ? 1 : -1];

#endif
