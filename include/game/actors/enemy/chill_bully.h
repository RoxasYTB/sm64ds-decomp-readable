#ifndef DAIDONKETU_C_H
#define DAIDONKETU_C_H

#include "base_types.h"
#include "game/actors/enemy/bully_base.h"

struct daIDonketu_c : daOts_c {
    u8 pad_398[0x62];

    u8 mStarIdx;

    s8 mStarSlot;

    virtual ~daIDonketu_c() {}

    int Behavior();
    int InitResources();
    virtual void UpdateRunState();
    virtual void UpdateDeathState();
};

typedef char daIDonketu_c_size_must_be_0x3fc[sizeof(daIDonketu_c) == 0x3fc ? 1 : -1];

#endif
