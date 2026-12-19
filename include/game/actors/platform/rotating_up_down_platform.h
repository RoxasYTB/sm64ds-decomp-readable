#ifndef DAOBJROTATEUPDOWNLIFT_C_H
#define DAOBJROTATEUPDOWNLIFT_C_H
#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct VariantWords {
    s32 v[3];
};

struct daObjRotateUpdownLift_c : dBgActor_c {
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;
    s32 mSoundHandle;
    s32 mGroundY;
    s16 mSpawnAngleX;
    s16 mSpawnAngleY;
    s16 mSpawnAngleZ;
    u8  pad_386[0x2];
    Vector3 mBasePos;
    u8  mWaypointIndex;
    u8  mVariant;
    u8  pad_396[0x2];

    daObjRotateUpdownLift_c *mPlatform0;
    daObjRotateUpdownLift_c *mPlatform1;
    u8  mIsDead;
    u8  pad_3a1[0x1];
    s16 mPitchBase;
    s16 mPitchStep;
    u8  pad_3a6[0x2];

    virtual ~daObjRotateUpdownLift_c();

    virtual void Kill();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void ResetToHome();
    void UpdateShadowAndClip();
    void WriteModelMatrix();

    void OnHitByMegaChar(daPly_c &player);
};

typedef char daObjRotateUpdownLift_c_size_must_be_0x3a8[sizeof(daObjRotateUpdownLift_c) == 0x3a8 ? 1 : -1];

#endif
