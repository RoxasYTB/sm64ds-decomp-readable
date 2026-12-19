#ifndef DAGROCK_C_H
#define DAGROCK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daGrock_c : dEnemyBase_c {
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mtx;
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;

    u32 m_spawner_id;

    s32 m_roll_sound_id;
    u8 pad_3bc[0x2];
    u8 m_type;

    u8 m_spawn_count;

    s8 m_track_star_id;

    u8 mStarID;

    u8 m_star_rock_out;
    u8 pad_3c3[0x1];

    s32 m_dust_particle_id;

    virtual ~daGrock_c();

    virtual s32 on_aimed_at_with_egg();

    int Behavior();
    int init_resources();
    int Render();
    int cleanup_resources();

    void spawn_star();
    void update_model_transform();
    void handle_cylinder_hit();
    void handle_mesh_collision();
    void apply_gravity_and_move();
};

typedef char DaGrockCSizeMustBe0x3c8[sizeof(daGrock_c) == 0x3c8 ? 1 : -1];

#endif
