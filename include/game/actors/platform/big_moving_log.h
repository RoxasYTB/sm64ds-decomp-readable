#ifndef DAOBJEMMLOG_C_H
#define DAOBJEMMLOG_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjEmmLog_c : dBgActor_c {
    s16 m_bob_phase;
    s32 m_base_pos_y;
    s32 m_bob_amplitude;

    virtual ~daObjEmmLog_c()
    { }

    s32 init_resources();
    s32 cleanup_resources();
    s32 Behavior();
    s32 Render();
};

typedef char DaObjEmmLogCSizeMustBe0x328[sizeof(daObjEmmLog_c) == 0x328 ? 1 : -1];

#endif
