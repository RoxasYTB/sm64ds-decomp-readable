#ifndef DAOBJ_VOLCANOCANNON_C_H
#define DAOBJ_VOLCANOCANNON_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObj_volcanoCannon_c : dActor_c {
    typedef int (daObj_volcanoCannon_c::*state_func)();

    struct MachineState {
        state_func m_init_slot;
        state_func m_behavior_slot;
    };

    dCcAc_c m_cylinder_clsn;
    MachineState* m_state;
    dActor_c* m_spawner;
    u16 m_kill_timer;
    u8 pad_112[0x2];
    u32 mParticleID;
    s32 m_kill_pos_y;

    virtual ~daObj_volcanoCannon_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();

    void check_player_hit();
    int execute_fly();
    int enter_fly();
    int change_state(MachineState* state);
};

typedef char DaObjVolcanoCannonCSizeMustBe0x11c[sizeof(daObj_volcanoCannon_c) == 0x11c ? 1 : -1];

#endif
