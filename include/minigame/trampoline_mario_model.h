#ifndef DMGTRMPLN2MARIO_C_H
#define DMGTRMPLN2MARIO_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "minigame/trampoline_object_adapter.h"

struct dMgTrmpln2Mario_c : dMgTrmpRingObjAdapter_c {
    dMgTrmpln2Mario_c();
    ~dMgTrmpln2Mario_c();

    virtual FxVec3* get_pos();
    virtual FxVec3* get_prev_pos();
    virtual FxVec3* get_velocity();
    virtual int is_active();

    void render();
    void update_matrix();
    void refresh_frame();
    void apply_gravity();
    void state_knocked_out();
    void enter_by_kind();
    void state_bounce();
    void bounce_off_line_a();
    void state_wall_bounce();
    void bounce_off_line_b();
    void enter_bounce();
    void state_respawn_wait();
    void enter_respawn_wait();
    void state_missed();
    void enter_missed();
    void state_fall();
    void enter_fall();
    void state_appear_wait();
    void enter_appear_wait(short timer);
    void state_hidden();
    void enter_hidden();
    int load();

    FxVec3 m_pos;
    FxVec3 m_prev_pos;
    FxVec3 m_vel;
    s32 m_gravity_step;
    s32 m_bounce_vy;
    u8 pad_50[0x2];
    s16 m_rot_y;
    u8 pad_54[0x2];
    s16 m_screen_pos[2];
    u8 pad_5a[0x2];
    s32 mParticleId;
    s32 m_anim;
    s32 m_wall_bump_timer;
    s32 pad_68;
    s16 m_timer;
    s16 m_visible;
    void (dMgTrmpln2Mario_c::*m_state)();
    dExtAnmModel_c m_anm_model;
};

typedef char DMgTrmpln2MarioCSizeMustBe0xdc[sizeof(dMgTrmpln2Mario_c) == 0xdc ? 1 : -1];

#endif
