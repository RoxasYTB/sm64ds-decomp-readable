#ifndef DAOTS_C_H
#define DAOTS_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct SharedFilePtr;

struct BullyResourceConfig {
    SharedFilePtr *files[5];

    s32 cylinderRadius;
    s32 cylinderHeight;
    s32 horzDecel;
    s32 modelYOffset;

    fx32 eggAimHeight;
    s32 shadowRadius;
    s32 cliffDown;
    u32 particleId;
};

typedef char BullyResourceConfig_size_must_be_0x34[sizeof(BullyResourceConfig) == 0x34 ? 1 : -1];

struct daOts_c : dEnemyBase_c {
    struct Tail {
        u8  pad_000[0x398];
        s32 mState;

        Vector3 mPosBeforeMove;

        Vector3 mHomePos;

        Matrix4x3 mShadowMtx;

        s16 mHomeAngle;
        u8  pad_3e6[0x2];

        s32 mHorzDecel;
        s32 mModelYOffset;
        s32 mShadowRadius;
        s32 mFloorY;
        u8  pad_3f8[0x1];

        u8  mHopCount;
    };

    Tail &tail() { return *(Tail *)this; }

    dExtAnmModel_c mAnmModel;
    dBgCh_Actr        mWithMeshClsn;

    BullyResourceConfig *mFileTable;

    u32                 mParticle0;
    u32                 mParticle1;
    dCcAc_c  mdCcAc_c;
    dExtShadowModel_c         mShadowModel;

    virtual ~daOts_c() {}

    virtual int CleanupResources();
    virtual int Render();
    virtual int OnAimedAtWithEgg();

    virtual void UpdateRunState();
    virtual void UpdateDeathState();
    virtual void PlayStepSound();
    virtual void PlayHitSound();
    virtual void PlayShellHitSound();
    virtual void PlayDeathSound();

    virtual int InitResources() = 0;
    virtual int Behavior() = 0;

    int InitResourcesCommon();
    int BehaviorCommon();
    void SpawnHitParticles(char *a1);
    int TurnTowardPlayer(short step);
    int UpdateDeathSink();
    void UpdateModelAndShadow();

    void CheckMarioCollision();
    int ReturnHomeIfSafe();
    void Step();
    void CheckFloorDeath();
    void ActChaseMario();
    void ActKnockback();
    void ActBackUp();

    enum State {
        STATE_RETURN_HOME = 0,
        STATE_CHASE = 1,
        STATE_KNOCKED_BACK = 2,
        STATE_LEDGE_TURN = 3,
        STATE_DYING = 4,
        STATE_REMOVE = 5
    };
};

typedef char daOts_c_size_must_be_0x398[sizeof(daOts_c) == 0x398 ? 1 : -1];

typedef daOts_c::Tail daOts_c_Tail;
typedef char daOts_c_Tail_size_must_be_0x3fc[sizeof(daOts_c_Tail) == 0x3fc ? 1 : -1];

#endif
