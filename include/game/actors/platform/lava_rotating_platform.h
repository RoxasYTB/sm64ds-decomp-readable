#ifndef DAOBJFL_KOMA_D_C_H
#define DAOBJFL_KOMA_D_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/turntable.h"

struct daObjFl_Koma_D_c : daObjKaitendai_c {
    virtual ~daObjFl_Koma_D_c();

    virtual int cleanup_resources();
    virtual int init_resources();
};

typedef char DaObjFlKomaDCSizeMustBe0x320[sizeof(daObjFl_Koma_D_c) == 0x320 ? 1 : -1];

#endif

#endif
