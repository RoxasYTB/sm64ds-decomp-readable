#ifndef DBGPC_H
#define DBGPC_H

#include "engine/collision/surface_attributes.h"

struct dBgPc {
    struct SurfaceInfo surface;

    dBgPc();
    ~dBgPc();
};

typedef char dBgPc_size_must_be_0x14[sizeof(struct dBgPc) == 0x14 ? 1 : -1];

#endif
