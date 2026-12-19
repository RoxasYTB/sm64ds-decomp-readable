#ifndef DAIDONKETU_C_H
#define DAIDONKETU_C_H

#include "base_types.h"
#include "game/actors/enemy/bully_base.h"

struct daIDonketu_c : daOts_c {
    u8 pad_398[0x62];

    u8 m_star_idx;

    s8 m_star_slot;

    virtual ~daIDonketu_c()
    { }

    int behavior();
    int init_resources();
    virtual void update_run_state();
    virtual void update_death_state();
};

typedef char DaIDonketuCSizeMustBe0x3fc[sizeof(daIDonketu_c) == 0x3fc ? 1 : -1];

#endif
