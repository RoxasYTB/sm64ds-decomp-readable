#ifndef DACHAIR_C_H
#define DACHAIR_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daChair_c : dActor_c {
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    Mat4x3 m_shadow_mat;
    dCcAcPos_c m_cylinder;
    dBgCh_Actr m_with_mesh_clsn;

    s32 m_state;
    u32 mTargetID;
    FxVec3 m_home_pos;
    FxVec3 m_clsn_offset;
    s16 m_state_value0;
    s16 m_state_value1;
    s16 m_state_value2;
    u16 m_state_timer;
    u16 m_action_timer;
    s16 m_target_angle;
    s16* m_tracked_angle;

    virtual ~daChair_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void update_init();
    void update_wait();
    void update_launch();
    void update_tip_over();

    int approach_state_value(
            s16* value, s16* velocity, s32 target, s16 threshold, s16 acceleration, s16 multiplier
    );
    void smash_apart();
    void update_model();
};

typedef char DaChairCSizeMustBe0x3a8[sizeof(daChair_c) == 0x3a8 ? 1 : -1];

#endif
