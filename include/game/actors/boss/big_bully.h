#ifndef DABDONKETU_C_H
#define DABDONKETU_C_H

#include "base_types.h"
#include "game/actors/enemy/bully_base.h"

struct daBDonketu_c : daOts_c {
    u8 pad_398[0x62];
    u16 m_secret_sound_counter;
    u8 mStarID;
    s8 m_track_star_id;
    u8 m_num_bullies_killed;
    u8 pad_3ff[0x1];

    virtual ~daBDonketu_c()
    { }

    int behavior();
    int init_resources();
    int render();
    virtual void update_run_state();
    virtual void update_death_state();
};

typedef char DaBDonketuCSizeMustBe0x400[sizeof(daBDonketu_c) == 0x400 ? 1 : -1];

#endif
