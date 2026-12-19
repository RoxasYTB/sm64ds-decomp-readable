#ifndef DAMIP_C_H
#define DAMIP_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daMip_c : dEnemyBase_c {
    dCcAc_c           mdCcAc_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel;

    s32                          mState;
    dExtShadowModel_c                  mShadowModel1;
    Matrix4x3 mShadowMtx;
    dExtShadowModel_c                  mShadowModel2;
    Matrix4x3 mMirrorMtx;
    u8 pad_418[4];

    s32                          mActionStep;
    s32                          mColorVariant;
    s16                          mTargetAngY;

    u8 mCatchState;

    u8                           mTalkState;

    u8                           mIsDisabled;

    u8                           mIsGlowing;

    u8                           mEatenTimer;
    u8  pad_42b[0x1];
    Vector3 mIdlePos;
    s32                          mPathId;
    s32                          mRabbitId;
    s32                          mCharacterId;
    s32                          mNumPathNodes;
    s32                          mPathNodeIndex;
    s32                          mPathDir;
    u8  pad_450[0xc];
    daPly_c *mTalkingPlayer;
    daPly_c *mSaveTalkPlayer;
    s32                          mFloorY;

    s32                          mMaterialColor;
    s32                          mDustParticle;

    s32                          mGlowParticle;

    virtual ~daMip_c();

    virtual s32   OnYoshiTryEat();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int  TestWaterBelow();
    void UpdateGrab();
    int  SetState(void *record);
    void UpdateMatrixAndShadow();
    void UpdateCarriedMatrix();
    void UpdateMirrorShadow();
    void RenderMirrorImage();

    int  StateStartleInit();
    int  StateStartleMain();
    int  StateFleeInit();
    int  StateFleeMain();
    int  StateSaveTalkInit();
    int  StateSaveTalkMain();
    int  StateRestInit();
    int  StateRestMain();
    int  StateCaughtInit();
    int  StateCaughtMain();
    int  StateReleasedInit();
    int  StateReleasedMain();
    int  StateIdleInit();
    int  StateIdleMain();
    int  StateTalkInit();
    int  StateTalkMain();
};

typedef char daMip_c_size_must_be_0x474[sizeof(daMip_c) == 0x474 ? 1 : -1];

#endif
