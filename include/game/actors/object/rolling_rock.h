#ifndef DAGROCK_C_H
#define DAGROCK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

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
