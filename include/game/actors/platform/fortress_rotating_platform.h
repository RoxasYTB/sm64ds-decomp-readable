#ifndef DAOBJBK_UKISIMA_C_H
#define DAOBJBK_UKISIMA_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjBk_Ukisima_c : daObjKaitendai_c {
    virtual ~daObjBk_Ukisima_c()
    { }
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjBkUkisimaCSizeMustBe0x320[sizeof(daObjBk_Ukisima_c) == 0x320 ? 1 : -1];

#endif
