#ifndef DADONKETU_C_H
#define DADONKETU_C_H

#include "base_types.h"
#include "game/actors/enemy/bully_base.h"

struct daDonketu_c : daOts_c {
    u8 pad_398[0x64];

    s32 m_big_bully_id;

    virtual ~daDonketu_c()
    { }

    int behavior();
    int cleanup_resources();
    int render();
    int init_resources();
    virtual void update_run_state();
    virtual void update_death_state();
    virtual void play_step_sound();
    virtual void play_hit_sound();
    virtual void play_shell_hit_sound();
    virtual void play_death_sound();
};

typedef char DaDonketuCSizeMustBe0x400[sizeof(daDonketu_c) == 0x400 ? 1 : -1];

#endif
