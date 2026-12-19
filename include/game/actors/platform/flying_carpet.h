#ifndef DAOBJRCCARPET_C_H
#define DAOBJRCCARPET_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/path_platform.h"
#include "engine/model/model_animated.h"

struct daObjRcCarpet_c : dPathLiftActor_c {
    dExtAnmModel_c m_anm_model;
    u8 pad_4b4[0x8];

    s32 m_ride_dip_y;

    virtual ~daObjRcCarpet_c()
    { }

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void update_model_transform();

    void update_clsn_transform();
};

typedef char DaObjRcCarpetCSizeMustBe0x4c0[sizeof(daObjRcCarpet_c) == 0x4c0 ? 1 : -1];

#endif

#endif
