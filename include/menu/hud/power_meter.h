#ifndef DMETER_C_H
#define DMETER_C_H

#include "base_types.h"
#include "game/framework/process_base.h"

struct dMeter_c : dBase_c {
    u8 pad_050[0x10];

    u16 m_vs_timer;

    s16 m_unused_vs_count;
    s16 m_unused_vs_tick_timer;

    u16 m_vs_timer_y;
    s16 m_health_meter_y;
    u16 m_health_meter_hold_timer;
    u16 m_health_tick_timer;

    s16 m_life_count_x;

    s16 m_star_count_x;

    u8 m_unused_health_flag;
    u8 m_health_meter_state;

    s8 m_digits[3];
    u8 pad_077[0x1];

    virtual ~dMeter_c()
    { }

    s32 init_resources();
    s32 behavior();
    int render();
    s32 cleanup_resources();
    void calculate_digits(unsigned short value);
    void on_pending_destroy();

    void render_camera_buttons();
    void render_coin_count();
    void render_health_meter();
    void render_life_count();
    void render_red_coins();
    void render_silver_stars();
    void render_star_count();
    void render_time_timer();
    void render_vs_timer();
    void update_health_meter();
    void update_vs_timer();

    u8 m_star_count_slide_in;

    u8 pad_079[0x3];
};

typedef char HUDSizeMustBe0x7c[sizeof(dMeter_c) == 0x7c ? 1 : -1];

#endif
