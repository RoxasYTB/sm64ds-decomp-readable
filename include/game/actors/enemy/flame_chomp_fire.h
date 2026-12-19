#ifndef DAKPFR_C_H
#define DAKPFR_C_H

#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"

struct daKpFr_c;
typedef int (daKpFr_c::*daKpFrStateMethod)();

struct daKpFrState {
    daKpFrStateMethod init;
    daKpFrStateMethod behavior;
};

typedef char daKpFrState_size_must_be_0x10[
    sizeof(daKpFrState) == 0x10 ? 1 : -1];

struct daKpFr_c : dActor_c {
    dExtShadowModel_c        mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr       mWithMeshClsn;

    Matrix4x3          mMatrix;
    daKpFrState       *mStateMethods;
    s32                mStateResult;

    u32                mParticle1;
    u32                mParticle2;
    u8                 mStateTimer;
    u8                 pad_32d[0x3];

    virtual ~daKpFr_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual int  OnYoshiTryEat();

    void UndoLedgeStep();
    void PutOut();
    void BurnTouchedPlayer();
    void FollowGround(dBgCh_Actr *clsn);
    void UpdateShadow();
    int Eaten();
    int InitEaten();
    int Chase();
    int InitChase();
    void CallStateBehavior();
    void CallStateInit();
    void SetState(int idx);
};

typedef char daKpFr_c_size_must_be_0x330[
    sizeof(daKpFr_c) == 0x330 ? 1 : -1];

#endif
