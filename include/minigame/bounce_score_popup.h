#ifndef JUMP2POPUP_H
#define JUMP2POPUP_H

#include "engine/math/vector_2d.h"

struct BounceScorePopupLink {
    BounceScorePopupLink* next;

    void attach_to();
    void unlink();
};

struct BounceScorePopup : BounceScorePopupLink {
    BounceScorePopup();
    ~BounceScorePopup();

    int x, y;
    int target_x, target_y;
    FxVec2 speed;
    short life;
    short number;
    short active;

    short _22;

    void spawn(int, int, int);
    void tick_reel();
    void draw_number();
};

typedef char Jump2PopupLinkSizeMustBe0x4[sizeof(BounceScorePopupLink) == 0x4 ? 1 : -1];
typedef char Jump2PopupSizeMustBe0x24[sizeof(BounceScorePopup) == 0x24 ? 1 : -1];

#endif
