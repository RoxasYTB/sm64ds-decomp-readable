#ifndef DAOBJABUKU_C_H
#define DAOBJABUKU_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjAbuku_c : dActor_c {
    dCcAc_c md_cc_ac_c;

    s32 m_drift_speed;
    s16 m_sway_angle;
    s16 m_life_timer;
    s32 m_particle;

    void pop_bubble();
    int is_near_water_surface();

    virtual s32 init_resources();
    virtual s32 behavior();

    virtual ~daObjAbuku_c()
    { }
};

typedef char DaObjAbukuCSizeMustBe0x114[sizeof(daObjAbuku_c) == 0x114 ? 1 : -1];

#endif
