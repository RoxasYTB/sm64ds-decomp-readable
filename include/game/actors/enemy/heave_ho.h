#ifndef DAPOPOI_C_H
#define DAPOPOI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

enum {
    daPopoi_ACTOR_PLAYER = 191
};

enum {
    daPopoi_SND_MOVE_LOOP    = 0x186,   
    daPopoi_SND_THROW_PLAYER = 0x10b
};

struct daPopoi_StateRecord;

struct daPopoi_c : dEnemyBase_c {
    dCcAc_c           mdCcAc_c;
    dCcAcPos_c    mdCcAcPos_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c                  mShadowModel;
    u8  pad_3cc[0x30];

    struct daPopoi_StateRecord  *mState;

    daPly_c *mCaughtPlayer;

    Vector3 mHomePos;

    Vector3 mSavedPos;
    s32                          mUnusedWord;

    s16                          mTargetAngleY;

    s16                          mTurnRate;
    u8  pad_424[0x2];

    u16                          mCooldown;
    u32                          mSoundHandle;

    virtual ~daPopoi_c() {}

    int Behavior();
    int InitResources();
    int Render();
    int CleanupResources();
    void OnPendingDestroy();

    int IsBlockedAhead();
    void TryGrabPlayer();
    int ChangeState(daPopoi_StateRecord *next);
    void UpdateModelTransform();

    int EnterGrabState();
    int UpdateGrabState();
    int EnterWanderState();
    int UpdateWanderState();
    int EnterPauseState();
    int UpdatePauseState();
    int EnterChaseState();
    int UpdateChaseState();
    int EnterTurnAwayState();
    int UpdateTurnAwayState();
};

typedef char daPopoi_c_size_must_be_0x42c[sizeof(daPopoi_c) == 0x42c ? 1 : -1];

#endif
