#ifndef DADGR_C_H
#define DADGR_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/model/model_simple.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daDgr_c : dBgActor_c {
    s32 m_base_pos_y;
    s16 m_angle_x_speed;
    u16 m_phase_timer;
    s8 m_roll_stage;
    u8 m_roll_dir;
    u8 pad_32a[0x2];
    u32 m_dust_particle1;
    u32 m_dust_particle2;

    virtual ~daDgr_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    int enable_clsn_near_egg();
    void update_clsn_matrix();
    void update_model_matrix();
};

typedef char DaDgrCSizeMustBe0x334[sizeof(daDgr_c) == 0x334 ? 1 : -1];

#endif

#endif
