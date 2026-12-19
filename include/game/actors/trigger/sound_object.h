#ifndef DASOUNDOBJ_C_H
#define DASOUNDOBJ_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"

struct daSoundObj_c : dActor_c {
    s32 m_sound_id;
    s32 m_volume;
    u16 m_counter;
    u16 m_counter_limit;
    bool m_loop;
    u8 pad_0e1[0x3];

    virtual ~daSoundObj_c()
    { }

    virtual int init_resources();
    virtual int Behavior();
};

typedef char DaSoundObjCSizeMustBe0xe4[sizeof(daSoundObj_c) == 0xe4 ? 1 : -1];

#endif
