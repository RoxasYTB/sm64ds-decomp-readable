#ifndef DAHOLHEI_C_H
#define DAHOLHEI_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct HolheiState;

struct daHolhei_c : dEnemyBase_c {
    dCcAc_c     md_cc_c;
    dBgCh_Actr  m_mesh_clsn;
    dExtAnmModel_c m_model;

    HolheiState *m_state;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3   m_shadow_mtx;
    Vector3 m_home_pos;
    Vector3 m_chase_pos;

    s32         m_prev_pos_x;
    s32         m_prev_pos_y;
    s32         m_prev_pos_z;
    u8          m_edge_stop;
    u8          m_grab_anim;
    u16         m_turn_wait;

    u16         m_chase_cooldown;
    u8          pad_3ea[2];
    u32         m_move_sound;
    s32         m_charge_step;
    s16         m_target_ang_y;
    u8          pad_3f6[2];

    daPly_c *m_held;

    Matrix4x3   m_hold_mtx;

    Vector3 m_carry_offs;

    virtual ~daHolhei_c() {}

    virtual s32 on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int st_throw_main();
    int st_throw_init();
    int st_lift_loop_main();
    int st_lift_loop_init();
    int st_lift_main();
    int st_lift_init();
    int st_thrown_main();
    int st_thrown_init();
    int st_grabbed_main();
    int st_grabbed_init();
    int st_charge_main();
    int st_charge_init();
    int st_slope_turn_main();
    int st_slope_turn_init();
    int st_wall_turn_main();
    int st_wall_turn_init();
    int st_walk_main();
    int st_walk_init();
    int st_turn_home_main();
    int st_turn_home_init();
    int change_state(HolheiState *);
    void update_held_shadow();
    void update_shadow();
    void handle_cylinder_hit();
    int classify_obstruction();
    void build_hold_matrix();
    void home_carry_offset();
};

typedef char DaHolheiCSizeMustBe0x438[sizeof(daHolhei_c) == 0x438 ? 1 : -1];

#endif
