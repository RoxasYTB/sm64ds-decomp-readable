#ifndef DAOBJCTMECHA08_C_H
#define DAOBJCTMECHA08_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjCtMecha08_c : dBgActor_c {
    u8  pad_31e[0x2];

    Vector3 mHomePos;
    u16 mMoveTimer;
    u8 mMoveDir;

    virtual ~daObjCtMecha08_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
};

typedef char daObjCtMecha08_c_size_must_be_0x330[sizeof(daObjCtMecha08_c) == 0x330 ? 1 : -1];

#endif
