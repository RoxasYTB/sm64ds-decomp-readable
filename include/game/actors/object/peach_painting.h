#ifndef DAOBJC1PEACH_C_H
#define DAOBJC1PEACH_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

struct daObjC1Peach_c : dActor_c {
    dExtSimpleModel_c m_model;
    u8 m_opacity;
    u8 pad_125[3];

    virtual ~daObjC1Peach_c() {}

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_model_transform();
};

typedef char DaObjC1PeachCSizeMustBe0x128[
    sizeof(daObjC1Peach_c) == 0x128 ? 1 : -1];

#endif
