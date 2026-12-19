#ifndef DAHOLHEI_C_H
#define DAHOLHEI_C_H

#include "types.h"
#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct HolheiState;

struct daHolhei_c : dEnemyBase_c {
    dCcAc_c     mdCc_c;
    dBgCh_Actr  mMeshClsn;
    dExtAnmModel_c mModel;

    HolheiState *mState;
    dExtShadowModel_c mShadowModel;

    Matrix4x3   mShadowMtx;
    Vector3 mHomePos;
    Vector3 mChasePos;

    s32         mPrevPosX;
    s32         mPrevPosY;
    s32         mPrevPosZ;
    u8          mEdgeStop;
    u8          mGrabAnim;
    u16         mTurnWait;

    u16         mChaseCooldown;
    u8          pad_3ea[2];
    u32         mMoveSound;
    s32         mChargeStep;
    s16         mTargetAngY;
    u8          pad_3f6[2];

    daPly_c *mHeld;

    Matrix4x3   mHoldMtx;

    Vector3 mCarryOffs;

    virtual ~daHolhei_c() {}

    virtual s32 OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int St_Throw_Main();
    int St_Throw_Init();
    int St_LiftLoop_Main();
    int St_LiftLoop_Init();
    int St_Lift_Main();
    int St_Lift_Init();
    int St_Thrown_Main();
    int St_Thrown_Init();
    int St_Grabbed_Main();
    int St_Grabbed_Init();
    int St_Charge_Main();
    int St_Charge_Init();
    int St_SlopeTurn_Main();
    int St_SlopeTurn_Init();
    int St_WallTurn_Main();
    int St_WallTurn_Init();
    int St_Walk_Main();
    int St_Walk_Init();
    int St_TurnHome_Main();
    int St_TurnHome_Init();
    int ChangeState(HolheiState *);
    void UpdateHeldShadow();
    void UpdateShadow();
    void HandleCylinderHit();
    int ClassifyObstruction();
    void BuildHoldMatrix();
    void HomeCarryOffset();
};

typedef char daHolhei_c_size_must_be_0x438[sizeof(daHolhei_c) == 0x438 ? 1 : -1];

#endif
