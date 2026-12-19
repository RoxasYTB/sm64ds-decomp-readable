#ifndef DAONMS_C_H
#define DAONMS_C_H
#include "base_types.h"

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/path/path_cursor.h"

struct daOnms_c : dBgActor_c {
    dActor_c *m_player_actor;
    dBgCh_Actr m_with_mesh_clsn;
    s16 m_tumble_vel_x;
    s16 m_tumble_vel_y;
    s16 m_tumble_vel_z;
    u8 pad_4e6[0x2];
    dCcAcPos_c md_cc_ac_pos_c;
    Matrix4x3 m_base_mtx;
    Vector3 m_rest_pos;               
    u16 m_state_timer;
    u8 pad_566[0x2];
    s32 m_move_dir;
    s32 *m_move_seq;
    s32 m_move_seq_index;
    u8 m_move_kind;
    u8 m_orient_bits;
    u8 m_tumbling;
    u8 m_roll_done;
    s32 m_path_node_count;
    s32 m_path_node_index;
    Vector3 m_path_node;
    PathPtr m_path_ptr;

    virtual ~daOnms_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void next_path_node();
    void sync_collider_to_model();
    void state_land();
    void state_sit_still();
    void state_roll_pos_z();
    void state_roll_neg_z();
    void state_roll_neg_x();
    void state_roll_pos_x();
    void state_knocked();
    int  state_bounce();
    void state_sink();

    void next_move();
    void Roll(s32 step_z, s32 step_x, s32 pitch, s16 bank);
    void launch(dActor_c *player, u32 how);
    void check_player_hit();
    void update_model_mtx();

    static const s32 s_launch_vert_speed[3];
    static const s32 s_launch_horz_speed[3];
    static const s8  s_bank_axis[64];
};

typedef char DaOnmsCSizeMustBe0x594[sizeof(struct daOnms_c) == 0x594 ? 1 : -1];

#endif
