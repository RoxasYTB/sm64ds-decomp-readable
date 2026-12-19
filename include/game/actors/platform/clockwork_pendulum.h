#ifndef DAOBJCTMECHA03_C_H
#define DAOBJCTMECHA03_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha03_c : dBgActor_c {
    s16 m_swing_dir;
    s16 m_swing_accel;
    s16 m_swing_angle;
    s16 m_swing_speed;
    u16 m_sound_timer;
    u16 m_pause_timer;
    s32 m_ground_y;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;

    int cleanup_resources();
    int init_resources();
    int behavior();
    int render();

    void update_shadow();
    int update_model_matrix();

    virtual ~daObjCtMecha03_c()
    { }
};

typedef char DaObjCtMecha03CSizeMustBe0x388[sizeof(daObjCtMecha03_c) == 0x388 ? 1 : -1];

#endif

#endif
