#ifndef DAOBJCTMECHA11_C_H
#define DAOBJCTMECHA11_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha11_c : dBgActor_c {
    s8 m_rand_direction;
    u8 pad_31f;
    u16 m_rand_timer;
    u16 m_rand_frames;
    s32 m_floor_pos_y;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;

    virtual ~daObjCtMecha11_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void update_shadow();
    void update_model();
};

typedef char DaObjCtMecha11CSizeMustBe0x380[sizeof(daObjCtMecha11_c) == 0x380 ? 1 : -1];

#endif
