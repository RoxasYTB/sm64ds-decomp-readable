#ifndef DAGROCK_C_H
#define DAGROCK_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dBgCh_Actr.h"

struct daGrock_c : dEnemyBase_c {
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMtx;
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;

    u32 mSpawnerID;

    s32 mRollSoundID;
    u8 pad_3bc[0x2];
    u8 mType;

    u8 mSpawnCount;

    s8 mTrackStarID;

    u8 mStarID;

    u8 mStarRockOut;
    u8 pad_3c3[0x1];

    s32 mDustParticleID;

    virtual ~daGrock_c();

    virtual s32 OnAimedAtWithEgg();

    int Behavior();
    int InitResources();
    int Render();
    int CleanupResources();

    void SpawnStar();
    void UpdateModelTransform();
    void HandleCylinderHit();
    void HandleMeshCollision();
    void ApplyGravityAndMove();
};

typedef char daGrock_c_size_must_be_0x3c8[sizeof(daGrock_c) == 0x3c8 ? 1 : -1];

#endif
