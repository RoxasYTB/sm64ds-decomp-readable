#ifndef DAPROPELLER_HEYHO_C_H
#define DAPROPELLER_HEYHO_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daPropeller_Heyho_c : dEnemyBase_c {
    struct State {
        int  (daPropeller_Heyho_c::*m_init)();
        void (daPropeller_Heyho_c::*m_main)();
    };

    dCcAc_c           md_cc_ac_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c                  m_shadow_model;

    Matrix4x3 m_shadow_matrix;
    State                       *m_current_state;

    union {
        struct {
            s32 m_home_pos_x, m_home_pos_y, m_home_pos_z;
        };
        Vector3 m_home_pos;
    };

    u16                          m_cooldown;
    u8  pad_3ce[0x2];

    u32                          m_particle0;
    u32                          m_particle1;

    s32                          m_state_step;

    s32                          m_hit_during_attack;

    s32                          m_can_spit_fire;
    u8  pad_3e4[0x2];

    s16                          m_target_ang_y;

    virtual ~daPropeller_Heyho_c() {}

    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int st_fire_main();
    int st_settle_main();
    int st_dive_main();
    void update_model_and_shadow();
    int st_wander_init();
    int st_wander_main();
    int st_chase_init();
    int st_chase_main();
    int st_dive_init();
    int st_settle_init();
    int st_fire_init();
    short st_knocked_init();
    int st_knocked_main();
    void handle_contact();
    void defeat_into_coins();
};

typedef char DaPropellerHeyhoCStateSizeMustBe0x10[
    sizeof(daPropeller_Heyho_c::State) == 0x10 ? 1 : -1];
typedef char DaPropellerHeyhoCSizeMustBe0x3e8[
    sizeof(daPropeller_Heyho_c) == 0x3e8 ? 1 : -1];

#endif
