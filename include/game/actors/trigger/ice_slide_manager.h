#ifndef DASLDMNG_C_H
#define DASLDMNG_C_H

#include "game/actor/game_actor.h"

struct daSldMng_c : dActor_c {
    u16 mKillTimer;
    u8 mState;
    u8 pad_0d7;

    virtual int InitResources();
    virtual int Behavior();

    virtual ~daSldMng_c() {}
};

typedef char daSldMng_c_size_must_be_0xd8[
    sizeof(daSldMng_c) == 0xd8 ? 1 : -1];

#endif
