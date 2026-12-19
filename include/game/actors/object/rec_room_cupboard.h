#ifndef DAOBJCLOSET_C_H
#define DAOBJCLOSET_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjCloset_c : dActor_c {
    dCcAcPos_c mColliders[5];

    daPly_c *mTalkingPlayer;

    u8 mSoundStarted;
    u8 pad_219[0x1];

    u16 mMessageID;

    virtual ~daObjCloset_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
};

typedef char daObjCloset_c_size_must_be_0x21c[sizeof(daObjCloset_c) == 0x21c ? 1 : -1];

#endif
