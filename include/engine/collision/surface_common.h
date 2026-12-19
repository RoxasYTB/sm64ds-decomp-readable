#ifndef DBGPC_H
#define DBGPC_H

#include "engine/collision/surface_attributes.h"

struct dBgPc {
    struct SurfaceProps surface;

    dBgPc();
    ~dBgPc();
};

typedef char DBgPcSizeMustBe0x14[sizeof(struct dBgPc) == 0x14 ? 1 : -1];

#endif
