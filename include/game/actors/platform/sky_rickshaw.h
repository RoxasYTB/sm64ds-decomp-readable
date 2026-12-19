#ifndef DAOBJKM3_KURUMA_C_H
#define DAOBJKM3_KURUMA_C_H

#include "base_types.h"
#include "game/actors/platform/rickshaw.h"

struct daObjKm3_Kuruma_c : daObjKuruma_c {
    virtual ~daObjKm3_Kuruma_c()
    { }
    s32 cleanup_resources();
    s32 init_resources();
};

typedef char DaObjKm3KurumaCSizeMustBe0x320[sizeof(daObjKm3_Kuruma_c) == 0x320 ? 1 : -1];

#endif
