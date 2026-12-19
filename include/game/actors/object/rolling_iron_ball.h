#ifndef DAIBL_C_H
#define DAIBL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum daIbl_Kind {
    daIbl_KIND_SPAWNER      = 0,
    daIbl_KIND_FREE_ROLL    = 1,
    daIbl_KIND_PATH_SLOPE   = 2,
    daIbl_KIND_ROLL_OFF     = 3,
    daIbl_KIND_PATH_RAMP    = 4
};

struct daIbl_c : dEnemyBase_c {
    dBgCh_Actr                 mWithMeshClsn;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c                  mShadowModel;

    Matrix4x3 mShadowMtx;
    dCcAc_c           mdCcAc_c;

    daIbl_c                     *mDispenser;

    Vector3                      mDrawScale;
    u8  pad_3b8[0x2];

    s16                          mHeadingToNode;
    u8  pad_3bc[0x4];

    s32                          mMinSpawnDist;
    s32                          mMaxSpawnDist;

    s32                          mKillY;

    s32                          mRollSoundHandle;

    u8                           mVariant;

    u8                           mHitWall;

    u8                           mLiveBalls;
    u8  pad_3d3[0x1];
    s32                          mNumPathNodes;
    s32                          mPathNodeIndex;

    Vector3 mPrevNodePos;

    Vector3 mNextNodePos;
    PathPtr                      mPathPtr;

    virtual ~daIbl_c();

    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void CheckContact();
    void UpdateWallAndFloor();
    void UpdateModelMatrix();
    int AdvancePath();
    void PathBehavior();
    void RollOffBehavior();
    void FreeRollBehavior();
    void SpawnerBehavior();

    u32 GetParam1() const;
};

typedef char daIbl_c_size_must_be_0x3fc[sizeof(daIbl_c) == 0x3fc ? 1 : -1];

#endif
