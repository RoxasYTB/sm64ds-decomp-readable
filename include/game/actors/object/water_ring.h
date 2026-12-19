#ifndef DAWATER_RING_C_H
#define DAWATER_RING_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daWater_Ring_c : dEnemyBase_c {
    struct MachineState {
        int (daWater_Ring_c::*m_init_slot)();
        int (daWater_Ring_c::*execute)();
    };

    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtAnmTexSRT_c m_texture_transformer;
    const MachineState* m_state;

    s32 m_wobble_phase;
    s32 m_spin_phase;
    s32 m_ring_type;
    u8 m_opacity;
    u8 pad_381[0x3];
    s32 m_scale_base;

    s16 m_prev_player_angle;
    u8 pad_38a[0x2];

    dActor_c* m_spawner;

    virtual ~daWater_Ring_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void check_player_pass();
    int state_passed();
    int init_state_passed();
    int state_active();
    s32 init_state_active();
    int set_state(const MachineState* state);
    void update_model();
};

typedef char DaWaterRingCSizeMustBe0x390[sizeof(daWater_Ring_c) == 0x390 ? 1 : -1];

#endif
