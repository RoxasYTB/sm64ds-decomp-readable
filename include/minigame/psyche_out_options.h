#ifndef DMGPSOPT_C_H
#define DMGPSOPT_C_H

#include "menu/hud/touch_icon.h"

struct dMgPsOpt_c {
    struct TouchIcon_c : dThIcon_c {
        TouchIcon_c();
        ~TouchIcon_c();

        void Render();
    };

    TouchIcon_c mIcons[8];

    s32 mIconCount;
    u8 mActive;
    u8 mCloseTimer;
    u8 pad_126[0x2];

    dMgPsOpt_c();
    ~dMgPsOpt_c();
    void Open();
    void Close();
    u8 Update();
    int Draw();
    int IsIdle();
};

typedef char dMgPsOpt_TouchIcon_c_size_must_be_0x24[
    sizeof(dMgPsOpt_c::TouchIcon_c) == 0x24 ? 1 : -1];
typedef char dMgPsOpt_c_size_must_be_0x128[
    sizeof(dMgPsOpt_c) == 0x128 ? 1 : -1];

#endif
