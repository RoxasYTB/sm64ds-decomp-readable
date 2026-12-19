#ifndef DAOBJBK_LIFT_C_H
#define DAOBJBK_LIFT_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjBk_Lift_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;
    s32 m_floor_pos_y;
    s32 m_min_pos_y;
    s32 m_max_pos_y;
    s32 m_shadow_offset_x;
    s32 m_shadow_offset_y;
    s32 m_sound_id;
    u8 m_move_timer;
    u8 m_just_stepped_on;
    u8 m_move;

    virtual ~daObjBk_Lift_c()
    { }

    int init_resources();
    int cleanup_resources();
    int behavior();
    int render();
    void update_shadow();
    static void StoodOnCallback(dBgW*, dActor_c*, dActor_c*);
    void on_stood_on(dActor_c*);
    virtual void on_hit_by_mega_char(daPly_c& player);

    virtual void kill();
};

typedef char DaObjBkLiftCSizeMustBe0x394[sizeof(daObjBk_Lift_c) == 0x394 ? 1 : -1];

#endif
