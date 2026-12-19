#ifndef DAWBM_C_H
#define DAWBM_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dCcAc_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct daWbm_c : dEnemyBase_c {
    dCcAc_c                      mdCcAc_c;
    dBgCh_Actr                   mWithMeshClsn;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c                  mShadowModel;
    Matrix4x3                    mShadowMat;

    Vector3 mSpawnPos;
    s16                          mUnusedValue;
    u8                           mBounceCount;
    u8                           pad_3b7[0x1];

    s32                          mSquashSpeed;
    s32                          mSquashScale;
    s32                          mBouncePhase;
    s32                          mState;
    s32                          mVariant;

    virtual ~daWbm_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void Land();
    void Burst();
    void UpdateModelAndShadow();
    int CheckBurstHit();

    void StateDrop();
    void StateFall();
    void StateBounce();
};

typedef char daWbm_c_size_must_be_0x3cc[sizeof(daWbm_c) == 0x3cc ? 1 : -1];

#endif
