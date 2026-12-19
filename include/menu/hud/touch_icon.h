#ifndef DTHICON_C_H
#define DTHICON_C_H

#include "base_types.h"

struct dThIcon_c {
    s16 mX;
    s16 mY;
    s16 mHalfW;
    s16 mHalfH;

    s32 mPressTimer;

    u8 mOn;

    u8 mReady;

    u8 mPenInside;
    u8 pad_013[0x1];

    s32 mTouchKind;

    s32 mPressTime;
    s32 mParamA;
    s32 mParamB;

    dThIcon_c() {}
    ~dThIcon_c() {}

    void Select();

    void Place(int, s16, s16, s16, s16);
    virtual void Behavior();
    virtual void Render();
    void Press();
    int TouchArea_Update(int);
};

typedef char dThIcon_c_size_must_be_0x24[sizeof(dThIcon_c) == 0x24 ? 1 : -1];

#endif
