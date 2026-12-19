#ifndef DARFLAG_C_H
#define DARFLAG_C_H
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

struct daRFlag_c : dActor_c {
    dCcAc_c md_cc_ac_c;
    dExtAnmModel_c m_anm_model;
    u16 m_victory_timer;

    u8 m_has_touched_flag;
    u8 pad_16f[0x5];
    virtual ~daRFlag_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void update_model_matrix();
};

typedef char DaRFlagCSizeMustBe0x174[sizeof(struct daRFlag_c) == 0x174 ? 1 : -1];

#endif
