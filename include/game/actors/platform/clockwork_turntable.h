#ifndef DAOBJCTKAITENDAI_C_H
#define DAOBJCTKAITENDAI_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtKaitendai_c : dBgActor_c {
    u8 m_variant;
    u8 pad_31f[0x1];
    s32 m_ground_y;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;

    int cleanup_resources();
    int init_resources();
    int behavior();
    int render();

    void update_shadow();

    virtual ~daObjCtKaitendai_c()
    { }
};

typedef char DaObjCtKaitendaiCSizeMustBe0x37c[sizeof(daObjCtKaitendai_c) == 0x37c ? 1 : -1];

#endif

#endif
