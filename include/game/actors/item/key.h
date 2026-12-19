#ifndef DAOBJKEY_C_H
#define DAOBJKEY_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjKey_c : dEnemyBase_c {
    daPly_c *m_player;
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3   m_shadow_matrix;
    dCcAcPos_c  md_cc_ac_pos_c;
    dBgCh_Actr  m_with_mesh_clsn;
    Vector3     m_home_pos;
    Vector3     m_jump_target;
    Vector3     m_cam_look_at;
    s16         m_spin_speed;
    u8          m_step;
    u8          m_bounce_count;
    s32         m_state;
    s32         m_anim_id;
    Vector3     m_saved_cam_look_at;
    Vector3     m_saved_cam_pos;
    u32         mParticleID[3];

    virtual ~daObjKey_c();

    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void state_fly_to_center();
    void state_star_jump();
    void state_drop();
    void update_model_transform();

    void aim_arc_to(Vector3 *target, int height);
    void set_collect_anim(int anim);
    void collect_last_key(daPly_c &player);
    void start_collect(daPly_c &player);
};

typedef char DaObjKeyCSizeMustBe0x470[sizeof(daObjKey_c) == 0x470 ? 1 : -1];

#endif
