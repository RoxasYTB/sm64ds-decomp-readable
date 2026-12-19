#ifndef DAIBL_C_H
#define DAIBL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum DaIblKind {
    da_ibl_kind_spawner      = 0,
    da_ibl_kind_free_roll    = 1,
    da_ibl_kind_path_slope   = 2,
    da_ibl_kind_roll_off     = 3,
    da_ibl_kind_path_ramp    = 4
};

struct daIbl_c : dEnemyBase_c {
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c                  m_shadow_model;

    Matrix4x3 m_shadow_mtx;
    dCcAc_c           md_cc_ac_c;

    daIbl_c                     *m_dispenser;

    Vector3                      m_draw_scale;
    u8  pad_3b8[0x2];

    s16                          m_heading_to_node;
    u8  pad_3bc[0x4];

    s32                          m_min_spawn_dist;
    s32                          m_max_spawn_dist;

    s32                          m_kill_y;

    s32                          m_roll_sound_handle;

    u8                           m_variant;

    u8                           m_hit_wall;

    u8                           m_live_balls;
    u8  pad_3d3[0x1];
    s32                          m_num_path_nodes;
    s32                          m_path_node_index;

    Vector3 m_prev_node_pos;

    Vector3 m_next_node_pos;
    PathPtr                      m_path_ptr;

    virtual ~daIbl_c();

    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void check_contact();
    void update_wall_and_floor();
    void update_model_matrix();
    int advance_path();
    void path_behavior();
    void roll_off_behavior();
    void free_roll_behavior();
    void spawner_behavior();

    u32 get_param1() const;
};

typedef char DaIblCSizeMustBe0x3fc[sizeof(daIbl_c) == 0x3fc ? 1 : -1];

#endif
