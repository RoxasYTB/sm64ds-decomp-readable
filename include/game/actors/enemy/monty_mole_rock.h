#ifndef DACHORO_ROCK_C_H
#define DACHORO_ROCK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

enum {
    daChoro_Rock_ACTOR_ID = 0x137
};

struct daChoro_Rock_c : dEnemyBase_c {
    dExtSimpleModel_c mModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    u8 mIsSmall;

    virtual ~daChoro_Rock_c();

    virtual s32 Behavior();
    virtual s32 CleanupResources();
    virtual s32 InitResources();
    virtual s32 Render();

    void UpdateModelMatrix();
};

typedef char daChoro_Rock_c_size_must_be_0x354[sizeof(daChoro_Rock_c) == 0x354 ? 1 : -1];

#endif
