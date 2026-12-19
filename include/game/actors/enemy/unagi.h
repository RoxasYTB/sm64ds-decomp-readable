#ifndef DAMORAY_C_H
#define DAMORAY_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daMoray_c : dEnemyBase_c {
    struct MachineState {
        int (daMoray_c::*m_init_slot)();
        int (daMoray_c::*execute)();
    };

    dCcAcPos_c md_cc_ac_pos_c1;
    dCcAcPos_c md_cc_ac_pos_c2;
    dBgCh_Actr m_with_mesh_clsn;
    const MachineState* m_state;
    dExtBlendAnmModel_c m_blend_anm_model;

    Mat4x3 m_star_mtx;
    FxVec3 m_home_pos;

    s32 m_cyl_segment;
    s32 m_unused_idle_word;
    s32 mPathID;
    s32 m_variant;
    s32 m_path_node_count;
    s32 m_path_node_index;
    u8 m_star_param;
    u8 pad_415[0x1];
    s16 m_star_spin_angle;
    s16 m_segment_angle[8];
    s16 m_init_angle_x;
    s16 m_init_angle_y;
    s16 m_init_angle_z;
    u8 pad_42e[0xe];
    FxVec3 m_star_pos;
    FxVec3 m_segment_pos[7];
    s32 m_star_unique_id;
    u8 pad_4a0[0x10];

    virtual ~daMoray_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    void on_pending_destroy();

    void update_hit_cylinders();
    int state_retreat_main();
    int state_retreat_init();
    int state_path_swim_main();
    int state_path_swim_init();
    int state_lunge_main();
    int state_lunge_init();
    int state_swim_out_main();
    int state_swim_out_init();
    int state_den_wait_main();
    int state_den_wait_init();
    int set_state(MachineState* state);
    void update_pose();
};

typedef char DaMorayCSizeMustBe0x4b0[sizeof(struct daMoray_c) == 0x4b0 ? 1 : -1];

#endif
