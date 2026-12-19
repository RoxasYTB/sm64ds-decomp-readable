#ifndef DAOBJKM1_KURUMA_C_H
#define DAOBJKM1_KURUMA_C_H

#include "base_types.h"
#include "game/actors/platform/rickshaw.h"

struct daObjKm1_Kuruma_c : daObjKuruma_c {
    virtual ~daObjKm1_Kuruma_c()
    { }
    int cleanup_resources();
    int init_resources();
};

typedef char DaObjKm1KurumaCSizeMustBe0x320[sizeof(daObjKm1_Kuruma_c) == 0x320 ? 1 : -1];

#endif
