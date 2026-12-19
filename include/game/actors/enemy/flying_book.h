#ifndef DABOOK_C_H
#define DABOOK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daBook_c : dEnemyBase_c {
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c                  mShadowModel;

    Matrix4x3                    mShadowMat;
    dCcAcPos_c    mdCcAcPos_c;
    dBgCh_Actr                 mWithMeshClsn;

    u32                          mLinkedActorID;

    daPly_c *mTouchedPlayer;
    s32                          mKind;
    s32                          mState;
    s32                          mSavedState;

    s32                          mHomePosX;
    s32                          mHomePosY;
    s32                          mHomePosZ;
    Vector3                      mClsnOffset;

    s16                          mAimPitch;
    s16                          mAimYaw;
    s16                          mAimRoll;
    u8  pad_44a[0x2];

    s32                          mUniformScale;

    u8 mUsesAnmModel;
    u8  pad_451[0x3];

    virtual ~daBook_c();

    virtual s32   OnYoshiTryEat();
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void AimAtPlayer();
    void SpawnShootBook();
    int CheckAttacks();
    int GetHitType();
    void UpdateSwitchBook();
    void StateYoshiSkid();
    void StateSpawned();
    void StateFly();
    void StateWindUp();
    void StateTiltBack();
    void StateWait();
    void UpdateFlyingBook();
    void Die();
    void UpdateModelMatrix();

    enum Kind {
        KIND_FLYING_BOOK = 0,
        KIND_SWITCH_BOOK = 1
    };

    enum State {
        STATE_WAIT = 0,
        STATE_TILT_BACK = 1,
        STATE_WIND_UP = 2,
        STATE_FLY = 3,
        STATE_SPAWNED = 4,
        STATE_YOSHI_SKID = 5,
        STATE_SWITCH_WAIT = 6,
        STATE_SWITCH_RETRACT = 7,
        STATE_SWITCH_READY = 8,
        STATE_SWITCH_PUSH = 9,
        STATE_SWITCH_DONE = 10
    };
};

typedef char daBook_c_size_must_be_0x454[sizeof(daBook_c) == 0x454 ? 1 : -1];

#endif
