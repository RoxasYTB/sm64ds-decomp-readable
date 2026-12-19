#ifndef DAPROPELLER_HEYHO_FIRE_C_H
#define DAPROPELLER_HEYHO_FIRE_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daPropeller_Heyho_Fire_c : dEnemyBase_c {
    struct State {
        int (daPropeller_Heyho_Fire_c::*mInit)();
        int (daPropeller_Heyho_Fire_c::*mMain)();
    };

    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtSimpleModel_c mModel;
    State *mCurrentState;
    s32 mDeflected;
    s32 mFireVariant;

    virtual ~daPropeller_Heyho_Fire_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();
    void CheckPlayerHit();
    int State0();
    int InitState0();
    int SetState(State *);
    void UpdateModelMatrix();
};

typedef char
    daPropeller_Heyho_Fire_c_size_must_be_0x35c[sizeof(daPropeller_Heyho_Fire_c) == 0x35c ? 1 : -1];

#endif
