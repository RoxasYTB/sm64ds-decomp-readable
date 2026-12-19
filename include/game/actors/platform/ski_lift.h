#ifndef DAOBJSM_LIFT_C_H
#define DAOBJSM_LIFT_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjSm_Lift_c : dBgActor_c {
    dActor_c *mTouchingPlayer;
    Vector3 mBasePos;
    u8 mMoving;
    u8 mPauseTimer;
    u8 pad_332[2];
    s32 mPathId;
    s32 mNodeCount;
    s32 mNodeIndex;
    u8 pad_340[0xc];
    s32 mNodeStep;
    u32 mSoundID;

    virtual ~daObjSm_Lift_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnHitByMegaChar(daPly_c &player);

    void UpdateModelTransform();

    void HandlePlayerContact(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char daObjSm_Lift_c_size_must_be_0x354[sizeof(daObjSm_Lift_c) == 0x354 ? 1 : -1];

#endif
