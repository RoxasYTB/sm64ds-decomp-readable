#ifndef DAOBJSHELL_C_H
#define DAOBJSHELL_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

#include "game/actor/game_actor.h"

struct daObjShell_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dCcAc_c mdCcAc_c;
    u8 mState;
    u8 pad_16d[0x1];
    u16 mStateTimer;
    u16 mShutTimer;

    virtual ~daObjShell_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelTransform();
};

typedef char daObjShell_c_size_must_be_0x174[sizeof(struct daObjShell_c) == 0x174 ? 1 : -1];

#endif
