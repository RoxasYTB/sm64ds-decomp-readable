#ifndef DAOBJC1HIKARI_C_H
#define DAOBJC1HIKARI_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjC1Hikari_c : dActor_c {
    dExtSimpleModel_c m_model;
    dCcAcPos_c m_cylinder;
    daPly_c* m_talk_player;
    u16 m_sound_timers[2];

    virtual ~daObjC1Hikari_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_model_transform();
};

typedef char DaObjC1HikariCSizeMustBe0x16c[sizeof(daObjC1Hikari_c) == 0x16c ? 1 : -1];

#endif
