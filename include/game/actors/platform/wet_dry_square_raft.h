#ifndef DAOBJWCOBJ01_C_H
#define DAOBJWCOBJ01_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/floating_board.h"

struct daObjWcObj01_c : daObjFloatBoard_c {
    int init_resources();

    virtual ~daObjWcObj01_c()
    { }
};

typedef char DaObjWcObj01CSizeMustBe0x348[sizeof(daObjWcObj01_c) == 0x348 ? 1 : -1];

#endif

#endif
