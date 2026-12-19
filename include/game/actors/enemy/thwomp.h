#ifndef DADSN_C_H
#define DADSN_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/enemy/thwomp_base.h"

struct daDsn_c : daDsnBase_c {
    u16 m_hold_timer;
    u8 m_triggered;

    virtual ~daDsn_c()
    { }

    int behavior();
    int init_resources();

    virtual void on_hit_by_mega_char(daPly_c& player);
    virtual int on_aimed_at_with_egg();
};

typedef char DaDsnCSizeMustBe0x3a4[sizeof(daDsn_c) == 0x3a4 ? 1 : -1];

#endif

#endif
