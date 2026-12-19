#ifndef DASHARK_C_H
#define DASHARK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daShark_c : dEnemyBase_c {
    typedef int (daShark_c::*state_fn)();

    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;

    state_fn *m_state;
    Vector3 m_clsn_offset;
    u8 pad_380[0x4];

    s32 m_swing_phase;
    s32 mPathID;
    s32 m_path_node_count;
    s32 m_path_node_idx;

    virtual ~daShark_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    void check_player_hit();

    static int state_swim(daShark_c *);
    static int init_state_swim(daShark_c *);
    int set_state(state_fn *);
    void update_model_matrix();

    u8 pad_394[0xc];
};

typedef char DaSharkCSizeMustBe0x3a0[sizeof(daShark_c) == 0x3a0 ? 1 : -1];

#endif
