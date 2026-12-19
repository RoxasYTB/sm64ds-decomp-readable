#ifndef DTHICON_C_H
#define DTHICON_C_H

#include "base_types.h"

struct dThIcon_c {
    s16 m_x;
    s16 m_y;
    s16 m_half_w;
    s16 m_half_h;

    s32 m_press_timer;

    u8 m_on;

    u8 m_ready;

    u8 m_pen_inside;
    u8 pad_013[0x1];

    s32 m_touch_kind;

    s32 m_press_time;
    s32 m_param_a;
    s32 m_param_b;

    dThIcon_c()
    { }
    ~dThIcon_c()
    { }

    void select();

    void place_at(int, s16, s16, s16, s16);
    virtual void behavior();
    virtual void render();
    void press();
    int touch_area_update(int);
};

typedef char DThIconCSizeMustBe0x24[sizeof(dThIcon_c) == 0x24 ? 1 : -1];

#endif
