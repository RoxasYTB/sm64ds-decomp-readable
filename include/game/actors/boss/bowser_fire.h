#ifndef DAKPAFIRE_C_H
#define DAKPAFIRE_C_H
#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"

struct daKpaFire_c : dEnemyBase_c {
    dBgCh_Actr mWithMeshClsn;
    s32 mKpaUniqueID;
    dCcAc_c mdCcAc_c;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;
    s32 mVariant;
    s32 mFireScale;
    s32 mGroundY;
    s32 mShadowRadiusMul;
    s32 mLanded;
    s32 mTickCount;
    u16 mFrameCount;
    u16 mPhaseOffset;
    u8  mSubVariant;
    u8  mDropsShadow;
    u8  pad_37a[0x2];
    s32 mParticleHandle;
    s32 mParticleHandle2;
    s32 mSoundHandle;
    s32 mSoundID;

    virtual ~daKpaFire_c();

    int InitResources();
    int CleanupResources();
    int Render();
    int Behavior();

    void UpdateShadow();
    void UpdateRideMouth();
    void EndBurnOut();
    int FrameCountExceeds(unsigned int n);
    void BurnPlayer();
    void InitFall();
    void InitTossUp();
    void ApplySideWobble();
    void UpdateFallAndBurn();
    void InitSpray();
    void UpdateSpray();
    void InitFlight();
    void UpdateFlight();
    void InitGrow();
    void UpdateGrowAndSplit();
    void InitBounce();
    void UpdateBounce();
    void UpdateScatter();
    void InitNoCylinder();
    void KeepParticlePair(u32 kind, int resize, int yOffset);
};

typedef char daKpaFire_c_size_must_be_0x38c[sizeof(daKpaFire_c) == 0x38c ? 1 : -1];

#endif
