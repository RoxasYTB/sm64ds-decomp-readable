#ifndef DAOBJCTMECHA05_C_H
#define DAOBJCTMECHA05_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha05_c : dBgActor_c {
    Vector3 m_home_pos;
    s32 m_travel;
    s32 m_prev_travel;
    u16 m_state_timer;
    u8 m_state;
    u8 pad_337[0x1];
    s32 m_ground_y;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_matrix;

    int cleanup_resources();
    int init_resources();
    int behavior();
    int render();

    void update_shadow();
    void reset_to_home();

    virtual ~daObjCtMecha05_c()
    { }
};

typedef char DaObjCtMecha05CSizeMustBe0x394[sizeof(daObjCtMecha05_c) == 0x394 ? 1 : -1];

#endif

#endif
