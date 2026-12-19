#ifndef DATGZ_C_H
#define DATGZ_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daTgz_c : dActor_c {
    typedef int (daTgz_c::*state_func)();
    struct MachineState {
        state_func enter;
        state_func update;
    };

    dExtSimpleModel_c m_model;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;

    Mat4x3 m_shadow_matrix;

    MachineState* m_state_desc;

    daPly_c* m_chase_player;

    s32 m_state;
    s32 m_water_y;
    u32 m_ripple_id;
    u8 m_in_water;
    u8 pad_3e5;
    s16 m_turn_target;
    u8 m_action_timer;

    u8 m_despawn_timer;
    u8 pad_3ea[2];

    virtual ~daTgz_c();

    virtual int on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
    virtual int on_aimed_at_with_egg();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    int st_knocked_away_main();
    int st_knocked_away_init();
    int st_spit_main();
    int st_spit_init();
    int st_yoshi_mouth_main();
    int st_yoshi_mouth_init();
    int st_knockback_main();
    int st_knockback_init();
    int st_walk_main();
    void st_walk_init();
    int st_spin_main();
    int st_spin_init();
    int get_height_above_water();
    int is_underwater();
    void update_ground_collision(dBgCh_Actr* clsn);
    void handle_player_collision();
    void handle_player_collision_spinning();
    void update_tumble_matrix();
    void update_model_matrix();
    void update_matrix_and_shadow();
    void call_state_update();
    void call_state_enter();
    void set_state(int i);
};

typedef char DaTgzCSizeMustBe0x3ec[sizeof(daTgz_c) == 0x3ec ? 1 : -1];

#endif
