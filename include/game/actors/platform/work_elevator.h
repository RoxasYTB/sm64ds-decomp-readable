#ifndef DAOBJCVNEWSLIFT_C_H
#define DAOBJCVNEWSLIFT_C_H
#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/math/quaternion_ops.h"

struct daObjCvNewsLift_c : dBgActor_c {
    dExtSimpleModel_c m_platform_models[4];
    Matrix4x3 m_platform_mats[4];
    dBgW_KcMbg m_platform_colliders[4];
    Vector3 m_home_pos;
    Quaternion m_rotation;
    Quaternion m_target_rotation;
    s32 m_ground_y;
    u32 m_motor_sound;
    u16 m_reset_timer;
    u16 m_wobble_phase;
    u16 m_wobble_timer;
    s8 m_lowered_platform;
    s8 m_prev_lowered_platform;
    u8 m_tilt_hold_timer;
    u8 m_bumped;
    u8 m_player_on_mesh;
    u8 pad_c7f;

    virtual ~daObjCvNewsLift_c()
    { }
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_clsn_transforms();
    void update_model_transforms();
    void on_platform3_ride(dActor_c* player);
    void on_platform2_ride(dActor_c* player);
    void on_platform1_ride(dActor_c* player);
    void on_platform0_ride(dActor_c* player);
    void on_main_mesh_ride(dActor_c* player);

    static void platform3_callback(dBgW* clsn, dActor_c* owner, dActor_c* other);
    static void platform2_callback(dBgW* clsn, dActor_c* owner, dActor_c* other);
    static void platform1_callback(dBgW* clsn, dActor_c* owner, dActor_c* other);
    static void platform0_callback(dBgW* clsn, dActor_c* owner, dActor_c* other);
    static void main_mesh_callback(dBgW* clsn, dActor_c* owner, dActor_c* other);
};

typedef char DaObjCvNewsLiftCSizeMustBe0xc80[sizeof(struct daObjCvNewsLift_c) == 0xc80 ? 1 : -1];

#endif
