#ifndef DAYEGG_C_H
#define DAYEGG_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum DaYeggState {
    da_yegg_state_follow_player = 0,
    da_yegg_state_seek          = 1,
    da_yegg_state_wobble        = 2,
    da_yegg_state_drop          = 3
};

enum DaYeggFlag {
    da_yegg_flag_attached = 0x100,
    da_yegg_flag_flying = 0x400,
    da_yegg_flag_dropped = 0x2000
};

struct daYegg_c : dEnemyBase_c {
    dCcAc_c             md_cc_ac_c;
    dBgCh_Actr          m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c         m_shadow_model;

    daPly_c *m_player;

    Matrix4x3 m_shadow_mtx;

    Vector3 m_spawn_pos;

    Vector3 m_last_pos;

    Vector3 m_hold_target;

    s16 m_goal_angle_x;
    s16 m_goal_angle_y;
    s16 m_goal_angle_z;
    s16 m_eased_angle_x;
    s16 m_eased_angle_y;
    s16 m_eased_angle_z;

    s32 m_state;

    s32 m_hold_offset_z;
    u8  pad_3f8[0x4];

    s32 m_targeted_ids[5];
    u32 mTargetId;                              
    s32 m_particle_handle;                        
    s32 m_sound_handle;                           
    u8  m_targeted_count;
    u8  m_wobbling;                              

    u8 m_hold_freeze_timer;

    u8  m_stall_timer;

    u8  m_payout_idx;
    u8  m_payout_done[5];
    u8  m_burst_done;                             

    s8 m_star_slot;                               

    u8  m_param_high;
    u8  pad_429[0x3];

    virtual ~daYegg_c();

    int has_star_payout();
    int has_blue_coin_payout();
    unsigned char get_coin_payout_count();
    int is_even_param_variant();
    void handle_wall_hit(int arg);
    void pay_out();
    void spawn_blue_coins(const Vector3 *b, int count, int sl, short heading);
    void execute_drop();
    void enter_drop();
    void execute_wobble();
    void enter_wobble();
    void seek_straight();
    void seek_homing();
    void execute_seek();
    void enter_seek();
    void execute_follow_player();
    void enter_follow_player();
    void run_state();
    void change_yegg_state(int i);
    void burst_and_pay_out();
    int is_stalled();
    void update_tilt();
    void update_shadow();
    void update_model_matrix();
    int find_target(int a1, int best);
    int handle_cylinder_hit();
    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();
};

typedef char DaYeggCSizeMustBe0x42c[sizeof(daYegg_c) == 0x42c ? 1 : -1];

#endif
