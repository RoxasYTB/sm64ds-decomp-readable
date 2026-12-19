#ifndef DAOBJFLMARUTA_C_H
#define DAOBJFLMARUTA_C_H

#include "types.h"

#ifdef __cplusplus

#include "daObjMaruta_c.h"

struct daObjFlMaruta_c : daObjMaruta_c {
    virtual ~daObjFlMaruta_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
};

typedef char daObjFlMaruta_c_size_must_be_0x344[sizeof(daObjFlMaruta_c) == 0x344 ? 1 : -1];

#endif

#endif
