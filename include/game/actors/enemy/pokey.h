#ifndef DASANBO_C_H
#define DASANBO_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daSanbo_c : dActor_c {
    typedef int (daSanbo_c::*StateFunc)();

    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    Matrix4x3 m_matrix;

    Vector3 m_root_pos;

    Vector3 m_offset;
    StateFunc *m_state_functions;
    dActor_c *m_hit_actor;

    s32 m_state;

    daSanbo_c *m_prev_segment;
    daSanbo_c *m_next_segment;
    u8  pad_398[0x8];

    s32 m_particle0;
    s32 m_particle1;

    u8 m_instant_sprout;
    u8  pad_3a9[0x1];

    s16 m_seg_ang_y;

    u8  m_timer;
    u8  pad_3ad[0x3];

    virtual ~daSanbo_c() {
    }

    virtual int   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual int   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();
    void on_pending_destroy();

    daSanbo_c *get_head();
    void unlink_segment();
    int get_segment_index();
    void poof_and_destroy();
    int calc_shy_away_angle(int x);
    void update_wander_yaw();
    void handle_attacks();
    void update_floor_and_walls(dBgCh_Actr *clsn);
    void update_model_and_shadow();
    int update_mega_kill();
    int enter_mega_kill();
    int update_stacked_on_growing_body();
    int enter_stacked_growing();
    int update_in_mouth();
    int enter_in_mouth();
    int update_knockback();
    int enter_knockback();
    int update_leader();
    int enter_leader();
    int update_stacked_body();
    int enter_stacked();
    void call_state_update();
    void call_state_enter();
    void change_state(int a);
};

typedef char DaSanboCSizeMustBe0x3b0[sizeof(daSanbo_c) == 0x3b0 ? 1 : -1];

#endif
