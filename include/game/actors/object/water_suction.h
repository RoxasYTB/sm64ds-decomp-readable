#ifndef DAWATER_SUIKOMI_C_H
#define DAWATER_SUIKOMI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daWater_Suikomi_c : dEnemyBase_c {
    typedef int (daWater_Suikomi_c::*state_fn)();

    struct MachineState {
        state_fn m_init;
        state_fn m_main;
    };

    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    MachineState* m_state;
    u8 pad_310[0x4];
    s32 m_unused_param;

    virtual ~daWater_Suikomi_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void check_contact();
    int update_suck();
    int init_suck();
    int set_state(MachineState*);
    void empty_suikomi_step();
};

typedef char DaWaterSuikomiCSizeMustBe0x318[sizeof(daWater_Suikomi_c) == 0x318 ? 1 : -1];

#endif
