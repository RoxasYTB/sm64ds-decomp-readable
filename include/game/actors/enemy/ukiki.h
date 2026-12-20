#ifndef DAMKY_C_H
#define DAMKY_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/path/path_cursor.h"

struct daMky_c : dActor_c {
    typedef int (daMky_c::*state_function)();
    struct StateProcs {
        state_function enter;
        state_function update;
    };

    dExtAnmModel_c m_anm_model;

    dExtShadowModel_c m_shadow_model;

    dCcAc_c md_cc_ac_c;

    dBgCh_Actr m_with_mesh_clsn;

    Mat4x3 m_cap_mtx;
    FxVec3 m_perch_pos;

    FxVec3 m_spawn_pos;

    PathRef m_path_ptr;
    s32 m_path_node;
    StateProcs* m_state_desc;
    daPly_c* m_player;

    s32 m_cap_unique_id;
    u32 m_cap_player_no;
    s32 m_state;
    s32 m_prev_state;
    s32 m_cage_push_progress;
    u8 pad_3c0[6];
    u8 m_action_timer;
    u8 m_sub_state;
    u8 m_has_spawned_cap;
    u8 m_player_was_own_character;
    u8 m_anim_idx;
    u8 m_reset_timer;

    s32 st_follow_init();
    s32 st_keep_away_init();
    s32 st_jump_init();
    s32 st_thief_grabbed_init();
    s32 st_star_grabbed_init();
    s32 st_thief_eaten_init();
    s32 st_star_eaten_init();
    s32 st_leave_mouth_init();
    s32 st_push_cage_init();
    s32 st_wait_init();
    s32 st_flee_init();

    void return_to_perch();
    void play_run_footstep_sound();
    void play_idle_sounds();
    int cycle_idle_animation();
    int follow_path();
    int handle_contact();
    int update_safe_pos();
    int revert_off_ledge();
    void update_floor_and_walls(dBgCh_Actr* clsn);
    void update_model_and_cap();

    int st_flee_main();
    int st_wait_main();
    int st_push_cage_main();
    int st_leave_mouth_main();
    int st_star_eaten_main();
    int st_thief_eaten_main();
    int st_star_grabbed_main();
    int st_thief_grabbed_main();
    int st_jump_main();
    int st_keep_away_main();
    int st_follow_main();
    void call_state_update();
    void call_state_enter();
    void change_state(int idx);

    virtual ~daMky_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
};

typedef char DaMkyCStateFunctionsSizeMustBe0x10[sizeof(daMky_c::StateProcs) == 0x10 ? 1 : -1];
typedef char DaMkyCSizeMustBe0x3cc[sizeof(daMky_c) == 0x3cc ? 1 : -1];

#endif
