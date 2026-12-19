#ifndef DAOBJBK_BOTAOSI_C_H
#define DAOBJBK_BOTAOSI_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjBk_Botaosi_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;

    Vector3 m_front_pos;
    s32 m_front_floor_y;
    s32 m_original_pos_y;
    s32 m_jump_speed;
    s16 m_wobble_ang;
    s16 m_fall_ang_vel;
    s16 m_wobble_timer;
    s8 m_knock_dir;
    u8 m_state;

    u8 pad_398[0x4];

    virtual ~daObjBk_Botaosi_c();

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void handle_hit(dActor_c *other);
    void update_shadow();
    void update_model_matrix();

    virtual void on_attacked2(dActor_c &other);
    virtual void on_kicked(dActor_c &other);
    virtual void on_hit_by_mega_char(daPly_c &player);
};

typedef char DaObjBkBotaosiCSizeMustBe0x39c[sizeof(daObjBk_Botaosi_c) == 0x39c ? 1 : -1];

#endif
