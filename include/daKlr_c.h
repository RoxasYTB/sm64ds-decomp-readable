#ifndef DAKLR_C_H
#define DAKLR_C_H

#include "types.h"
#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"
#include "dCcAcPos_c.h"

struct daKlr_c : dEnemyBase_c {
    dCcAcPos_c mCylClsn;
    dBgCh_Actr mWallClsn;
    dExtSimpleModel_c mModel;
    dExtSimpleModel_c mModel2;
    dExtShadowModel_c mShadow;
    s32 mState;
    u32 mSmokeTrailID;

    dActor_c *mLauncher;

    virtual ~daKlr_c() {}

    virtual int OnAimedAtWithEgg();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void StateFly();
    void StateShotDown();

    void UpdateModelAndShadow();
};

typedef char daKlr_c_size_must_be_0x3e0[sizeof(daKlr_c) == 0x3e0 ? 1 : -1];

#endif
