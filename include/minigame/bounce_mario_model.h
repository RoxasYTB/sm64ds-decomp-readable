#ifndef DMGJUMP3DMARIO_C_H
#define DMGJUMP3DMARIO_C_H

#include "engine/model/model_animated.h"
#include "nitro/fx/fx_types.h"

struct dMgJump3DMario_c;
typedef void (dMgJump3DMario_c::*jump3_d_state)();

struct dMg3DHeyhoObjAdapter_c {
    dMg3DHeyhoObjAdapter_c();
    ~dMg3DHeyhoObjAdapter_c()
    { }

    virtual void* get_pos() = 0;
    virtual void* get_velocity() = 0;
    virtual int is_launched() = 0;

    FxVec3 m_anchor;
    u16 m_command;
    u8 pad_012[2];
    FxVec3 m_pos;
    FxVec3 m_vel;
    u8 pad_02c[2];
    s16 m_angle_y;
    u8 pad_030[2];
    s16 m_timer;
    u8 pad_034;
    u8 m_visible;
    s16 m_screen_x;
    s16 m_screen_y;
    u8 pad_03a[2];
    jump3_d_state m_state;
    int m_anim_idx;
    u8 pad_048[4];
};

struct dMgJump3DMario_c : dMg3DHeyhoObjAdapter_c {
    dMgJump3DMario_c();
    ~dMgJump3DMario_c();

    virtual void* get_pos();
    virtual void* get_velocity();
    virtual int is_launched();

    void update_model_matrix();
    void draw_self();
    void refresh_frame();
    void state_damp();
    void enter_damp();
    void state_hold();
    void enter_hold();
    void state_move();
    void enter_move();
    void state_fall_out();
    void start_fall_out();
    void state_rise_out();
    void start_rise_out();
    void enter_hit();
    void state_bounce();
    void enter_bounce();
    void state_wind_up();
    void start_wind_up(int timer);
    void run_idle();
    void hide_and_idle();
    void state_respawn();
    void enter_respawn();
    int load_resources();

    dExtAnmModel_c m_anm_model;
    u8 pad_0b0[0x08];
};

typedef char DMg3DHeyhoObjAdapterCSizeMustBe0x4c[sizeof(dMg3DHeyhoObjAdapter_c) == 0x4c ? 1 : -1];
typedef char DMgJump3DMarioCSizeMustBe0xb8[sizeof(dMgJump3DMario_c) == 0xb8 ? 1 : -1];

#endif
