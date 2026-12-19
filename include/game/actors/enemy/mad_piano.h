#ifndef DAPIANO_C_H
#define DAPIANO_C_H
#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daPiano_c : dBgActor_c {
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel1;
    dExtShadowModel_c mShadowModel2;
    dExtShadowModel_c mShadowModel3;

    Matrix4x3 mShadowMats[3];

    dCcAcPos_c mCylinderClsn[2];
    dBgCh_Actr mWithMeshClsn;

    s32 mStateIdx;
    s32 mMinPosY;

    dActor_c *mTarget;
    Vector3 mHomePos;

    u8 mAttackTimer;
    u8 pad_6e1[3];

    virtual ~daPiano_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void StateAttack();
    void InitStateAttack();
    void StateSearch();
    void InitStateSearch();
    int IsTargetMoving(dActor_c *);
    void SetState(int);
    void CallStateBehavior();
    void UpdateModelMatrix();
    void UpdateClsnMatrix();
    void UpdateShadows();
};

typedef char daPiano_c_size_must_be_0x6e4[sizeof(struct daPiano_c) == 0x6e4 ? 1 : -1];

#endif
