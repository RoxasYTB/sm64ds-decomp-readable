#ifndef DAOBJSWITCH_C_H
#define DAOBJSWITCH_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSwitch_c : dBgActor_c {
    struct Resources {
        SharedFilePtr *model;
        SharedFilePtr *collision;
        CLPS_Block *clps;
    };

    typedef void (daObjSwitch_c::*State)();
    struct StateEntry { State init; State exec; };

    u8  pad_31e[0x2];
    Vector3 mDrawScale;
    s32 mDisplacementY;
    s32 mTickSoundHandle;
    s32 mMusicVolume;
    u16 mTimer;
    u16 mTimeLimit;
    s32 mSwitchType;
    s32 mState;
    u32 mTargetActorID;
    struct dActor_c *mTargetActor;
    u8 mResourceIdx;
    u8 mMusicFadeDone;
    u8 mEventBit;
    u8 mPressTimer;
    u8 mPlayerNearby;
    u8 mStarID;
    u8  pad_352[0x1];
    s8 mHomeAreaId;

    virtual ~daObjSwitch_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
    void OnGroundPounded(dActor_c &other);

    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void OnStoodOn(dActor_c *);

    int FindTargetStar();
    void UpdateClsnMatrix();
    void ScaleOverTime(int mask, fx32 frames, fx32 base, fx32 target);
    void StateExpiredMain();
    void StateUnpressedMain();
    void StateTickingMain();
    void StateTickingInit();
    void StatePressedMain();
    void StateIdleMain();
    void StateIdleInit();
    void ResetTimers();
    void SetState(int nextState);
    void CallStateBehavior();
};

typedef char StarSwitch_size_must_be_0x354[sizeof(daObjSwitch_c) == 0x354 ? 1 : -1];

#endif
