#ifndef DAOBJFIRE_C_H
#define DAOBJFIRE_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjFire_c : dActor_c {
    Vector3 m_flame_pos;
    u8 m_disappear_timer;
    u8 pad_0e1[0x3];
    dCcAc_c md_cc_ac_c;

    virtual ~daObjFire_c()
    { }
    virtual int init_resources();
    virtual int Behavior();
    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
};

typedef char DaObjFireCSizeMustBe0x118[sizeof(daObjFire_c) == 0x118 ? 1 : -1];

#endif
