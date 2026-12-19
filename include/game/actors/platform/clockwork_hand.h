#ifndef DAOBJCTMECHA10_C_H
#define DAOBJCTMECHA10_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjCtMecha10_c : dBgActor_c {
    u16 m_step_timer;
    u16 m_dir_timer;
    s16 m_target_angle_y;
    s16 m_angle_y_step;
    s16 m_unused_angle_y_step;
    u8 pad_328[0x4];
    s32 m_rotation_state;

    virtual ~daObjCtMecha10_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();
};

typedef char DaObjCtMecha10CSizeMustBe0x330[sizeof(daObjCtMecha10_c) == 0x330 ? 1 : -1];

#endif
