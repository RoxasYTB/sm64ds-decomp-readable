#ifndef DAWANWAN_C_H
#define DAWANWAN_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

struct daWanwan_c : dEnemyBase_c {
    dCcAcPos_c md_cc_ac_pos_c;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dExtSimpleModel_c m_link_models[7];
    dExtShadowModel_c m_link_shadows[7];

    Vector3 m_link_pos[7];

    Vector3 m_link_delta[7];
    u8  pad_5cc[4];
    s32 m_link_floor_y[6];
    u8  pad_5e8[4];

    Vector3 m_spawn_pos;
    s32 m_chain_extension;
    u16 m_action_timer;
    u16 m_secret_sound;
    s16 m_unused_angle;
    s16 m_target_ang_y;
    u8 m_release_step;
    u8 m_chain_broken;
    u8  pad_606[2];
    s32 m_stump_unique_id;
    s32 m_fence_unique_id;
    s32 m_state;
    u8  pad_614[4];
    s32 m_release_speed;
    u8 m_is_on_ground;
    u8  m_was_on_ground;

    virtual ~daWanwan_c() {}

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void state_wait_init();
    void state_wait_main();
    void state_walk_init();
    void state_walk_main();
    void state_attack_init();
    void state_attack_main();
    void state_escape_demo_init();
    void state_escape_demo_main();
    void state_bomb_damage_init();
    void state_bomb_damage_main();
    void state_giant_damage_init();
    void state_giant_damage_main();
    void set_state(int i);
    void update_state();

    int try_start_release_cutscene();
    void play_landing_effects();
    void restrict_to_chain();
    void handle_cylinder_hit();
    void update_chain_segments();
    void cap_chain_to_pivot();
    void pin_chain_to_head();
    void update_model_transform();
};

typedef char DaWanwanCSizeMustBe0x620[sizeof(daWanwan_c) == 0x620 ? 1 : -1];

#endif
