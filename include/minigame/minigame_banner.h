#ifndef MGBANNER_H
#define MGBANNER_H

#include "base_types.h"
#include "nitro/gx/gx_shared.h"

struct MinigameBanner;
typedef void (MinigameBanner::*elem_fn)();
typedef char ElemFnSizeMustBe0x8[sizeof(elem_fn) == 0x8 ? 1 : -1];
typedef char GXOamAttrSizeMustBe0x8[sizeof(GXOamAttr) == 0x8 ? 1 : -1];
struct MinigameBanner {
    elem_fn m_behavior;
    elem_fn m_render;
    s16 m_x, m_y;
    s16 m_target_x;
    s16 m_target_y;
    int m_priority;
    int m_screen;
    int m_file_index;
    int m_timer;
    int m_timer_end;
    s16 m_oam_count;
    s16 m_style;
    s16 m_gfx_slot;
    u16 m_arrived;
    GXOamAttr m_oam[0x20];

    MinigameBanner();
    ~MinigameBanner()
    { }

    void draw_level_number();
    void setup_none();
    void draw_spin();
    void update_spin();
    void start_spin();
    void update_drop();
    void setup_drop();
    void draw_wave();
    void update_wave();
    void start_wave_burst();
    void draw_squeeze();
    void update_fall();
    void setup_fall();
    void draw_pop_spin_a();
    void draw_pop_spin_b();
    void update_pop_spin();
    void setup_pop_spin();
    void draw_pressed();
    void update_pressed();
    void draw_plain();
    void setup_zoom();
    void draw_zoom_a();
    void draw_zoom_b();
    void update_zoom();
    void setup_zoom_burst();
    void update_slide_from_right();
    void setup_slide_from_right();
    void update_slide_from_left();
    void setup_slide_from_left();
    void update_slide_from_bottom();
    void setup_slide_from_bottom();
    void update_slide_from_top();
    void setup_slide_from_top();
};
typedef char MgBannerSizeMustBe0x134[sizeof(MinigameBanner) == 0x134 ? 1 : -1];

#endif
