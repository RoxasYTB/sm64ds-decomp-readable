#ifndef DBASE_C_H
#define DBASE_C_H

#include "game/framework/process_root.h"

struct dBase_c : fBase_c {
    virtual ~dBase_c()
    { }

    virtual void after_init_resources(u32 vf_success);

    static fBase_c* spawn(u32 actor_id_value, fBase_c* parent, int a, int b);
};

typedef char DBaseCSizeMustBe0x50[sizeof(dBase_c) == 0x50 ? 1 : -1];

#endif
