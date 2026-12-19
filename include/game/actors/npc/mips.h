#ifndef DAMIP_C_H
#define DAMIP_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daMip_c : dEnemyBase_c {
    dCcAc_c           md_cc_ac_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;

    s32                          m_state;
    dExtShadowModel_c                  m_shadow_model1;
    Matrix4x3 m_shadow_mtx;
    dExtShadowModel_c                  m_shadow_model2;
    Matrix4x3 m_mirror_mtx;
    u8 pad_418[4];

    s32                          m_action_step;
    s32                          m_color_variant;
    s16                          m_target_ang_y;

    u8 m_catch_state;

    u8                           m_talk_state;

    u8                           m_is_disabled;

    u8                           m_is_glowing;

    u8                           m_eaten_timer;
    u8  pad_42b[0x1];
    Vector3 m_idle_pos;
    s32                          mPathId;
    s32                          m_rabbit_id;
    s32                          m_character_id;
    s32                          m_num_path_nodes;
    s32                          m_path_node_index;
    s32                          m_path_dir;
    u8  pad_450[0xc];
    daPly_c *m_talking_player;
    daPly_c *m_save_talk_player;
    s32                          m_floor_y;

    s32                          m_material_color;
    s32                          m_dust_particle;

    s32                          m_glow_particle;

    virtual ~daMip_c();

    virtual s32   on_yoshi_try_eat();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int  test_water_below();
    void update_grab();
    int  set_state(void *record);
    void update_matrix_and_shadow();
    void update_carried_matrix();
    void update_mirror_shadow();
    void render_mirror_image();

    int  state_startle_init();
    int  state_startle_main();
    int  state_flee_init();
    int  state_flee_main();
    int  state_save_talk_init();
    int  state_save_talk_main();
    int  state_rest_init();
    int  state_rest_main();
    int  state_caught_init();
    int  state_caught_main();
    int  state_released_init();
    int  state_released_main();
    int  state_idle_init();
    int  state_idle_main();
    int  state_talk_init();
    int  state_talk_main();
};

typedef char DaMipCSizeMustBe0x474[sizeof(daMip_c) == 0x474 ? 1 : -1];

#endif
