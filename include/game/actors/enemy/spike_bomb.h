#ifndef DAKIRAI_C_H
#define DAKIRAI_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor_position.h"

#ifdef __cplusplus

#include "game/actor/game_actor.h"

struct daKirai_c : dActor_c {
    dExtSimpleModel_c m_model;
    dCcAcPos_c md_cc_ac_pos_c;
    u8 pad_164[0xc];
    s32 m_state_index;
    Vector3 m_home_pos;

    s32 m_home_horz_dist;
    s32 m_home_y_offset;

    u32 m_other_bomb_i_ds[8];
    s32 m_slot_index;
    u16 m_timer;
    u8 m_opacity;
    u8 pad_1af[0x1];

    virtual ~daKirai_c();

    int cleanup_resources();
    int Behavior();
    int init_resources();
    int Render();

    void disarm();
    int is_in_trigger_range(Vector3* pos);
    void explode();
    void update_model_transform();
    void rearm();
    void state_spent();
    void state_exploding();
    void state_swelling();
    void state_armed();
};

typedef char DaKiraiCSizeMustBe0x1b0[sizeof(daKirai_c) == 0x1b0 ? 1 : -1];

#endif

#endif
