#ifndef DAHUWA_C_H
#define DAHUWA_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct daHuwa_c : dEnemyBase_c {
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;

    Vector3 mHomePos;
    s16 mTargetAngY;
    u8 mState;
    u8 pad_39b[0x1];

    virtual ~daHuwa_c();

    virtual s32 OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32 OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void KillWithCoins();
    void HandleCylinderHit();
    void UpdateModelTransform();
};

typedef char daHuwa_c_size_must_be_0x39c[sizeof(daHuwa_c) == 0x39c ? 1 : -1];

#endif
