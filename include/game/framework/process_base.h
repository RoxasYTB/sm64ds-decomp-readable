#ifndef DBASE_C_H
#define DBASE_C_H

#include "game/framework/process_root.h"

struct dBase_c : fBase_c {
    virtual ~dBase_c() {}

    virtual void AfterInitResources(u32 vfSuccess);

    static fBase_c *Spawn(u32 actorID, fBase_c *parent, int a, int b);
};

typedef char dBase_c_size_must_be_0x50[sizeof(dBase_c) == 0x50 ? 1 : -1];

#endif
