#ifndef DADOSSY_C_H
#define DADOSSY_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/math/vector3_s16.h"

struct daDossyCap_c;

struct DorrieBackPlatform {
    Mat4x3 m_clsn_next_mat;
    dBgW_KcMbg m_clsn;

    ShortVec3 m_rot;

    DorrieBackPlatform();
    ~DorrieBackPlatform();
};

typedef char DorriePlatformSizeMustBe0x200[sizeof(DorrieBackPlatform) == 0x200 ? 1 : -1];

struct daDossy_c : dActor_c {
    daDossyCap_c* m_cap;
    FxVec3 m_cap_pos;
    s16 m_head_rot_x;

    u16 m_ride_cooldown;
    u8 m_has_cap;
    u8 pad_0e9[0x3];
    dExtAnmModel_c m_anm_model;
    DorrieBackPlatform m_platforms[7];
    dBgCh_Actr m_with_mesh_clsn;
    dCcAc_c m_cyl_clsn1;
    dCcAcPos_c m_cyl_clsn2;
    FxVec3 m_home_pos;
    dActor_c* m_clsn_player;
    dActor_c* m_rider;
    FxVec3 m_spawn_pos;
    s32 m_dist_to_center;
    s16 m_ang_to_center;
    s16 m_ang_vel_y;
    s32 m_push_down_height;
    s32 m_sink_height;
    u8 m_state_state;
    u8 pad_11b1;
    u16 m_state_timer;
    u8 m_state;
    u8 m_clsn_state;
    u8 pad_11b6[0x2];

    virtual ~daDossy_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    int update_platform_clsn();

    void update_head_up();
    void update_head_down();
    void update_swim();

    void update_platform_matrices();
    void update_model_matrix();

    void on_head_stood_on(dActor_c* other);
    void on_body_stood_on(dActor_c* other);
    static void body_stood_on_callback(dBgW* collider, dActor_c* owner, dActor_c* other);
    static void head_stood_on_callback(dBgW* collider, dActor_c* owner, dActor_c* other);
};

typedef char DaDossyCSizeMustBe0x11b8[sizeof(daDossy_c) == 0x11b8 ? 1 : -1];

#endif
