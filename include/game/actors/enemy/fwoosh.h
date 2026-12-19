#ifndef DAHYUHYU_C_H
#define DAHYUHYU_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daHyuhyu_c;

struct daHyuhyu_c_State {
    int (daHyuhyu_c::*enter)();
    int (daHyuhyu_c::*execute)();
};

struct daHyuhyu_c : dEnemyBase_c {
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    daHyuhyu_c_State *mState;
    u32 mGustParticle;
    u32 mGustParticle2;
    u8 pad_370[0x4];
    s32 mVariant;

    virtual ~daHyuhyu_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();
    virtual int OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int OnAimedAtWithEgg();

    void HandleCylinderHit();
    int StateGustFlyMain();
    int StateGustFlyInit();
    int StateBlowMain();
    int StateBlowInit();
    int StateWaitMain();
    int StateWaitInit();
    int SetState(daHyuhyu_c_State *state);
    void UpdateModelTransform();
};

typedef char daHyuhyu_c_size_must_be_0x378[sizeof(daHyuhyu_c) == 0x378 ? 1 : -1];

#endif

#endif
