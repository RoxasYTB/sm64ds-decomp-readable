#ifndef DASCOIN_C_H
#define DASCOIN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daSCoin_c : dActor_c {
    dCcAc_c mdCcAc_c;
    s32 mLeaderUniqueID;
    u8  pad_10c[0x1];
    u8  mStarID;
    u8  mGroupId;
    u8  mGroupRole;
    u8  mCollectedCount;
    u8  mClsnDisabled;
    u8  mBlockScanDone;
    u8  mDeathTimer;

    virtual ~daSCoin_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();

    void Collect();
    void LinkToBlock();
    void SpawnStar();
};

typedef char daSCoin_c_size_must_be_0x114[sizeof(daSCoin_c) == 0x114 ? 1 : -1];

#endif
