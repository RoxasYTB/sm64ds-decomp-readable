#ifndef DASLDMNG_C_H
#define DASLDMNG_C_H

#include "game/actor/game_actor.h"

struct daSldMng_c : dActor_c {
    u16 m_kill_timer;
    u8 m_state;
    u8 pad_0d7;

    virtual int init_resources();
    virtual int Behavior();

    virtual ~daSldMng_c() {}
};

typedef char DaSldMngCSizeMustBe0xd8[
    sizeof(daSldMng_c) == 0xd8 ? 1 : -1];

#endif
