#ifndef DAOBJCLOSET_C_H
#define DAOBJCLOSET_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjCloset_c : dActor_c {
    dCcAcPos_c m_colliders[5];

    daPly_c* m_talking_player;

    u8 m_sound_started;
    u8 pad_219[0x1];

    u16 mMessageID;

    virtual ~daObjCloset_c();
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
};

typedef char DaObjClosetCSizeMustBe0x21c[sizeof(daObjCloset_c) == 0x21c ? 1 : -1];

#endif
