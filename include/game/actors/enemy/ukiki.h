#ifndef DAMKY_C_H
#define DAMKY_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/path/path_cursor.h"

struct daMky_c : dActor_c {
    typedef int (daMky_c::*StateFunction)();
    struct StateFunctions {
        StateFunction enter;
        StateFunction update;
    };

    dExtAnmModel_c mAnmModel;

    dExtShadowModel_c mShadowModel;

    dCcAc_c mdCcAc_c;

    dBgCh_Actr mWithMeshClsn;

    Matrix4x3 mCapMtx;
    Vector3 mPerchPos;

    Vector3 mSpawnPos;

    PathPtr mPathPtr;
    s32 mPathNode;
    StateFunctions *mStateDesc;
    daPly_c *mPlayer;

    s32 mCapUniqueID;
    u32 mCapPlayerNo;
    s32 mState;
    s32 mPrevState;
    s32 mCagePushProgress;
    u8  pad_3c0[6];
    u8  mActionTimer;
    u8 mSubState;
    u8  mHasSpawnedCap;
    u8 mPlayerWasOwnCharacter;
    u8  mAnimIdx;
    u8 mResetTimer;

    s32  EnterState0();
    s32  EnterState1();
    s32  EnterState2();
    s32  EnterState3();
    s32  EnterState4();
    s32  EnterState5();
    s32  EnterState6();
    s32  EnterState7();
    s32  EnterState8();
    s32  EnterState9();
    s32  EnterState10();

    void ReturnToPerch();
    void PlayRunFootstepSound();
    void PlayIdleSounds();
    int CycleIdleAnimation();
    int FollowPath();
    int HandleContact();
    int UpdateSafePos();
    int RevertOffLedge();
    void UpdateFloorAndWalls(dBgCh_Actr *w);
    void UpdateModelAndCap();

    int St_Flee_Main();
    int St_Wait_Main();
    int St_PushCage_Main();
    int St_LeaveMouth_Main();
    int St_StarEaten_Main();
    int St_ThiefEaten_Main();
    int St_StarGrabbed_Main();
    int St_ThiefGrabbed_Main();
    int St_Jump_Main();
    int St_KeepAway_Main();
    int St_Follow_Main();
    void CallStateUpdate();
    void CallStateEnter();
    void ChangeState(int idx);

    virtual ~daMky_c();

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual s32  OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
};

typedef char
    daMky_c_StateFunctions_size_must_be_0x10[sizeof(daMky_c::StateFunctions) == 0x10 ? 1 : -1];
typedef char daMky_c_size_must_be_0x3cc[sizeof(daMky_c) == 0x3cc ? 1 : -1];

#endif
