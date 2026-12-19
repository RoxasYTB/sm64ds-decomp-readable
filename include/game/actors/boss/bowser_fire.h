#ifndef DAKPAFIRE_C_H
#define DAKPAFIRE_C_H
#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"

struct daKpaFire_c : dEnemyBase_c {
    dBgCh_Actr m_with_mesh_clsn;
    s32 m_kpa_unique_id;
    dCcAc_c md_cc_ac_c;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;
    s32 m_variant;
    s32 m_fire_scale;
    s32 m_ground_y;
    s32 m_shadow_radius_mul;
    s32 m_landed;
    s32 m_tick_count;
    u16 m_frame_count;
    u16 m_phase_offset;
    u8  m_sub_variant;
    u8  m_drops_shadow;
    u8  pad_37a[0x2];
    s32 m_particle_handle;
    s32 m_particle_handle2;
    s32 m_sound_handle;
    s32 m_sound_id;

    virtual ~daKpaFire_c();

    int init_resources();
    int cleanup_resources();
    int Render();
    int Behavior();

    void update_shadow();
    void update_ride_mouth();
    void end_burn_out();
    int frame_count_exceeds(unsigned int n);
    void burn_player();
    void init_fall();
    void init_toss_up();
    void apply_side_wobble();
    void update_fall_and_burn();
    void init_spray();
    void update_spray();
    void init_flight();
    void update_flight();
    void init_grow();
    void update_grow_and_split();
    void init_bounce();
    void update_bounce();
    void update_scatter();
    void init_no_cylinder();
    void keep_particle_pair(u32 kind, int resize, int y_offset);
};

typedef char DaKpaFireCSizeMustBe0x38c[sizeof(daKpaFire_c) == 0x38c ? 1 : -1];

#endif
