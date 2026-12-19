#ifndef DAOWL_C_H
#define DAOWL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daOwl_c : dEnemyBase_c {
    struct MachineState {
        int (daOwl_c::*m_enter)();
        int (daOwl_c::*m_main)();
    };

    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    Mat4x3 m_shadow_mat;
    MachineState* m_current_state;
    struct daPly_c* m_rider;
    struct daPly_c* m_talk_target;
    u8 m_talk_state;
    u8 pad_3d5[3];
    FxVec3 m_anchor;
    u8 m_opacity;
    u8 pad_3e5[3];
    s32 m_owl_scratch;
    s16 m_wander_angle_y;
    u8 pad_3ee[2];
    fx32 m_anim_speed;
    u32 m_sound_handle;

    virtual ~daOwl_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void try_pick_up_rider();
    int update_return();
    int enter_return();
    int update_carrying();
    int enter_carrying();
    int update_hover();
    int enter_hover();
    int update_talk();
    int enter_talk();
    int update_dormant();
    int enter_dormant();
    int change_state(MachineState* state);
    void update_model_transform();
    void follow_rider_matrix();
};

typedef char DaOwlCSizeMustBe0x3f8[sizeof(daOwl_c) == 0x3f8 ? 1 : -1];

#endif
