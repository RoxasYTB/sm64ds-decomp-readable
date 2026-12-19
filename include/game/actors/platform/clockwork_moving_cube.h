#ifndef DAOBJCTMECHA08_C_H
#define DAOBJCTMECHA08_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjCtMecha08_c : dBgActor_c {
    u8 pad_31e[0x2];

    Vector3 m_home_pos;
    u16 m_move_timer;
    u8 m_move_dir;

    virtual ~daObjCtMecha08_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();
};

typedef char DaObjCtMecha08CSizeMustBe0x330[sizeof(daObjCtMecha08_c) == 0x330 ? 1 : -1];

#endif
