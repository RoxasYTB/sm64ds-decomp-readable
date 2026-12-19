#ifndef DAEYKN_C_H
#define DAEYKN_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_texture_pattern.h"

struct daEykn_c : dActor_c {
#ifdef __cplusplus
    struct State;
#endif

    dExtAnmModel_c mAnmModel;

    dExtAnmTexPat_c mTextureSequence;

    dExtShadowModel_c mShadowModel;

    dCcAcPos_c mdCcAcPos_c;
    Matrix4x3 mShadowMat;
    const State *mState;
    s32 mStateID;
    daPly_c *mTarget;

    s32 mScale;
    s32 mCircleAngle;
    s32 mDeathSpinAngle;
    s32 mWobbleAmp;
    s32 mShadowHeight;
    u32 mParticleID0;
    u32 mParticleID1;
    s16 mTurnRefAngleY;
    s16 mDeathSpinSpeed;
    u16 mWobblePhase;
    u8  mUnusedTimer;
    u8  mShotTimer;
    u8  mSubState;
    u8  mSubTimer;
    u8  mCircleTimer;
    s8  mStarTrackID;
#ifdef __cplusplus
    virtual ~daEykn_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    int  UpdateCircling();
    int  UpdateEyeAnim();
    void ResetEyeAnim();
    int  StartEyeAnim();
    void LookForPlayer();
    void CheckAttacks();
    void UpdateModelTransform();
    int  St_Die_Main();
    int  St_Die_Init();
    int  St_Attack_Main();
    int  St_Attack_Init();
    int  St_Wait_Main();
    int  St_Wait_Init();
    void RunState();
    void RunStateInit();
    void SetState(int state);

    typedef int (daEykn_c::*StateFunc)();
    struct State {
        StateFunc init;
        StateFunc exec;
    };
#endif
};

typedef char daEykn_c_size_must_be_0x218[sizeof(struct daEykn_c) == 0x218 ? 1 : -1];

#endif
