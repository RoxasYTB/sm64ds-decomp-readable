#ifndef DAEYKN_C_H
#define DAEYKN_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_texture_pattern.h"

struct daEykn_c : dActor_c {
#ifdef __cplusplus
    struct MachineState;
#endif

    dExtAnmModel_c m_anm_model;

    dExtAnmTexPat_c m_texture_sequence;

    dExtShadowModel_c m_shadow_model;

    dCcAcPos_c md_cc_ac_pos_c;
    Mat4x3 m_shadow_mat;
    const MachineState* m_state;
    s32 mStateID;
    daPly_c* m_target;

    s32 m_scale;
    s32 m_circle_angle;
    s32 m_death_spin_angle;
    s32 m_wobble_amp;
    s32 m_shadow_height;
    u32 mParticleID0;
    u32 mParticleID1;
    s16 m_turn_ref_angle_y;
    s16 m_death_spin_speed;
    u16 m_wobble_phase;
    u8 m_unused_timer;
    u8 m_shot_timer;
    u8 m_sub_state;
    u8 m_sub_timer;
    u8 m_circle_timer;
    s8 m_star_track_id;
#ifdef __cplusplus
    virtual ~daEykn_c();
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    int update_circling();
    int update_eye_anim();
    void reset_eye_anim();
    int start_eye_anim();
    void look_for_player();
    void check_attacks();
    void update_model_transform();
    int st_die_main();
    int st_die_init();
    int st_attack_main();
    int st_attack_init();
    int st_wait_main();
    int st_wait_init();
    void run_state();
    void run_state_init();
    void set_state(int state);

    typedef int (daEykn_c::*state_func)();
    struct MachineState {
        state_func m_init_slot;
        state_func exec;
    };
#endif
};

typedef char DaEyknCSizeMustBe0x218[sizeof(struct daEykn_c) == 0x218 ? 1 : -1];

#endif
