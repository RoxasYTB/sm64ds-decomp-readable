#ifndef DADOSSY_C_H
#define DADOSSY_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/math/vector3_s16.h"

struct daDossyCap_c;

struct DorriePlatform {
    Matrix4x3 mClsnNextMat;
    dBgW_KcMbg mClsn;

    Vector3s mRot;

    DorriePlatform();
    ~DorriePlatform();
};

typedef char DorriePlatform_size_must_be_0x200[
    sizeof(DorriePlatform) == 0x200 ? 1 : -1];

struct daDossy_c : dActor_c {
    daDossyCap_c *mCap;
    Vector3 mCapPos;
    s16 mHeadRotX;

    u16 mRideCooldown;
    u8  mHasCap;
    u8  pad_0e9[0x3];
    dExtAnmModel_c mAnmModel;
    DorriePlatform mPlatforms[7];
    dBgCh_Actr mWithMeshClsn;
    dCcAc_c mCylClsn1;
    dCcAcPos_c mCylClsn2;
    Vector3 mHomePos;
    dActor_c *mClsnPlayer;
    dActor_c *mRider;
    Vector3 mSpawnPos;
    s32 mDistToCenter;
    s16 mAngToCenter;
    s16 mAngVelY;
    s32 mPushDownHeight;
    s32 mSinkHeight;
    u8  mStateState;
    u8  pad_11b1;
    u16 mStateTimer;
    u8  mState;
    u8  mClsnState;
    u8  pad_11b6[0x2];

    virtual ~daDossy_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    int UpdatePlatformClsn();

    void UpdateHeadUp();
    void UpdateHeadDown();
    void UpdateSwim();

    void UpdatePlatformMatrices();
    void UpdateModelMatrix();

    void OnHeadStoodOn(dActor_c *other);
    void OnBodyStoodOn(dActor_c *other);
    static void BodyStoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
    static void HeadStoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
};

typedef char daDossy_c_size_must_be_0x11b8[
    sizeof(daDossy_c) == 0x11b8 ? 1 : -1];

#endif
