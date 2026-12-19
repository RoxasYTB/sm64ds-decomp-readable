#ifndef DAFPKNBALL_C_H
#define DAFPKNBALL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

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
