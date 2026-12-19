#ifndef DAOBJKEY_C_H
#define DAOBJKEY_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjKey_c : dEnemyBase_c {
    daPly_c *mPlayer;
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    Matrix4x3   mShadowMatrix;
    dCcAcPos_c  mdCcAcPos_c;
    dBgCh_Actr  mWithMeshClsn;
    Vector3     mHomePos;
    Vector3     mJumpTarget;
    Vector3     mCamLookAt;
    s16         mSpinSpeed;
    u8          mStep;
    u8          mBounceCount;
    s32         mState;
    s32         mAnimID;
    Vector3     mSavedCamLookAt;
    Vector3     mSavedCamPos;
    u32         mParticleID[3];

    virtual ~daObjKey_c();

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void StateFlyToCenter();
    void StateStarJump();
    void StateDrop();
    void UpdateModelTransform();

    void AimArcTo(Vector3 *target, int height);
    void SetCollectAnim(int anim);
    void CollectLastKey(daPly_c &player);
    void StartCollect(daPly_c &player);
};

typedef char daObjKey_c_size_must_be_0x470[sizeof(daObjKey_c) == 0x470 ? 1 : -1];

#endif
