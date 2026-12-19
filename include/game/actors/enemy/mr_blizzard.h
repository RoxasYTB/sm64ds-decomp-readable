#ifndef DASNOWMAN_C_H
#define DASNOWMAN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daSnowman_c : dEnemyBase_c {
    struct MachineState {
        int (daSnowman_c::*enter)();
        int (daSnowman_c::*execute)();

        MachineState(int (daSnowman_c::*enter_fn)(), int (daSnowman_c::*execute_fn)())
            : enter(enter_fn)
            , execute(execute_fn)
        { }
    };

    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    Mat4x3 m_shadow_matrix;

    Mat4x3 m_cap_matrix;
    MachineState* m_state;

    u32 m_snowball_id;
    s32 m_cap_unique_id;
    u8 pad_404[0x4];

    s32 m_step;
    s32 m_closest_player_idx;
    s32 m_timer;
    s16 m_init_angle_y;
    u8 pad_416[0x2];
    s32 mPathId;
    s32 m_type;
    s32 m_path_node_count;
    s32 m_path_node_index;
    u8 pad_428[0xc];
    FxVec3 m_hand_pos;
    FxVec3 m_cap_pos;
    FxVec3 m_home_pos;
    s32 m_hop_step;
    s32 m_sink_offset_y;
    u32 mParticleID1;
    u32 m_particle_id2;

    u8 m_death_sound;

    u8 m_cap_phase;
    u8 pad_46a[0x2];

    virtual ~daSnowman_c();

    virtual s32 on_aimed_at_with_egg();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void release_held_objects();
    void rotate_toward_player(int idx);
    void check_attacks();
    int find_closest_player_dist();
    int state_melt_execute();
    int state_melt_enter();
    int state_death_execute();
    int state_death_enter();
    int state_burrow_execute();
    int state_burrow_enter();
    int state_throw_snowball_execute();
    int state_throw_snowball_enter();
    int state_spawn_snowball_execute();
    int state_spawn_snowball_enter();
    int state_rotate_execute();
    int state_rotate_enter();
    int state_rise_from_ground_execute();
    int state_rise_from_ground_enter();
    int state_hide_unhide_execute();
    int state_hide_unhide_enter();
    int state_hop_execute();
    int state_hop_enter();
    int state_walk_execute();
    int state_walk_enter();
    int set_state(MachineState* state);
    void update_model_matrices();
};

typedef char DaSnowmanCSizeMustBe0x46c[sizeof(daSnowman_c) == 0x46c ? 1 : -1];

#endif
