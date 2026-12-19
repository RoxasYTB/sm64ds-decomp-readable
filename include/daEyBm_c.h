#ifndef DAEYBM_C_H
#define DAEYBM_C_H

#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"
#include "dActor_c.h"
#include "math/Matrix.h"

struct daEyBm_c : dActor_c {
    dExtShadowModel_c mShadowModel;
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    Matrix4x3 mMatrix;

    u32 mParticle1;
    u32 mParticle2;
    u16 mLifeTimer;
    u8 pad_332[0x2];

    virtual ~daEyBm_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
    virtual int OnYoshiTryEat();

private:

    void SpawnDestroyEffect();
    void UpdateCollision(dBgCh_Actr &collision);
    void HurtPlayer();
    void UpdateShadow();
};

typedef char daEyBm_c_size_must_be_0x334[sizeof(daEyBm_c) == 0x334 ? 1 : -1];

#endif
