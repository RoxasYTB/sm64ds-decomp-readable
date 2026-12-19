#ifndef DADKK_C_H
#define DADKK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/enemy/thwomp_base.h"

struct daDkk_c : daDsnBase_c {
    virtual ~daDkk_c()
    { }

    int init_resources();
    int Behavior();
    int on_aimed_at_with_egg();

    int state_turn();
    void state_land_pause();
    void state_fall();
};

typedef char DaDkkCSizeMustBe0x3a0[sizeof(daDkk_c) == 0x3a0 ? 1 : -1];

#endif

#endif
