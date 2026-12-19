#ifndef DAOBJDLPYRAMID_C_H
#define DAOBJDLPYRAMID_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct daObjDlPyramid_c : dBgActor_c {
    u8 pad_31e[0x2];

    dExtSimpleModel_c m_top_model;

    Matrix4x3 m_clsn_mat2;
    Vector3 m_home_pos;
    s32 m_spin_particle_id;
    s16 m_ang_vel_y;
    u16 m_state_timer;
    u16 m_sound_timer;
    u8 m_num_tags_triggered;
    u8 m_state;

    virtual ~daObjDlPyramid_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    void finish_descent();
    void descend();
    void update_clsn_matrix();
    void update_model_matrix();
};

typedef char DaObjDlPyramidCSizeMustBe0x3b8[sizeof(daObjDlPyramid_c) == 0x3b8 ? 1 : -1];

#endif
