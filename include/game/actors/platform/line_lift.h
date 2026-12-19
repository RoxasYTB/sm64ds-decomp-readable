#ifndef DALINELIFT2_C_H
#define DALINELIFT2_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daLinelift2_c : dBgActor_c {
    s32 mState;
    s32 mNodeCount;
    s32 mNodeIndex;
    Vector3 mBasePos;
    Vector3 mTargetPos;
    PathPtr mPathPtr;
    s32 mSinkOffsetY;
    s16 mBaseAngleY;
    u8 mVariant;
    u8 pad_353;
    u16 mStateTimer;
    u8 mIsPressed;
    u8 pad_357;

    virtual ~daLinelift2_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void StateWait();
    void StateForward();
    void StateReturn();

    int StepAlongPath();
    void SetVelocityToward(const Vector3 *to, const Vector3 *from);

    static void StoodOnCallback(dBgW *collider, dActor_c *lift, dActor_c *rider);
    void OnStoodOn(dActor_c *rider);
};

typedef char daLinelift2_c_size_must_be_0x358[sizeof(daLinelift2_c) == 0x358 ? 1 : -1];

#endif
