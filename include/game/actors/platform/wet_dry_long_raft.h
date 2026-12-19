#ifndef DAOBJWCOBJ06_C_H
#define DAOBJWCOBJ06_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/floating_board.h"

struct daObjWcObj06_c : daObjFloatBoard_c {
    int init_resources();

    virtual ~daObjWcObj06_c()
    { }
};

typedef char DaObjWcObj06CSizeMustBe0x348[sizeof(daObjWcObj06_c) == 0x348 ? 1 : -1];

#endif

#endif
