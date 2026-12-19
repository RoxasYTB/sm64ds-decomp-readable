#ifndef DASPD_C_H
#define DASPD_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daSpd_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    Matrix4x3 mShadowMtx;
    void *mStateRow;
    Vector3 mHome;
    Vector3 mAnchor;
    s32 mState;
    s32 mLeapDist;
    s16 mLeapAngle;
    s16 mHomeAngleY;
    u16 mTimer;
    u8  mCoinCount;
    u8  pad_3ab[0x1];

    virtual ~daSpd_c() {}

    virtual int   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void SetState(int idx);
    void CallStateEnter();
    void RunState();
    int St_Wait_Init();
    int St_Wait_Main();
    int St_Drop_Init();
    int St_Drop_Main();
    int St_Walk_Init();
    int St_Walk_Main();
    int St_Leap_Init();
    int St_Leap_Main();
    int St_Recoil_Init();
    int St_Recoil_Main();
    int St_Return_Init();
    int St_Return_Main();
    int St_Eaten_Init();
    int St_Eaten_Main();
    int St_Spit_Init();
    int St_Spit_Main();
    int St_KnockedAway_Init();
    int St_KnockedAway_Main();
    void UpdateModelAndShadow();
    void KillWithCoins();
    void CheckInteractions();
    void UpdateClsnStopAtLedge(dBgCh_Actr *w);
    void TryLeapAtPlayer();
};

typedef char Scuttlebug_size_must_be_0x3ac[sizeof(daSpd_c) == 0x3ac ? 1 : -1];

#endif
