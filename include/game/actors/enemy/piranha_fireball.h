#ifndef DAFPKNBALL_C_H
#define DAFPKNBALL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daFPknBall_c : dEnemyBase_c {
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;
    struct daPly_c *m_target_player;
    s32 m_target_speed;
    s32 m_distance_flown;
    s32 m_max_distance;
    s16 m_target_angle_y;
    u16 m_unused_angle;
    u8 pad_36c[0x1];
    u8 m_variant;
    u8 m_mirrored;
    u8 pad_36f[0x1];
    u32 m_trail_effect;
    void *m_spark_effect;

    virtual ~daFPknBall_c();

    virtual s32 on_yoshi_try_eat();

    int Behavior();
    int init_resources();
    int Render();

    void try_drop_coin();
    void try_drop_item();
    void update_visuals();
};

typedef char DaFPknBallCSizeMustBe0x378[sizeof(daFPknBall_c) == 0x378 ? 1 : -1];

#endif
