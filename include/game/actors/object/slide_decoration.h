#ifndef DAOBJHSBILLBOARD_C_H
#define DAOBJHSBILLBOARD_C_H

#include "engine/model/model_simple.h"
#include "game/actor/game_actor.h"

struct daObjHsBillboard_c : dActor_c {
    dExtSimpleModel_c m_model;
    u8 m_variant;

    virtual ~daObjHsBillboard_c()
    { }

    virtual int init_resources();
    virtual int render();
    virtual int cleanup_resources();

    void update_model_transform();
};

typedef char DaObjHsBillboardCSizeMustBe0x128[sizeof(daObjHsBillboard_c) == 0x128 ? 1 : -1];

#endif
