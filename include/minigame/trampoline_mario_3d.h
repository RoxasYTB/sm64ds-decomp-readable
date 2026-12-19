#ifndef DMGTRMPLN3DMARIO_C_H
#define DMGTRMPLN3DMARIO_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "minigame/trampoline_object_adapter.h"

struct dMgTrmpln3DMario_c : dMgTrmpObjAdapter_c {
    dMgTrmpln3DMario_c();
    ~dMgTrmpln3DMario_c();

    virtual Vector3 *get_pos();
    virtual Vector3 *get_prev_pos();
    virtual Vector3 *get_velocity();
    virtual int is_active();

    void Render();
    void update_matrix();
    void Update();
    void apply_gravity();
    void state_knocked_out();
    void enter_by_kind();
    void state_goal();
    void enter_goal();
    void state_land();
    void enter_land();
    void state_fall_to_ledge();
    void enter_fall_to_ledge();
    void state_hard_bounce();
    void bounce_off_line_a();
    void state_bounce();
    void bounce_off_line_b();
    void jump_off();
    void state_missed();
    void enter_missed();
    void state_fall();
    void enter_fall();
    void state_walk_back();
    void enter_walk_back();
    void state_on_ledge();
    void enter_on_ledge();
    void state_walk_in();
    void trmp3_d_mario_enter_walk_in();
    void state_on_ground();
    void enter_on_ground();
    void state_offstage();
    void enter_offstage();
    int Load();

    Vector3 m_pos;
    Vector3 m_prev_pos;
    Vector3 m_vel;
    s32 m_gravity_step;
    s32 m_bounce_vy;
    u8 pad_48[0x2];
    s16 m_rot_y;
    u8 pad_4c[0x2];
    s16 m_screen_pos[2];
    s16 m_height_row;
    s32 mParticleId;
    s32 m_anim;
    s32 pad_5c;
    s16 m_timer;
    u8 pad_62[0x2];
    void (dMgTrmpln3DMario_c::*m_state)();
    dExtAnmModel_c m_anm_model; 
};

typedef char DMgTrmpln3DMarioCSizeMustBe0xd0[sizeof(dMgTrmpln3DMario_c) == 0xd0 ? 1 : -1];

#endif
