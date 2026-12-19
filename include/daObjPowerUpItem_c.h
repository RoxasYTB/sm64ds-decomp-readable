#ifndef DAOBJPOWERUPITEM_C_H
#define DAOBJPOWERUPITEM_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAc_c.h"
#include "dBgCh_Actr.h"

struct daObjPowerUpItem_c : dActor_c {
    dExtSimpleModel_c mCloseModel;

    dExtSimpleModel_c mOpenModel;

    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;

    dCcAc_c mdCcAc_c;

    dBgCh_Actr mWithMeshClsn;

    s32 mGroundY;

    s32 mState;

    u32 mEffectHandle;

    u16 mWobbleAngle;

    u8  mLifeTimer;
    u8  mWobbleTimer;

    virtual ~daObjPowerUpItem_c();

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual s32  OnYoshiTryEat();

    void BeginLaunched();
    void StateLaunched();
    void BeginOpening();
    void StateOpening();
    void BeginResting();
    void StateResting();
    void SetState(int i);
    void UpdateState();

    void CheckPickup();
    void DropShadow();
    void UpdateMatrices();
};

typedef char daObjPowerUpItem_c_size_must_be_0x3cc[sizeof(daObjPowerUpItem_c) == 0x3cc ? 1 : -1];

#endif
