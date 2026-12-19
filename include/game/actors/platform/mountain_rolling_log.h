#ifndef DAOBJHMMARUTA_C_H
#define DAOBJHMMARUTA_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/rolling_log.h"

struct daObjHmMaruta_c : daObjMaruta_c {
    virtual ~daObjHmMaruta_c()
    { }

    int Behavior();
    int cleanup_resources();
    int init_resources();
};

typedef char DaObjHmMarutaCSizeMustBe0x344[sizeof(daObjHmMaruta_c) == 0x344 ? 1 : -1];

#endif

#endif
