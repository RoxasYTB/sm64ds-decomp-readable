#ifndef DATGZ_C_H
#define DATGZ_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daTgz_c : dActor_c {
    typedef int (daTgz_c::*StateFunc)();
    struct State {
        StateFunc enter;
        StateFunc update;
    };

    dExtSimpleModel_c mModel;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;

    Matrix4x3 mShadowMatrix;

    State *mStateDesc;

    daPly_c *mChasePlayer;

    s32 mState;
    s32 mWaterY;
    u32 mRippleId;
    u8 mInWater;
    u8 pad_3e5;
    s16 mTurnTarget;
    u8 mActionTimer;

    u8 mDespawnTimer;
    u8 pad_3ea[2];

    virtual ~daTgz_c();

    virtual int   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int St_KnockedAway_Main();
    int St_KnockedAway_Init();
    int St_Spit_Main();
    int St_Spit_Init();
    int St_YoshiMouth_Main();
    int St_YoshiMouth_Init();
    int St_Knockback_Main();
    int St_Knockback_Init();
    int St_Walk_Main();
    void St_Walk_Init();
    int St_Spin_Main();
    int St_Spin_Init();
    int GetHeightAboveWater();
    int IsUnderwater();
    void UpdateGroundCollision(dBgCh_Actr *clsn);
    void HandlePlayerCollision();
    void HandlePlayerCollisionSpinning();
    void UpdateTumbleMatrix();
    void UpdateModelMatrix();
    void UpdateMatrixAndShadow();
    void CallStateUpdate();
    void CallStateEnter();
    void SetState(int i);
};

typedef char daTgz_c_size_must_be_0x3ec[sizeof(daTgz_c) == 0x3ec ? 1 : -1];

#endif
