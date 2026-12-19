#ifndef DAOBJKANBAN_C_H
#define DAOBJKANBAN_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjKanban_c : dBgActor_c {
    u8  pad_31e[0x2];
    dCcAcPos_c mdCcAcPos_c;

    virtual ~daObjKanban_c();

    int CleanupResources();
    int InitResources();
    int Behavior();
    int Render();

    daPly_c *mTalkingPlayer;
    u8 mState;
    u8 pad_365;
    s16 mMessageID;
};

typedef char daObjKanban_c_size_must_be_0x368[sizeof(daObjKanban_c) == 0x368 ? 1 : -1];

#endif
