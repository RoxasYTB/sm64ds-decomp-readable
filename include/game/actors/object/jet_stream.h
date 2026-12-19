#ifndef DAWATER_HAKIDASI_C_H
#define DAWATER_HAKIDASI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daWater_Hakidasi_c : dEnemyBase_c {
    struct State {
        int (daWater_Hakidasi_c::*mInit)();
        int (daWater_Hakidasi_c::*mMain)();
    };

    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    State *mState;
    s32 mParticle;
    u8 pad_308[0x4];
    s32 mRingsPassed;
    s32 mRewardTimer;

    s32 mStarID;

    s32 mNoRings;

    virtual ~daWater_Hakidasi_c();

    virtual s32 Behavior();
    virtual s32 CleanupResources();
    virtual s32 InitResources();
    virtual void OnPendingDestroy();
    virtual s32 Render();

    int State0();
    int InitState0();
    int SetState(State *);
    void EmptyHakidasiStep();

    dActor_c *
        mPassedRing;
    static const int SPAWNED_RING_NUM = 20;
    u32 mSpawnedIDs
        [SPAWNED_RING_NUM];
    s32 mSpawnedHead;
    s32 mMatchedSlot;
};

typedef char daWater_Hakidasi_c_size_must_be_0x378[sizeof(daWater_Hakidasi_c) == 0x378 ? 1 : -1];

#endif
