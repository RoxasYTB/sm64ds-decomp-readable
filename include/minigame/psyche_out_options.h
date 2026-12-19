#ifndef DMGPSOPT_C_H
#define DMGPSOPT_C_H

#include "menu/hud/touch_icon.h"

struct dMgPsOpt_c {
    struct TouchIcon_c : dThIcon_c {
        TouchIcon_c();
        ~TouchIcon_c();

        void Render();
    };

    TouchIcon_c m_icons[8];

    s32 m_icon_count;
    u8 m_active;
    u8 m_close_timer;
    u8 pad_126[0x2];

    dMgPsOpt_c();
    ~dMgPsOpt_c();
    void open();
    void Close();
    u8 Update();
    int Draw();
    int is_idle();
};

typedef char DMgPsOptTouchIconCSizeMustBe0x24[
    sizeof(dMgPsOpt_c::TouchIcon_c) == 0x24 ? 1 : -1];
typedef char DMgPsOptCSizeMustBe0x128[
    sizeof(dMgPsOpt_c) == 0x128 ? 1 : -1];

#endif
