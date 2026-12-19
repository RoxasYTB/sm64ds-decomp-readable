#ifndef ENEMYSWITCHTAG_H
#define ENEMYSWITCHTAG_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daESwitch_c : dActor_c {
    dCcAc_c md_cc_ac_c;

    u16 m_hold_duration;
    u16 m_hold_timer;
    u8 m_is_reusable;
    u8 mEventID;

    virtual ~daESwitch_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
};

typedef char EnemySwitchTagSizeMustBe0x110[sizeof(daESwitch_c) == 0x110 ? 1 : -1];

typedef daESwitch_c EnemySwitchTrigger;

#endif
