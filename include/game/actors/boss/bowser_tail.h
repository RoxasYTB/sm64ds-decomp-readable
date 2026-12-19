#ifndef DAKPATAIL_C_H
#define DAKPATAIL_C_H
#include "base_types.h"
#include "engine/collision/hitbox_actor.h"

#include "game/actor/game_actor.h"

struct daKpaTail_c : dActor_c {
    dCcAc_c md_cc_ac_c;

    u32 m_bowser_unique_id;

    daPly_c *m_held_player;

    s32 m_state;

    u16 m_timer;

    u16 m_hold_countdown;

    virtual ~daKpaTail_c();

    int cleanup_resources();
    int Render();
    int Behavior();
    int init_resources();

    void tail_loop();
    void act_holding();
    void act_cooldown();
    void act_free();
};

typedef char BowserTailSizeMustBe0x118[sizeof(daKpaTail_c) == 0x118 ? 1 : -1];

#endif
