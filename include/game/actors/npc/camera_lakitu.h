#ifndef DAC_JUGEM_C_H
#define DAC_JUGEM_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"

struct daC_Jugem_c : dEnemyBase_c {
    typedef int (daC_Jugem_c::*StateFn)();

    dExtAnmModel_c mAnmModel1;
    dExtAnmModel_c mAnmModel2;
    dExtAnmTexPat_c mTextureSequence;
    StateFn                     *mState;
    dExtShadowModel_c            mShadowModel1;
    dExtShadowModel_c            mShadowModel2;
    Matrix4x3 mShadowMat1;
    Matrix4x3 mShadowMat2;
    daPly_c *mTalkPlayer;
    Vector3 mTarget;
    Vector3 mCamLook;
    Vector3 mCamPos;
    s32                          mTimer;
    s32                          mAuxCounter;
    s32                          mVariant;
    s16                          mSavedAngleY;
    u8                           pad_2d6[0x2];
    s32                          mTalkStep;
    u8                           mHidden;
    u8                           pad_2dd[0x3];
    s32                          mUnusedApproachWord;
    u32                          mSfxHandle;

    virtual ~daC_Jugem_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int SetState(StateFn *record);

    int StateHoverInit();
    int StateHoverMain();
    int StateIntroInit();
    int StateIntroMain();
    int StateHiddenInit();
    int StateHiddenMain();
    int StateFlyToPlayerInit();
    int StateFlyToPlayerMain();
    int StateTalkInit();
    int StateTalkMain();
    int StateLeaveInit();
    int StateLeaveMain();
    int StateArriveInit();
    int StateArriveMain();
    int StateTurnInit();
    int StateTurnMain();
    int StateGuideInit();
    int StateGuideMain();
    int StateBobInit();
    int StateBobMain();
    int StateApproachInit();
    int StateApproachMain();

    void UpdateShadow();
    void UpdateShadowPlayer();
};

typedef char daC_Jugem_c_size_must_be_0x2e8[sizeof(daC_Jugem_c) == 0x2e8 ? 1 : -1];

#endif
