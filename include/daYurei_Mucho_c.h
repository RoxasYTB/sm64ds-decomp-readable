#ifndef DAYUREI_MUCHO_C_H
#define DAYUREI_MUCHO_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct daYurei_Mucho_c : dEnemyBase_c {
    struct State {
        int (daYurei_Mucho_c::*mEnter)();
        int (daYurei_Mucho_c::*mMain)();
    };

    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;
    State *mCurrentState;

    Vector3 mShotPos;

    Vector3 mHomePos;

    s32 mBobAngle;
    s32 mShotCount;
    s16 mTargetAngle;
    u8  pad_3e2[2];

    virtual ~daYurei_Mucho_c() {}

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void UpdateModelTransform();
    int ChangeState(State *s);
    int EnterIdle();
    int UpdateIdle();
    int EnterChase();
    int UpdateChase();
    short EnterShoot();
    int UpdateShoot();
    int EnterBumped();
    int UpdateBumped();
    void HandleCollision();
    void KillWithCoins();
};

typedef char daYurei_Mucho_c_size_must_be_0x3e4[sizeof(daYurei_Mucho_c) == 0x3e4 ? 1 : -1];

#endif
