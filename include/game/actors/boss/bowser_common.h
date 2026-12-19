#ifndef KOOPA_H
#define KOOPA_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daNknk_c : dEnemyBase_c {
    dCcAc_c         md_cc_c;
    dBgCh_Actr      m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c     m_shadow_model;
    s32             m_state;
    s32             m_koopa_variant;
    s32             m_model_index;
    u8              m_anim_index;
    u8              pad_399[3];
    Vector3 m_home_pos;
    Vector3 m_safe_pos;
    daPly_c *m_closest_player;
    s32             m_player_dist;
    s32             m_anim_speed;
    s16             m_aim_angle;
    s16             m_target_angle;
    u16             m_walk_state;
    u16             m_timer;
    u16             m_turn_timer;
    u16             m_invincible_timer;
    u8              m_turning;
    u8              m_footstep;
    u8              m_landing_dust_timer;
    u8              pad_3cf;

    virtual ~daNknk_c() {}

    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    void kill_on_water_floor();
    void spawn_landing_dust();
    void spawn_footstep_dust(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4);
    void set_anim_by_index(int idx);
    void spawn_blue_coin();
    void update_state_no_shell();
    void update_state_with_shell();
    void bounce_off_hurt_player();
    int dist_to_closest_player();
    dActor_c *find_nearest_shell();
    void drop_shell();
    void handle_collision();
    void slide_to_stop(int limit);
    void try_start_run();
    void update_walk_end();
    void update_walk();
    void update_walk_start();
    void update_closest_player(int lim);
    void update_model_matrix_and_shadow();
    void update_walk_no_shell();
    void update_dive();
    void update_chase_shell();
    void wait_until_grounded();
    void update_shell_slide();
    void update_run();
    void update_walk_with_shell();
    void update_wait();
};

typedef daNknk_c Koopa;

typedef char KoopaSizeMustBe0x3d0[sizeof(Koopa) == 0x3d0 ? 1 : -1];

#endif
