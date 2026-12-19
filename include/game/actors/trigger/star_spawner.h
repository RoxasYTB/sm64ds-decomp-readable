#ifndef DASCRE_C_H
#define DASCRE_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"

struct daSCre_c : dActor_c {
    virtual ~daSCre_c()
    { }
    virtual s32 behavior();
};

typedef char DaSCreCSizeMustBe0xd4[sizeof(daSCre_c) == 0xd4 ? 1 : -1];

#endif
