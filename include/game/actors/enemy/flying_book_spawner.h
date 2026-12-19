#ifndef DABOOKGEN_C_H
#define DABOOKGEN_C_H

#include "game/actor/game_actor.h"

struct daBookGen_c : dActor_c {
    u16 m_spawn_timer;
    u8  pad_0d6[0x2];

    virtual ~daBookGen_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
};

typedef char DaBookGenCSizeMustBe0xd8[
    sizeof(daBookGen_c) == 0xd8 ? 1 : -1];

#endif
