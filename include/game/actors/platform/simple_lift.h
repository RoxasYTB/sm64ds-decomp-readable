#ifndef DAOBJSIMPLELIFT_C_H
#define DAOBJSIMPLELIFT_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSimpleLift_c : dBgActor_c {
    u8 m_pause_timer;
    u8  pad_31f[0x1];
    u16 m_move_timer;
    u8 m_variant;

    virtual ~daObjSimpleLift_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    Vector3 m_base_pos;
};

typedef char DaObjSimpleLiftCSizeMustBe0x330[sizeof(daObjSimpleLift_c) == 0x330 ? 1 : -1];

#endif
