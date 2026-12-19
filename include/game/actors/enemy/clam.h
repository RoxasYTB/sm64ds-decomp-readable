#ifndef DAOBJSHELL_C_H
#define DAOBJSHELL_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

#include "game/actor/game_actor.h"

struct daObjShell_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dCcAc_c md_cc_ac_c;
    u8 m_state;
    u8 pad_16d[0x1];
    u16 m_state_timer;
    u16 m_shut_timer;

    virtual ~daObjShell_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void update_model_transform();
};

typedef char DaObjShellCSizeMustBe0x174[sizeof(struct daObjShell_c) == 0x174 ? 1 : -1];

#endif
