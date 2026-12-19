#ifndef DAOBJFM_BATTAN_C_H
#define DAOBJFM_BATTAN_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjFm_Battan_c : dBgActor_c {
    s16 m_ang_vel_x;
    u16 m_state_timer;
    u8 m_state;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;

    virtual ~daObjFm_Battan_c() {}
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

private:

    void update_shadow();
    void update_model_transform();
};

typedef char DaObjFmBattanCSizeMustBe0x37c[
    sizeof(daObjFm_Battan_c) == 0x37c ? 1 : -1];

#endif
