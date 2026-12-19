#ifndef DACNN_C_H
#define DACNN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"

struct daPly_c;

struct daCnn_c : dActor_c {
    dExtSimpleModel_c m_model;
    dCcAc_c md_cc_ac_c;
    daPly_c* m_player;
    Vector3 m_spawn_pos;
    Vector3 m_muzzle_pos;
    s32 m_timer;
    s16 m_target_pitch;
    s16 m_target_angle_y;
    s16 m_home_angle_y;
    u8 pad_17e[0x2];
    s32 m_state;
    u8 m_variant;
    u8 m_load_step;
    u8 pad_186[0x2];
    s32 m_recoil;
    s32 m_recoil_speed;
    u8 pad_190[0x4];
    s32 m_barrel_rest_y;

    virtual ~daCnn_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_model();
    void state_load();
    void state_wait_for_rider();
    void state_fire();
    void state_aim();
    void pick_next_aim();
};

typedef char DaCnnCSizeMustBe0x198[sizeof(daCnn_c) == 0x198 ? 1 : -1];

#endif
