#ifndef DAOBJKUMO_C_H
#define DAOBJKUMO_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

struct daObjKumo_c : dActor_c {
    dExtSimpleModel_c m_model;

    virtual ~daObjKumo_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void update_model_matrix();
};

typedef char DaObjKumoCSizeMustBe0x124[sizeof(daObjKumo_c) == 0x124 ? 1 : -1];

#endif
