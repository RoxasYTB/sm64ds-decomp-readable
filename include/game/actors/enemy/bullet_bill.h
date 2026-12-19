#ifndef DAKLR_C_H
#define DAKLR_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daKlr_c : dEnemyBase_c {
    dCcAcPos_c mCylClsn;
    dBgCh_Actr mWallClsn;
    dExtSimpleModel_c mModel;
    dExtSimpleModel_c mModel2;
    dExtShadowModel_c mShadow;
    s32 mState;
    u32 mSmokeTrailID;

    dActor_c *mLauncher;

    virtual ~daKlr_c() {}

    virtual int OnAimedAtWithEgg();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void StateFly();
    void StateShotDown();

    void UpdateModelAndShadow();
};

typedef char daKlr_c_size_must_be_0x3e0[sizeof(daKlr_c) == 0x3e0 ? 1 : -1];

#endif
