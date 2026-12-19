#ifndef DAOBJCVNEWSLIFT_C_H
#define DAOBJCVNEWSLIFT_C_H
#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/math/quaternion_ops.h"

struct daObjCvNewsLift_c : dBgActor_c {
    dExtSimpleModel_c mPlatformModels[4];
    Matrix4x3 mPlatformMats[4];
    dBgW_KcMbg mPlatformColliders[4];
    Vector3 mHomePos;
    Quaternion mRotation;
    Quaternion mTargetRotation;
    s32 mGroundY;
    u32 mMotorSound;
    u16 mResetTimer;
    u16 mWobblePhase;
    u16 mWobbleTimer;
    s8 mLoweredPlatform;
    s8 mPrevLoweredPlatform;
    u8 mTiltHoldTimer;
    u8 mBumped;
    u8 mPlayerOnMesh;
    u8 pad_c7f;

    virtual ~daObjCvNewsLift_c() {}
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateClsnTransforms();
    void UpdateModelTransforms();
    void OnPlatform3Ride(dActor_c *player);
    void OnPlatform2Ride(dActor_c *player);
    void OnPlatform1Ride(dActor_c *player);
    void OnPlatform0Ride(dActor_c *player);
    void OnMainMeshRide(dActor_c *player);

    static void Platform3Callback(dBgW *clsn, dActor_c *owner, dActor_c *other);
    static void Platform2Callback(dBgW *clsn, dActor_c *owner, dActor_c *other);
    static void Platform1Callback(dBgW *clsn, dActor_c *owner, dActor_c *other);
    static void Platform0Callback(dBgW *clsn, dActor_c *owner, dActor_c *other);
    static void MainMeshCallback(dBgW *clsn, dActor_c *owner, dActor_c *other);
};

typedef char
    daObjCvNewsLift_c_size_must_be_0xc80[sizeof(struct daObjCvNewsLift_c) == 0xc80 ? 1 : -1];

#endif
