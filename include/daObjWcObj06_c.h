#ifndef DAOBJWCOBJ06_C_H
#define DAOBJWCOBJ06_C_H

#include "types.h"

#ifdef __cplusplus

#include "daObjFloatBoard_c.h"

struct daObjWcObj06_c : daObjFloatBoard_c {
    int InitResources();

    virtual ~daObjWcObj06_c() {}
};

typedef char daObjWcObj06_c_size_must_be_0x348[sizeof(daObjWcObj06_c) == 0x348 ? 1 : -1];

#endif

#endif
