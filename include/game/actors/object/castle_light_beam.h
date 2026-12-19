#ifndef DAOBJC1HIKARI_C_H
#define DAOBJC1HIKARI_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjC1Hikari_c : dActor_c {
    dExtSimpleModel_c mModel;
    dCcAcPos_c mCylinder;
    daPly_c *mTalkPlayer;
    u16 mSoundTimers[2];

    virtual ~daObjC1Hikari_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelTransform();
};

typedef char daObjC1Hikari_c_size_must_be_0x16c[
    sizeof(daObjC1Hikari_c) == 0x16c ? 1 : -1];

#endif
