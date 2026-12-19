#ifndef DABAKUBAKU_C_H
#define DABAKUBAKU_C_H

#include "game/game_common.h"
#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daBakubaku_c : dEnemyBase_c {
    typedef int (daBakubaku_c::*state_fn)();
    struct State {
        state_fn enter;
        state_fn main;
    };

    dCcAcPos_c  m_body_clsn;
    dCcAcPos_c  m_head_clsn;
    dBgCh_Actr  m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    State      *m_state;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3   m_shadow_mat;
    Vector3 m_spawn_pos;
    Vector3 m_target_pos;
    s32         m_lunge_phase;
    u8          m_mouth_open;
    u8          m_unused_flag;
    u16         m_chase_cooldown;
    s32         m_splash_particle;
    s16         m_ang_target;
    u8          pad_432[2];
    s32         m_dive_start_y;

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();
    virtual int  on_aimed_at_with_egg();

    virtual ~daBakubaku_c() {}

    int set_state(void *state);

    int enter_wander();
    int execute_wander();
    int enter_pause();
    int execute_pause();
    int enter_chase();
    int execute_chase();
    int enter_surface();
    int execute_surface();
    int enter_dive();
    int execute_dive();
    int should_return_home();
    int find_chase_target();
    void handle_cylinder_hit();
    void update_model_matrix();
};

typedef char DaBakubakuCSizeMustBe0x438[sizeof(daBakubaku_c) == 0x438 ? 1 : -1];

#endif
