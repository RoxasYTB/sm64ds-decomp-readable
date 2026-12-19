#ifndef DASPD_C_H
#define DASPD_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daSpd_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    Matrix4x3 m_shadow_mtx;
    void *m_state_row;
    Vector3 m_home;
    Vector3 m_anchor;
    s32 m_state;
    s32 m_leap_dist;
    s16 m_leap_angle;
    s16 m_home_angle_y;
    u16 m_timer;
    u8  m_coin_count;
    u8  pad_3ab[0x1];

    virtual ~daSpd_c() {}

    virtual int   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual int   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    void set_state(int idx);
    void call_state_enter();
    void run_state();
    int st_wait_init();
    int st_wait_main();
    int st_drop_init();
    int st_drop_main();
    int st_walk_init();
    int st_walk_main();
    int st_leap_init();
    int st_leap_main();
    int st_recoil_init();
    int st_recoil_main();
    int st_return_init();
    int st_return_main();
    int st_eaten_init();
    int st_eaten_main();
    int st_spit_init();
    int st_spit_main();
    int st_knocked_away_init();
    int st_knocked_away_main();
    void update_model_and_shadow();
    void kill_with_coins();
    void check_interactions();
    void update_clsn_stop_at_ledge(dBgCh_Actr *w);
    void try_leap_at_player();
};

typedef char ScuttlebugSizeMustBe0x3ac[sizeof(daSpd_c) == 0x3ac ? 1 : -1];

#endif
