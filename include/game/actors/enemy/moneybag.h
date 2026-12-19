#ifndef DAGMCH_C_H
#define DAGMCH_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daGmch_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;

    Matrix4x3 mMatrix;

    Vector3 mSpawnPos;

    void *mStatePmfPair;

    s32 mStateIndex;

    s32 mNextState;
    u8  pad_3e8[0x4];

    s16 mSpinAngleY;

    s16 mTargetAngleY;

    u8  mState;

    u8  mPhase;

    u8  mTimer;
    u8  pad_3f3[0x1];

    virtual ~daGmch_c();

    virtual int   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int   OnAimedAtWithEgg();

    int  EnterState0();
    int  UpdateState0();
    void EnterState1();
    int  UpdateState1();
    int  EnterState2();
    int  UpdateState2();
    int  EnterState3();
    int  UpdateState3();
    int  EnterState4();
    int  UpdateState4();
    int  EnterState5();
    int  UpdateState5();
    int  EnterState6();
    int  UpdateState6();
    int  EnterState7();
    int  UpdateState7();
    int  EnterState8();
    int  UpdateState8();

    void SetState(int n);
    void CallStateEnter();
    void CallStateUpdate();

    void ChooseNextState();
    void SpawnCoinsAndDie();
    void CheckPlayerContact();

    void ApplySlopeToVertSpeed(dBgCh_Actr *clsn);
    void UpdateDrawMatrices();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();
};

typedef char daGmch_c_size_must_be_0x3f4[sizeof(daGmch_c) == 0x3f4 ? 1 : -1];

#endif
