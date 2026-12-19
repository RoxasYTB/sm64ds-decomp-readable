#ifndef DASCOIN_C_H
#define DASCOIN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daSCoin_c : dActor_c {
    dCcAc_c md_cc_ac_c;
    s32 m_leader_unique_id;
    u8  pad_10c[0x1];
    u8  mStarID;
    u8  m_group_id;
    u8  m_group_role;
    u8  m_collected_count;
    u8  m_clsn_disabled;
    u8  m_block_scan_done;
    u8  m_death_timer;

    virtual ~daSCoin_c() {}

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();

    void collect();
    void link_to_block();
    void spawn_star();
};

typedef char DaSCoinCSizeMustBe0x114[sizeof(daSCoin_c) == 0x114 ? 1 : -1];

#endif
