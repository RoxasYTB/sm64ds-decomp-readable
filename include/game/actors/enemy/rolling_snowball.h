#ifndef DASNOWBALL_C_H
#define DASNOWBALL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daSnowball_c;

typedef int (daSnowball_c::*daSnowball_StateFn)();
struct daSnowball_StateRec {
    daSnowball_StateFn enter;
    daSnowball_StateFn update;
};

struct daSnowball_c : dEnemyBase_c {
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    daSnowball_StateRec *mStateRec;

    Vector3 mSpawnPos;

    s32 mReachedSpawnY;

    virtual ~daSnowball_c();

    int Behavior();
    int InitResources();
    int Render();
    int CleanupResources();
    void OnPendingDestroy();

    void HandleContact();
    int State0();
    int InitState0();
    int SetState(daSnowball_StateRec *);
    void UpdateModelMatrix();
};

typedef char daSnowball_c_size_must_be_0x38c[sizeof(daSnowball_c) == 0x38c ? 1 : -1];

#endif
