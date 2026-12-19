#ifndef DABOOK_C_H
#define DABOOK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daBook_c : dEnemyBase_c {
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c                  m_shadow_model;

    Matrix4x3                    m_shadow_mat;
    dCcAcPos_c    md_cc_ac_pos_c;
    dBgCh_Actr                 m_with_mesh_clsn;

    u32                          m_linked_actor_id;

    daPly_c *m_touched_player;
    s32                          m_kind;
    s32                          m_state;
    s32                          m_saved_state;

    s32                          m_home_pos_x;
    s32                          m_home_pos_y;
    s32                          m_home_pos_z;
    Vector3                      m_clsn_offset;

    s16                          m_aim_pitch;
    s16                          m_aim_yaw;
    s16                          m_aim_roll;
    u8  pad_44a[0x2];

    s32                          m_uniform_scale;

    u8 m_uses_anm_model;
    u8  pad_451[0x3];

    virtual ~daBook_c();

    virtual s32   on_yoshi_try_eat();
    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void aim_at_player();
    void spawn_shoot_book();
    int check_attacks();
    int get_hit_type();
    void update_switch_book();
    void state_yoshi_skid();
    void state_spawned();
    void state_fly();
    void state_wind_up();
    void state_tilt_back();
    void state_wait();
    void update_flying_book();
    void die();
    void update_model_matrix();

    enum Kind {
        KIND_FLYING_BOOK = 0,
        KIND_SWITCH_BOOK = 1
    };

    enum State {
        STATE_WAIT = 0,
        STATE_TILT_BACK = 1,
        STATE_WIND_UP = 2,
        STATE_FLY = 3,
        STATE_SPAWNED = 4,
        STATE_YOSHI_SKID = 5,
        STATE_SWITCH_WAIT = 6,
        STATE_SWITCH_RETRACT = 7,
        STATE_SWITCH_READY = 8,
        STATE_SWITCH_PUSH = 9,
        STATE_SWITCH_DONE = 10
    };
};

typedef char DaBookCSizeMustBe0x454[sizeof(daBook_c) == 0x454 ? 1 : -1];

#endif
