#include "menu/hud/touch_icon.h"
#include "game/player/player_controls.h"
#include "engine/link/wireless_settings.h"

extern int gFrameStep;

#define DTHICON_TOUCH_ON_BEGIN 1
#define DTHICON_TOUCH_ON_ENTER 2

void dThIcon_c::Place(int kind, s16 x, s16 y, s16 halfW, s16 halfH) {
    mTouchKind = kind;
    mX = x;
    mY = y;
    mHalfW = halfW;
    mHalfH = halfH;
    mPressTimer = 0;
    mOn = 0;
    mPenInside = 0;
    if (mTouchKind >= 1)
        mReady = 1;
    mPressTime = 10;
}

void dThIcon_c::Behavior() {
    if (mPressTimer <= 0)
        return;

    mPressTimer -= gFrameStep;
    if (mPressTimer > 0)
        return;

    if (mOn != 0)
        mOn = 0;
    else
        mOn = 1;

    if (mTouchKind >= 1)
        mReady = 1;
}

void dThIcon_c::Render() {}

int dThIcon_c::TouchArea_Update(int player) {
    int fired;
    int inside;
    int dx, dy;
    int kind;

    if (this->mReady == 0)
        return 0;
    if (player < 0)
        player = GetLocalPlayerId();
    fired = 0;
    inside = 0;
    if (gTouchInfo[player].held != 0) {
        dx = gTouchInfo[player].x - this->mX;
        dy = gTouchInfo[player].y - this->mY;
        if (dx >= -this->mHalfW && dx <= this->mHalfW && dy >= -this->mHalfH && dy <= this->mHalfH)
            inside = 1;
    }
    if (inside != 0) {
        kind = this->mTouchKind;
        if ((kind == DTHICON_TOUCH_ON_BEGIN && gTouchInfo[player].edge != 0) ||
            (kind == DTHICON_TOUCH_ON_ENTER && this->mPenInside == 0))
            fired = 1;
    }
    this->mPenInside = inside;
    return fired;
}

void dThIcon_c::Select() {
    if (mOn == 0) {
        mOn = 1;
        return;
    }
    Press();
}
