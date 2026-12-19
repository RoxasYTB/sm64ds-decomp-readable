#ifndef DAOBJFALLBLOCK_C_H
#define DAOBJFALLBLOCK_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct dBgW;
struct ResourceDescriptor;

struct daObjFallBlock_c : dBgActor_c {
    Vector3 mRestPos;
    s32 mKillY;
    s32 mLinkedStarID;
    s16 mShakeX;
    s16 mTiltVelZ;
    s16 mBobPhase;
    u16 mStateTimer;
    u8 mState;
    u8 pad_33d[0x1];
    u8 mShakeRequested;
    u8 mRespawnDelay;
    u8 mReady;

    u8 mGroupLinked;
    u8 mSuppressed;
    u8 pad_343[0x1];
    daObjFallBlock_c *mPrevInGroup;
    daObjFallBlock_c *mNextInGroup;

    virtual ~daObjFallBlock_c() {}

    virtual void Kill();

    s32 Behavior();
    s32 Render();
    virtual void OnHitByMegaChar(daPly_c &player);

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;

    s32 InitResourcesFrom(ResourceDescriptor *);
    s32 CleanupResourcesFrom(ResourceDescriptor *);

    void LinkGroup();
    void PollLinkedStar();
    void FindLinkedStar();
    void ResetMotion();
    void ApplyModelXyz();
    void RequestShake(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char daObjFallBlock_c_size_must_be_0x34c[sizeof(daObjFallBlock_c) == 0x34c ? 1 : -1];

#endif
