#ifndef DAC_JUGEM_C_H
#define DAC_JUGEM_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"

struct daC_Jugem_c : dEnemyBase_c {
    typedef int (daC_Jugem_c::*state_fn)();

    dExtAnmModel_c m_anm_model1;
    dExtAnmModel_c m_anm_model2;
    dExtAnmTexPat_c m_texture_sequence;
    state_fn                     *m_state;
    dExtShadowModel_c            m_shadow_model1;
    dExtShadowModel_c            m_shadow_model2;
    Matrix4x3 m_shadow_mat1;
    Matrix4x3 m_shadow_mat2;
    daPly_c *m_talk_player;
    Vector3 m_target;
    Vector3 m_cam_look;
    Vector3 m_cam_pos;
    s32                          m_timer;
    s32                          m_aux_counter;
    s32                          m_variant;
    s16                          m_saved_angle_y;
    u8                           pad_2d6[0x2];
    s32                          m_talk_step;
    u8                           m_hidden;
    u8                           pad_2dd[0x3];
    s32                          m_unused_approach_word;
    u32                          m_sfx_handle;

    virtual ~daC_Jugem_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int set_state(state_fn *record);

    int state_hover_init();
    int state_hover_main();
    int state_intro_init();
    int state_intro_main();
    int state_hidden_init();
    int state_hidden_main();
    int state_fly_to_player_init();
    int state_fly_to_player_main();
    int state_talk_init();
    int state_talk_main();
    int state_leave_init();
    int state_leave_main();
    int state_arrive_init();
    int state_arrive_main();
    int state_turn_init();
    int state_turn_main();
    int state_guide_init();
    int state_guide_main();
    int state_bob_init();
    int state_bob_main();
    int state_approach_init();
    int state_approach_main();

    void update_shadow();
    void update_shadow_player();
};

typedef char DaCJugemCSizeMustBe0x2e8[sizeof(daC_Jugem_c) == 0x2e8 ? 1 : -1];

#endif
