#ifndef DAOBJKEY_C_H
#define DAOBJKEY_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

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
