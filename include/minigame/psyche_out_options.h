#ifndef DMGPSOPT_C_H
#define DMGPSOPT_C_H

#include "menu/hud/touch_icon.h"

struct dMgPsOpt_c {
    struct TouchIcon_c : dThIcon_c {
        TouchIcon_c();
        ~TouchIcon_c();

        void render();
    };

    TouchIcon_c m_icons[8];

    s32 m_icon_count;
    u8 m_active;
    u8 m_close_timer;
    u8 pad_126[0x2];

    dMgPsOpt_c();
    ~dMgPsOpt_c();
    void open();
    void close_panel();
    u8 refresh_frame();
    int draw_self();
    int is_idle();
};

typedef char DMgPsOptTouchIconCSizeMustBe0x24[sizeof(dMgPsOpt_c::TouchIcon_c) == 0x24 ? 1 : -1];
typedef char DMgPsOptCSizeMustBe0x128[sizeof(dMgPsOpt_c) == 0x128 ? 1 : -1];

#endif
