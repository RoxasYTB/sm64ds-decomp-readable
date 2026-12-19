#ifndef DAOBJKI_ITA_C_H
#define DAOBJKI_ITA_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/floating_board.h"

struct daObjKi_Ita_c : daObjFloatBoard_c {
    int InitResources();

    virtual ~daObjKi_Ita_c() {}
};

typedef char daObjKi_Ita_c_size_must_be_0x348[sizeof(daObjKi_Ita_c) == 0x348 ? 1 : -1];

#endif

#endif
