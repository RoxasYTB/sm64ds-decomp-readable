#ifndef DAKINOPIO_C_H
#define DAKINOPIO_C_H

#include "base_types.h"

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/math/matrix_types.h"

struct daPly_c;

struct daKinopio_c : dActor_c {
    typedef void (daKinopio_c::*state_func)();

    struct MachineState {
        state_func m_init_slot;
        state_func main;
        const char* name;
    };

    dCcAc_c m_collider;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    Mat4x3 m_cap_transform;
    Mat4x3 m_shadow_transform;
    u32 m_cap_unique_id;
    daPly_c* m_talk_player;
    s32 m_state;
    s16 m_head_yaw;
    s16 m_head_yaw_target;
    s16 m_head_pitch;
    s16 m_head_pitch_target;
    u16 mMessageID;
    u8 m_talk_finished;
    u8 m_variant;
    u8 mStarID;
    u8 m_opacity;
    u8 m_target_opacity;
    u8 m_star_req_index;

    virtual ~daKinopio_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    int get_message_id();
    void st_talk_main();
    void st_talk_init();
    void st_idle_main();
    void st_idle_init();
    void set_state(s32 state);
    void run_state();
    void update_model_pose();
};

typedef char DaKinopioCStateSizeMustBe0x14[sizeof(daKinopio_c::MachineState) == 0x14 ? 1 : -1];

typedef char DaKinopioCSizeMustBe0x210[sizeof(struct daKinopio_c) == 0x210 ? 1 : -1];

#endif
