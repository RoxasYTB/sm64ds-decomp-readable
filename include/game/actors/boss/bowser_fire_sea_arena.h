#ifndef DAKPA2BG_C_H
#define DAKPA2BG_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daKpa2Bg_c : dBgActor_c {
    s16 m_angle_x_speed;
    s16 m_angle_y_speed;
    s16 m_angle_z_speed;
    dExtSimpleModel_c m_model2;
    dBgW_KcMbg m_moving_mesh_collider2;
    u8 pad_53c[0x30];
    s32 m_sound_handle;

    virtual ~daKpa2Bg_c();

    virtual int Behavior();
    virtual int cleanup_resources();
    virtual int init_resources();
    virtual int Render();

    void play_tilt_sound();
    void update_clsn_matrix();
    void update_model_matrix();
};

typedef char DaKpa2BgCSizeMustBe0x570[sizeof(daKpa2Bg_c) == 0x570 ? 1 : -1];

#endif
