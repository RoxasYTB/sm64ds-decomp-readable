#ifndef DABBL_C_H
#define DABBL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daBbl_c : dEnemyBase_c {
    typedef int (daBbl_c::*state_fn)();

    struct MachineState {
        state_fn m_enter;
        state_fn m_execute;
    };

    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    MachineState* m_state;
    FxVec3 m_spawn_pos;
    u8 m_jumps;

    u8 pad_311[0x3];
    s32 m_fire_particle;
    s32 m_smoke_particle;

    virtual ~daBbl_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();
    virtual s32 on_yoshi_try_eat();

    int execute_jump();
    int enter_jump();
    int execute_fountain();
    int enter_fountain();
    int set_state(MachineState* state);
};

typedef char DaBblCSizeMustBe0x31c[sizeof(daBbl_c) == 0x31c ? 1 : -1];

#endif
