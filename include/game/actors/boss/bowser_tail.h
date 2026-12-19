#ifndef DAKPATAIL_C_H
#define DAKPATAIL_C_H
#include "base_types.h"
#include "engine/collision/hitbox_actor.h"

#include "game/actor/game_actor.h"

struct daKpaTail_c : dActor_c {
    dCcAc_c mdCcAc_c;

    u32 mBowserUniqueID;

    daPly_c *mHeldPlayer;

    s32 mState;

    u16 mTimer;

    u16 mHoldCountdown;

    virtual ~daKpaTail_c();

    int CleanupResources();
    int Render();
    int Behavior();
    int InitResources();

    void TailLoop();
    void ActHolding();
    void ActCooldown();
    void ActFree();
};

typedef char BowserTail_size_must_be_0x118[sizeof(daKpaTail_c) == 0x118 ? 1 : -1];

#endif
