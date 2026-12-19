#ifndef DAOBJBK_ROTEBAR_C_H
#define DAOBJBK_ROTEBAR_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjBk_Rotebar_c : dBgActor_c {
    u8 m_pause_timer;
    s32 m_turn_sound;

    virtual ~daObjBk_Rotebar_c()
    { }

    s32 init_resources();
    s32 Behavior();
    s32 Render();
    s32 cleanup_resources();
};

typedef char DaObjBkRotebarCSizeMustBe0x324[sizeof(daObjBk_Rotebar_c) == 0x324 ? 1 : -1];

#endif
