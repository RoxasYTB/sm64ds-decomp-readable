#ifndef DAOBJCLOCK_C_H
#define DAOBJCLOCK_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

#ifdef __cplusplus

struct daObjClock_c : dActor_c {
    dExtSimpleModel_c m_model;
    u8 m_hand_index;
    u8 pad_125[0x3];

    virtual ~daObjClock_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_model_transform();
};

typedef char DaObjClockCSizeMustBe0x128[sizeof(daObjClock_c) == 0x128 ? 1 : -1];

#endif

#endif
