#ifndef DAFPKNBALL_C_H
#define DAFPKNBALL_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dBgCh_Actr.h"

struct daFPknBall_c : dEnemyBase_c {
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;
    struct daPly_c *mTargetPlayer;
    s32 mTargetSpeed;
    s32 mDistanceFlown;
    s32 mMaxDistance;
    s16 mTargetAngleY;
    u16 mUnusedAngle;
    u8 pad_36c[0x1];
    u8 mVariant;
    u8 mMirrored;
    u8 pad_36f[0x1];
    u32 mTrailEffect;
    void *mSparkEffect;

    virtual ~daFPknBall_c();

    virtual s32 OnYoshiTryEat();

    int Behavior();
    int InitResources();
    int Render();

    void TryDropCoin();
    void TryDropItem();
    void UpdateVisuals();
};

typedef char daFPknBall_c_size_must_be_0x378[sizeof(daFPknBall_c) == 0x378 ? 1 : -1];

#endif
