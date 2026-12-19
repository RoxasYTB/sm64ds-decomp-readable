#ifndef DABOOKGEN_C_H
#define DABOOKGEN_C_H

#include "game/actor/game_actor.h"

struct daBookGen_c : dActor_c {
    u16 mSpawnTimer;
    u8  pad_0d6[0x2];

    virtual ~daBookGen_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
};

typedef char daBookGen_c_size_must_be_0xd8[
    sizeof(daBookGen_c) == 0xd8 ? 1 : -1];

#endif
