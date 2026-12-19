#ifndef DAOBJPATHLIFT_C_H
#define DAOBJPATHLIFT_C_H
#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/path_platform.h"
#include "engine/model/model_shadow.h"

struct daObjPathLift_c : dPathLiftActor_c {
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;
    u32 m_sound_handle;
    s32 m_ground_y;
    u8 m_timer;

    virtual ~daObjPathLift_c()
    { }

    int init_resources();
    int cleanup_resources();
    int behavior();
    int render();

    int update_model_matrix();

    void update_shadow();
};

typedef char DaObjPathLiftCSizeMustBe0x4b4[sizeof(daObjPathLift_c) == 0x4b4 ? 1 : -1];

#endif

#endif
