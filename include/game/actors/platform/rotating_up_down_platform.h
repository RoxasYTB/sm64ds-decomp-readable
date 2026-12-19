#ifndef DAOBJROTATEUPDOWNLIFT_C_H
#define DAOBJROTATEUPDOWNLIFT_C_H
#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct VariantWords {
    s32 v[3];
};

struct daObjRotateUpdownLift_c : dBgActor_c {
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;
    s32 m_sound_handle;
    s32 m_ground_y;
    s16 m_spawn_angle_x;
    s16 m_spawn_angle_y;
    s16 m_spawn_angle_z;
    u8  pad_386[0x2];
    Vector3 m_base_pos;
    u8  m_waypoint_index;
    u8  m_variant;
    u8  pad_396[0x2];

    daObjRotateUpdownLift_c *m_platform0;
    daObjRotateUpdownLift_c *m_platform1;
    u8  m_is_dead;
    u8  pad_3a1[0x1];
    s16 m_pitch_base;
    s16 m_pitch_step;
    u8  pad_3a6[0x2];

    virtual ~daObjRotateUpdownLift_c();

    virtual void kill();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void reset_to_home();
    void update_shadow_and_clip();
    void write_model_matrix();

    void on_hit_by_mega_char(daPly_c &player);
};

typedef char DaObjRotateUpdownLiftCSizeMustBe0x3a8[sizeof(daObjRotateUpdownLift_c) == 0x3a8 ? 1 : -1];

#endif
