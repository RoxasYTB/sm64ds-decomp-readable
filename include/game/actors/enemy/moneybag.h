#ifndef DAGMCH_C_H
#define DAGMCH_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daGmch_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;

    Mat4x3 m_matrix;

    FxVec3 m_spawn_pos;

    void* m_state_pmf_pair;

    s32 m_state_index;

    s32 m_next_state;
    u8 pad_3e8[0x4];

    s16 m_spin_angle_y;

    s16 m_target_angle_y;

    u8 m_state;

    u8 m_phase;

    u8 m_timer;
    u8 pad_3f3[0x1];

    virtual ~daGmch_c();

    virtual int on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
    virtual int on_aimed_at_with_egg();

    int enter_hidden();
    int update_hidden();
    void enter_walk();
    int update_walk();
    int enter_walk_end();
    int update_walk_end();
    int enter_hop();
    int update_hop();
    int enter_hop_end();
    int update_hop_end();
    int enter_return_home();
    int update_return_home();
    int enter_eaten();
    int update_eaten();
    int enter_spat_out();
    int update_spat_out();
    int enter_knocked_away();
    int update_knocked_away();

    void set_state(int n);
    void call_state_enter();
    void call_state_update();

    void choose_next_state();
    void spawn_coins_and_die();
    void check_player_contact();

    void apply_slope_to_vert_speed(dBgCh_Actr* clsn);
    void update_draw_matrices();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();
};

typedef char DaGmchCSizeMustBe0x3f4[sizeof(daGmch_c) == 0x3f4 ? 1 : -1];

#endif
