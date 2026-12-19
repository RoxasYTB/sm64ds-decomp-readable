#ifndef DAFISH_C_H
#define DAFISH_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

struct daFish_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    s32 mSeed;
    u32 mSpawnerID;
    s32 mSurfaceY;
    s32 mMaxSpeed;
    s32 mTriggerDist;
    s32 mState;
    s32 mStateTimer;
    s16 mTurnSpeed;
    s16 mTargetAngle;
    u8 mNumFish;
    u8 mIsSpawner;
    u8 mWanderTimer;
    u8 mModelIndex;
    u8 mVariant;
    u8 pad_15d[0x3];

    daFish_c();

    virtual ~daFish_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void OnFishGone();
    void InitFromSpawner(unsigned int spawnerID);
    int IsSpawnerIdle();
    void StateTurnAbout();
    void StateWander();
    void StateFlee();
    void StateIdle();
    void StateWaitSchoolGone();
    int StateWaitPlayerAway();
    void StateWaitForPlayer();
};

typedef char daFish_c_size_must_be_0x160[sizeof(daFish_c) == 0x160 ? 1 : -1];

#endif
