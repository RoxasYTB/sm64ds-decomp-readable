#ifndef DAPROPELLER_HEYHO_C_H
#define DAPROPELLER_HEYHO_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daPropeller_Heyho_c : dEnemyBase_c {
    struct State {
        int  (daPropeller_Heyho_c::*mInit)();
        void (daPropeller_Heyho_c::*mMain)();
    };

    dCcAc_c           mdCcAc_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c                  mShadowModel;

    Matrix4x3 mShadowMatrix;
    State                       *mCurrentState;

    union {
        struct {
            s32 mHomePosX, mHomePosY, mHomePosZ;
        };
        Vector3 mHomePos;
    };

    u16                          mCooldown;
    u8  pad_3ce[0x2];

    u32                          mParticle0;
    u32                          mParticle1;

    s32                          mStateStep;

    s32                          mHitDuringAttack;

    s32                          mCanSpitFire;
    u8  pad_3e4[0x2];

    s16                          mTargetAngY;

    virtual ~daPropeller_Heyho_c() {}

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int St_Fire_Main();
    int St_Settle_Main();
    int St_Dive_Main();
    void UpdateModelAndShadow();
    int St_Wander_Init();
    int St_Wander_Main();
    int St_Chase_Init();
    int St_Chase_Main();
    int St_Dive_Init();
    int St_Settle_Init();
    int St_Fire_Init();
    short St_Knocked_Init();
    int St_Knocked_Main();
    void HandleContact();
    void DefeatIntoCoins();
};

typedef char daPropeller_Heyho_c_State_size_must_be_0x10[
    sizeof(daPropeller_Heyho_c::State) == 0x10 ? 1 : -1];
typedef char daPropeller_Heyho_c_size_must_be_0x3e8[
    sizeof(daPropeller_Heyho_c) == 0x3e8 ? 1 : -1];

#endif
