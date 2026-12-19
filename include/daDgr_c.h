#ifndef DADGR_C_H
#define DADGR_C_H

#include "types.h"
#include "dBgW_KcMbg.h"
#include "dExtSimpleModel_c.h"

#ifdef __cplusplus

#include "dBgActor_c.h"

struct daDgr_c : dBgActor_c {
    s32 mBasePosY;
    s16 mAngleXSpeed;
    u16 mPhaseTimer;
    s8 mRollStage;
    u8 mRollDir;
    u8 pad_32a[0x2];
    u32 mDustParticle1;
    u32 mDustParticle2;

    virtual ~daDgr_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    int EnableClsnNearEgg();
    void UpdateClsnMatrix();
    void UpdateModelMatrix();
};

typedef char daDgr_c_size_must_be_0x334[sizeof(daDgr_c) == 0x334 ? 1 : -1];

#endif

#endif
